# System Architecture

## Overview

`asus-smart-gesture` is structured around a strict separation between a **pure, desktop-independent C++20 core library** (`edgegesture_core`) and thin, modular integration layers for Linux audio, display backlights, MPRIS media, Hyprland, OSD, Wayland GUI, and system tray.

```text
┌─────────────────────────────────────────────────────────────────────────┐
│                       asus-smart-gesture-gui                            │
│  Qt6/QML Material Settings · Live Visualizer · Calibrator · SNI Tray    │
│  Live Omarchy Theme Watcher · Built-in Focus-Free LayerShellQt OSD      │
└───────────────────────────────┬─────────────────────────────────────────┘
                                │ AF_UNIX (0600 telemetry/control)
                                │ + ~/.config/asus-smart-gesture/config.toml (atomic + inotify)
┌───────────────────────────────▼─────────────────────────────────────────┐
│                       asus-smart-gesture (daemon & CLI)                 │
│  poll() loop: signalfd · inotify · IPC socket · O_RDONLY libevdev fd    │
│  ┌──────────────────────┐   ┌─────────────────────────────────────────┐ │
│  │  edgegesture_core    │──►│  ActionDispatcher & OSD Router          │ │
│  │  (pure C++20)        │   │  • WirePlumberAudioController (wpctl)   │ │
│  │  • DeviceDiscovery   │   │  • LinuxBrightnessController (logind)   │ │
│  │  • EvdevReader       │   │  • MprisMediaController (Qt6DBus)       │ │
│  │  • GestureEngine     │   │  • HyprlandController (UNIX socket)     │ │
│  │  • Config (TOML)     │   │  • OmarchyOsd / WaylandOsd              │ │
│  └──────────────────────┘   └─────────────────────────────────────────┘ │
└─────────────────────────────────────────────────────────────────────────┘
```

## Key Architectural Decisions

### 1. Passive Read-Only `evdev` vs `libinput` vs `EVIOCGRAB`+`uinput`

- **`libinput`** abstracts touchpad touches into relative pointer motion and multi-finger gestures; it does not expose single-finger absolute surface coordinates needed for edge zones.
- **`EVIOCGRAB` + `uinput`** introduces userspace latency into every pointer packet, requires high-privilege `/dev/uinput` write access, loses kernel hardware identity/quirks, and risks freezing the touchpad if the process stalls.
- **Passive read-only `libevdev` (`O_RDONLY | O_NONBLOCK`)** (chosen): Linux kernel evdev delivers identical event streams to Hyprland/libinput and our daemon in parallel. This delivers **zero cursor latency**, **100% crash safety**, **minimal privileges**, and preserves all native clickpad, palm-rejection, and Hyprland 3/4-finger gestures.

### 2. Why C++20 + CMake + Qt6/QML + LayerShellQt

Evaluated against Rust and Python on Omarchy Linux 4.6.1:
- **Zero external downloads**: `libevdev`, `libudev`, `tomlplusplus`, `Qt6` (Core/DBus/Gui/Quick/WaylandClient/Svg/Test), and `LayerShellQt` are all pre-installed official Arch/Omarchy packages.
- **Omarchy ecosystem alignment**: Omarchy's own shell (Quickshell) and native apps use Qt6/QML and live-watch `~/.local/state/omarchy/current/theme/colors.toml`.
- **Low footprint**: The background daemon (`asus-smart-gesture`) links only `edgegesture_core`, `Qt6Core`, and `Qt6DBus` — no GUI libraries loaded in the background service, idle CPU ~0% via blocking `poll()`.

### 3. Hardware-Aware Multi-Touch Engine

Verified on the ASUS ExpertBook P5405CSA ELAN `04F3:330C` clickpad:
- Exposes MT Protocol B (`ABS_MT_SLOT`, `ABS_MT_TRACKING_ID`, `ABS_MT_POSITION_X/Y`) and clickpad `BTN_LEFT`, with **no** `ABS_MT_PRESSURE` or `ABS_MT_TOUCH_MAJOR`.
- The engine tracks active fingers strictly via Protocol B slots (with automatic fallback to single-touch `BTN_TOUCH` + `ABS_X/Y` for older hardware).
- State machine (`Idle -> Armed -> Active / Cancelled`) arms **only** on fresh `0 -> 1` finger touchdowns inside an enabled edge zone (outside `corner_deadzone`), applies EMA smoothing, cancels immediately on `>= 2` fingers, clickpad press, lateral drift inward, or palm-jump spikes, and cleanly resets on `SYN_DROPPED`.

### 4. Separation of Daemon and GUI Processes

- **`asus-smart-gesture`** runs continuously as a hardened `systemd --user` daemon and also serves all CLI commands (`devices`, `diagnose`, `monitor`, `calibrate`, `status`, `config`).
- **`asus-smart-gesture-gui`** runs only when the user opens settings or enables `--tray`, subscribing to live touch telemetry over `$XDG_RUNTIME_DIR/asus-smart-gesture.sock` (mode `0600`).

### 5. Upgrade & Configuration Schema Migration Strategy

`config.toml` includes `schema_version = 1`. Future schema versions will preserve backward compatibility by loading earlier versions with safe defaults for newly introduced fields and documenting any breaking changes in `CHANGELOG.md`.
