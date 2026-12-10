# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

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
