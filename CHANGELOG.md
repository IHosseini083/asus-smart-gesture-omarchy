# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [0.2.0] - 2026-12-10

### Added
- **Sleek Omarchy-Native UI Redesign**:
  - Full live Omarchy `colors.toml` palette, `[font] base-size` scaling from `~/.config/omarchy/shell.toml`, and live Hyprland `.socket2.sock` `configreloaded` rounding updates.
  - Interactive clickable `TouchpadCanvas` rendered at the touchpad's exact physical aspect ratio (`mm`), showing live finger stroke trail, corner deadzones, and zone widths in both `%` and `mm`.
  - Focused master-detail edge inspector with quick presets (`Balanced`, `Wide Comfort`, `Precision`).
  - Guided 3-step interactive Calibration Wizard (`Left -> Right -> Top`) with live sample progress, measured `%`/`mm` overlay, **Safe Test Mode** (temporary fail-safe dry-run sandbox), and real-time **Recent Gestures** feed.
  - Application-specific overrides (`[[app_rules]]`) editor right in the GUI (`+ Add Rule` dialog and one-click removal).
  - Per-edge reset and full Factory Reset confirmation dialogs with instant one-click **Undo (`Ctrl+Z`)**.
  - Omarchy keyboard-first shortcuts overlay (`?` / `F1`), `Space` pause/resume, and clipboard **Copy Report** button on Diagnostics.
- **Core Engine & Process Streamlining**:
  - Physical touchpad width/height discovery (`ID_INPUT_WIDTH_MM`/`ID_INPUT_HEIGHT_MM` with `libevdev` resolution fallback).
  - Direction-reversal hysteresis deadband in `GestureEngine` preventing ±1 tick jitter when pausing mid-slide.
  - Burst coalescing in `omarchy-osd` dispatch for smoother rapid slides and deduplicated reconnect logging.

### Fixed
- Renamed udev rule to `70-asus-smart-gesture.rules` so it runs after `60-input-id.rules` populates `ID_INPUT_TOUCHPAD=1` and before `73-seat-late.rules` applies `uaccess`.

## [0.1.0] - 2026-12-10

### Added
- **Pure C++20 Core Library (`edgegesture_core`)**:
  - Dynamic sysfs/udev/libevdev touchpad and backlight discovery.
  - Strictly passive, read-only `libevdev` event reader with `SYN_DROPPED` resync and automatic hotplug/resume recovery.
  - Multi-touch Protocol B (with single-touch fallback) edge gesture state machine featuring configurable edge zones, corner deadzones, EMA smoothing, palm-jump rejection, and immediate multi-touch/clickpad cancellation.
  - Validated TOML configuration management (`~/.config/asus-smart-gesture/config.toml`) with atomic saves.
- **System Action Integrations**:
  - PipeWire/WirePlumber volume control (`wpctl`).
  - Backlight control via `systemd-logind` D-Bus with `brightnessctl` fallback and optional external `ddcutil` support.
  - Native D-Bus MPRIS2 media playback control (`Next`, `Previous`, `PlayPause` + metadata) with zero `playerctl` requirement.
  - Direct Hyprland UNIX socket IPC for workspace switching, shortcuts, dispatchers, active window-class rules, and corner rounding.
- **On-Screen Display (OSD)**:
  - Native Omarchy Quickshell OSD integration (`omarchy-osd`).
  - Built-in focus-free Wayland `LayerShellQt` overlay OSD with configurable position, scale, and auto-dismiss.
- **Daemon & CLI (`asus-smart-gesture`)**:
  - Unprivileged `systemd --user` daemon with `signalfd`, `inotify` live config hot-reload, and user-only UNIX runtime control/telemetry socket.
  - CLI subcommands: `daemon`, `devices`, `diagnose`, `monitor`, `calibrate`, `status`, `pause`, `resume`, `reload`, `config`, `version`.
- **Native Wayland GUI & Tray (`asus-smart-gesture-gui`)**:
  - Qt6/QML Material settings interface live-following Omarchy's active theme and Hyprland rounding.
  - First-run compatibility banner, interactive live touchpad visualizer & edge calibration, service control, and diagnostics panel.
  - Native `org.kde.StatusNotifierItem` + `com.canonical.dbusmenu` system tray integration for Omarchy's Quickshell bar.
- **Packaging, CI & Documentation**:
  - AUR-ready `PKGBUILD`, seat-scoped touchpad `uaccess` udev rule, hardened `systemd --user` service, `install.sh`, `uninstall.sh`, GitHub Actions CI, and full documentation suite.
