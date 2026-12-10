# Technical Research & Hardware Validation

**Date**: 2026-12-10  
**Host**: `ASUSTeK COMPUTER INC. ASUS EXPERTBOOK P5405CSA`  
**OS**: Omarchy Linux 4.6.1 (`Linux 7.3.6-17-omarchy x86_64`)

## 1. Verified Hardware & System Inventory

| Subsystem | Inspected Value / Finding | Architectural Consequence |
|-----------|---------------------------|---------------------------|
| **Touchpad Device** | `ASCE1203:00 04F3:330C Touchpad` (`i2c-ASCE1203:00`, Vendor `0x04f3` ELAN, Product `0x330c`) on `/dev/input/event5` | Separate sibling node `ASCE1203:00 04F3:330C Mouse` exists on `/dev/input/event4`. Discovery MUST require `ID_INPUT_TOUCHPAD=1` (udev) or `ABS_MT_POSITION_X/Y` + `BTN_TOOL_FINGER` (evdev/sysfs), never matching on `"Mouse"`. |
| **Touchpad Capabilities** | `PROP=5` (`INPUT_PROP_POINTER \| INPUT_PROP_BUTTONPAD`), `EV=10001b`, `KEY=e520 10000...` (up to 5 fingers + clickpad `BTN_LEFT`), `ABS=2e0800000000003` (`ABS_X`, `ABS_Y`, `ABS_MT_SLOT`, `ABS_MT_POSITION_X`, `ABS_MT_POSITION_Y`, `ABS_MT_TOOL_TYPE`, `ABS_MT_TRACKING_ID`) | **No `ABS_MT_PRESSURE` and no `ABS_MT_TOUCH_MAJOR/MINOR`**. Engine MUST NOT assume pressure/contact-size axes exist. Must use MT Protocol B slot tracking (`ABS_MT_SLOT` + `ABS_MT_TRACKING_ID >= 0` for active touches) with single-touch `ABS_X/Y` + `BTN_TOUCH` fallback. |
| **Input Permissions** | `/dev/input/event5` is `crw-rw---- root:input`; default user `iliya` is in `iliya,docker,wheel` (NOT `input`). | Opening `/dev/input/event5` fails with `EACCES` until permissions are granted. Ship a minimal, seat-scoped udev rule (`SUBSYSTEM=="input", KERNEL=="event*", ENV{ID_INPUT_TOUCHPAD}=="1", TAG+="uaccess"`) so ONLY the active seat user gets touchpad read access — keyboards remain completely protected! |
| **Audio** | PipeWire `1.6.12` + WirePlumber `0.5.19`; `wpctl get-volume @DEFAULT_AUDIO_SINK@` works natively; `omarchy-audio-output-volume` also available. | Use `wpctl` (`get-volume`, `set-volume`, `set-mute`) as primary universal PipeWire/WirePlumber backend, with clean percent parsing & clamping. |
| **Backlight / Display** | `/sys/class/backlight/intel_backlight` (`max_brightness=38400`, `brightness` owned `root:root 0644`); `brightnessctl 0.5.1` works unprivileged via `systemd-logind`; `ddcutil` installed for external displays. | Read current/max brightness directly from `/sys/class/backlight/<dev>/` (zero fork overhead) and write via `systemd-logind` D-Bus `org.freedesktop.login1.Session.SetBrightness` (`QtDBus`) with `brightnessctl` fallback + optional `ddcutil` for external monitors. |
| **Media (MPRIS)** | `playerctl` is **NOT installed** on Omarchy by default; D-Bus session bus (`dbus-broker`) is active. | Implement native D-Bus MPRIS2 (`org.mpris.MediaPlayer2.Player`: `Next`, `Previous`, `PlayPause`, `PlaybackStatus`, `Metadata`) via `Qt6DBus`. Zero external `playerctl` dependency! |
| **OSD** | `swayosd-client` is **NOT installed**; Omarchy 4 provides native Quickshell OSD via `/usr/bin/omarchy-osd` (`omarchy-shell -q osd show <json>`) supporting icons `volume-muted`, `volume-low`, `volume-medium`, `volume-high`, `brightness`, `media-play`, `media-pause`, `media-next`, `media-previous`, `touchpad`. Also `layer-shell-qt 6.8.3` is installed. | Provide dual OSD architecture: **Omarchy Native OSD** (default on Omarchy — matches desktop 100%) AND a built-in **Native Wayland `LayerShellQt` Overlay OSD** (customizable position, scale, duration, auto-dismiss, focus-free, themed from Omarchy `colors.toml` — works on any Wayland/wlroots/Hyprland desktop!). |
| **System Tray** | Omarchy Quickshell runs `org.kde.StatusNotifierWatcher` on session D-Bus. | Implement native `org.kde.StatusNotifierItem` + `com.canonical.dbusmenu` (or `QSystemTrayIcon` / D-Bus SNI) so the tray icon integrates directly into the Omarchy bar drawer with zero X11 dependency. |
| **Hyprland Gestures** | Omarchy binds 3-finger (workspace switch, qconsole, menu) and 4-finger (move window, fullscreen) gestures in `/usr/share/omarchy/default/hypr/gestures.lua`. | Our engine ONLY activates on single-finger touches starting inside narrow outer edge zones; any transition to `>= 2` fingers immediately aborts our gesture cleanly so 2/3/4-finger Hyprland/libinput gestures never conflict. |

## 2. Input Architecture Decision: Passive `evdev` vs `libinput` vs `EVIOCGRAB`+`uinput`

| Criterion | Passive `evdev` (`O_RDONLY`) | `libinput` | `EVIOCGRAB` + `uinput` |
|-----------|------------------------------|------------|------------------------|
| Single-finger absolute edge coordinates | Yes (exact `ABS_MT_POSITION_X/Y`) | **No** (pointer events are relative deltas only) | Yes |
| Cursor latency impact | **Zero** (kernel fans out events directly to compositor in parallel) | Zero | Non-zero (every packet round-trips userspace) |
| Crash / hang safety | **100% fail-safe** (kernel closes fd; touchpad untouched) | Safe | **High risk** (hang freezes touchpad completely) |
| Privileges required | Read-only touchpad node (`uaccess`) | Read-only | Read touchpad + **write `/dev/uinput`** (high privilege) |
| Preserves Hyprland 3/4-finger & clickpad quirks | **100% intact** | Intact | Fragile (uinput loses hardware ID/libinput quirks) |

**Decision**: Passive read-only `libevdev` over `/dev/input/event*` with NO `EVIOCGRAB` and NO `uinput`.

## 3. Technology Stack Decision: C++20 + CMake + Qt6/QML + LayerShellQt

Evaluated **C++20 + Qt6/QML**, **Rust**, and **Python**:
- **Python**: Rejected for the real-time event daemon due to higher RSS (~35–60 MB), interpreter startup overhead, and GIL/packaging friction for native Wayland layer-shell OSD + GUI.
- **Rust**: Strong for the daemon core, but lacks a first-class Omarchy-native Qt6/QML GUI story without complex FFI (`cxx-qt`), requires downloading ~100+ external crates from crates.io, and produces heavy build artifacts (`target/` > 1.5 GB).
- **C++20 + CMake + `libevdev` + `libudev` + `tomlplusplus` + `Qt6` + `LayerShellQt`** (**Selected**):
  1. **100% pre-installed Arch/Omarchy native stack** — every build & runtime dependency is already an official Arch package installed on Omarchy (`libevdev`, `libudev`, `tomlplusplus`, `qt6-base`, `qt6-declarative`, `qt6-wayland`, `layer-shell-qt`, `qt6-svg`). Zero third-party vendoring or network downloads needed!
  2. **Pure decoupled core**: `edgegesture_core` is pure ISO C++20 + `libevdev` + `libudev` + `toml++` with ZERO Qt/Wayland/Hyprland dependency, using strict RAII wrappers for all FDs/handles.
  3. **Omarchy visual consistency**: The settings GUI and built-in Wayland layer-shell OSD use Qt6/QML Material styled live from `~/.local/state/omarchy/current/theme/colors.toml` and Hyprland corner rounding, matching Omarchy's own native apps (`Omacut`, `Folio`, `Plain`, `Omacalc`).
  4. **Native D-Bus**: `Qt6DBus` powers MPRIS2 media control, `systemd-logind` unprivileged backlight writes, `systemd --user` service control, and `org.kde.StatusNotifierItem` tray integration without spawning shells for every event.
