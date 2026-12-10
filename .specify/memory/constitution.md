# ASUS Smart Gesture Constitution

## Core Principles

### I. Fail-Safe, Non-Intrusive Input Handling (NON-NEGOTIABLE)
All touchpad input reading MUST be passive and read-only (`O_RDONLY | O_NONBLOCK` on `/dev/input/event*` via `libevdev`). Exclusive device grabbing (`EVIOCGRAB`) and virtual device re-injection (`uinput`) are prohibited in the core architecture. A crash, hang, or `SIGKILL` of the daemon MUST NEVER disrupt normal cursor movement, tapping, clicking, scrolling, or Hyprland multi-finger gestures.

### II. Least Privilege & Seat-Scoped Security (NON-NEGOTIABLE)
The background daemon, CLI, OSD, and GUI MUST run strictly as an unprivileged user (`systemd --user` service). Root execution for normal operation is prohibited. Touchpad read permissions MUST be granted via a seat-scoped udev rule (`TAG+="uaccess"` scoped strictly to `ENV{ID_INPUT_TOUCHPAD}=="1"`), preventing exposure of keyboard or other sensitive input devices. Configuration files live exclusively in `$XDG_CONFIG_HOME/asus-smart-gesture/` (`~/.config/asus-smart-gesture/`) and are written atomically.

### III. Hardware-Verified Engineering (No Assumptions)
No device paths, axis ranges, capabilities, or system interfaces may be hardcoded or assumed. Hardware discovery MUST dynamically inspect sysfs/udev/evdev capabilities (`ABS_MT_POSITION_X/Y` with fallback to `ABS_X/Y`, `INPUT_PROP_POINTER`, `ID_INPUT_TOUCHPAD`), backlight sysfs devices (`/sys/class/backlight/*`), DDC monitors, PipeWire/WirePlumber audio sinks, and D-Bus MPRIS media players. Missing capabilities (such as absent pressure or touch-major axes, verified on ASUS ExpertBook P5405CSA ELAN `04F3:330C`) MUST be handled cleanly without degradation.

### IV. Clean Modular Separation & Core Independence
The system MUST separate into eight clear, decoupled layers:
1. Hardware and device discovery (`core/discovery`)
2. Input event processing (`core/input`)
3. Gesture recognition engine (`core/gesture`)
4. Configuration management (`core/config`)
5. Action execution (`actions`)
6. OSD integration (`osd`)
7. Calibration, diagnostics, and CLI (`cli` / `daemon`)
8. Graphical configuration, first-run wizard, and system tray (`gui` / `tray`)

The pure C++20 core library (`edgegesture_core`) MUST remain completely independent of Wayland, Hyprland, Qt GUI, and Omarchy-specific desktop integrations so it can be unit-tested headlessly and reused across Linux desktops.

### V. First-Class Omarchy & Wayland User Experience
Ordinary Linux users MUST be able to install, enable, calibrate, customize, troubleshoot, and completely uninstall the utility without editing system files or understanding Linux input internals.
- Native Wayland GUI (Qt6/QML Material) that live-follows Omarchy's active theme (`~/.local/state/omarchy/current/theme/colors.toml`) and Hyprland corner rounding.
- Native OSD feedback integrating seamlessly with Omarchy's Quickshell OSD (`omarchy-osd`) and a built-in focus-free `LayerShellQt` Wayland overlay fallback.
- Optional native `StatusNotifierItem` (`org.kde.StatusNotifierItem`) system tray integration compatible with Omarchy's Quickshell bar tray.
- Instant configuration hot-reload without reboot or manual restart.

### VI. Rigorous Quality, Testing, and Packaging Standards
- No placeholder implementations, fake hardware support, or dead code.
- Compiler warnings enabled (`-Wall -Wextra -Wpedantic`) and kept clean.
- Automated tests covering: pure gesture engine state machine, edge detection, smoothing, multi-touch rejection, TOML config round-trip/validation, action dispatch with fakes, CLI diagnostics, QML linting (`qmllint`), and offscreen Qt GUI tests.
- Reversible Arch Linux `PKGBUILD` (AUR-ready), hardened `systemd --user` unit, install/uninstall scripts, and comprehensive developer & user documentation kept synchronized with code.

## Verified Target Environment & Constraints

Inspected live on target hardware (2026-12-10):
- **Hardware**: ASUSTeK COMPUTER INC. `ASUS EXPERTBOOK P5405CSA`
- **OS**: Omarchy Linux 4.6.1 (Arch-based), kernel `7.3.6-17-omarchy x86_64`
- **Compositor / Shell**: Hyprland `0.57.2`, Omarchy Quickshell `0.3.2` (with native `omarchy-osd` and `org.kde.StatusNotifierWatcher`)
- **Touchpad**: `ASCE1203:00 04F3:330C Touchpad` (I2C ELAN clickpad, `PROP=5` POINTER+BUTTONPAD, 5-finger MT Protocol B `ABS_MT_SLOT`/`ABS_MT_POSITION_X`/`ABS_MT_POSITION_Y`/`ABS_MT_TRACKING_ID`; NO pressure/touch-major axes)
- **Permissions**: Default `/dev/input/event*` is `root:input` `0660`; standard Omarchy user is not in `input` group -> seat-scoped `uaccess` udev rule for `ID_INPUT_TOUCHPAD=1` is required during install.
- **Audio**: PipeWire `1.6.12` + WirePlumber `0.5.19` (`wpctl` & `omarchy-audio-output-volume` available)
- **Display**: `/sys/class/backlight/intel_backlight` (`max=38400`), `brightnessctl` (unprivileged via `systemd-logind`) + `ddcutil` for external DDC/CI displays
- **Media**: D-Bus session bus MPRIS (`org.mpris.MediaPlayer2.*`); `playerctl` is NOT installed by default -> native D-Bus MPRIS client required.
- **Native Stack**: C++20, CMake, `libevdev 1.14`, `libudev`, `tomlplusplus`, `Qt6 6.12` (Core, DBus, Gui, Quick, QuickControls2, WaylandClient, Svg, Test), `LayerShellQt 6.8.3` — all present as standard Arch/Omarchy packages with zero third-party downloads.

## Development Workflow

1. Follow Spec Kit workflow: Constitution → Specification → Research/Plan → Tasks → Incremental Implementation → Automated & Hardware Verification.
2. Keep `main` always buildable and green under `ctest`.
3. Organize commits logically using concise imperative commit messages.
4. Follow Semantic Versioning (`MAJOR.MINOR.PATCH`), starting at `0.1.0` for initial MVP and `1.0.0` once feature-complete and verified.

## Governance

This Constitution supersedes ad-hoc design choices. Any exception to Principles I–VI MUST be explicitly documented with rationale in `docs/ARCHITECTURE.md` and the active feature specification.

**Version**: 1.0.0 | **Ratified**: 2026-12-10 | **Last Amended**: 2026-12-10
