# Feature Specification: Native Touchpad Edge Gesture Utility for Omarchy Linux

**Feature ID**: `001-touchpad-edge-gestures`  
**Created**: 2026-12-10  
**Status**: Approved for Implementation  
**Target Release**: `v0.1.0` (MVP) → `v1.0.0` (Full Feature Set)

## 1. Overview

`asus-smart-gesture` is a standalone, native Linux touchpad edge-gesture utility optimized for the ASUS ExpertBook P5 (P5405CSA) running Omarchy Linux (Arch-based, Hyprland, Wayland, PipeWire/WirePlumber, systemd) while remaining hardware-agnostic and extensible across Linux laptops and Wayland desktops.

Users perform intuitive single-finger slides along the outer edges of the touchpad to adjust system volume (left edge), display brightness (right edge), and media playback (top edge), with unobtrusive native Wayland/Omarchy OSD feedback, a graphical Wayland configuration and calibration app, an optional system tray icon, CLI diagnostics, and reversible Arch Linux packaging.

## 2. User Stories & Acceptance Scenarios

### US1 — Left-Edge Volume Control (Priority: P1)
As a user, sliding one finger upward along the left edge of my touchpad increases system output volume, and sliding downward decreases it, with immediate OSD feedback.

- **Acceptance Criteria**:
  1. Touch begins inside the configured left-edge zone (`x_norm <= left.zone_width`, excluding corner deadzones) with exactly 1 active finger and no clickpad button pressed.
  2. After moving vertically beyond `activation_threshold`, each accumulated `step_distance` emits a volume step (`+step` or `-step`, honoring inversion) to PipeWire/WirePlumber.
  3. Volume clamps cleanly to `[0, max_volume]` (default `100%`) and updates OSD without stealing keyboard or pointer focus.
  4. Adding a second finger or pressing the clickpad immediately cancels the active edge gesture so normal scrolling/clicking/multi-finger gestures are unaffected.

### US2 — Right-Edge Display Brightness Control (Priority: P1)
As a user, sliding one finger upward along the right edge increases display brightness, and sliding downward decreases it, automatically discovering internal backlights and optionally controlling external DDC/CI displays.

- **Acceptance Criteria**:
  1. Automatically discovers `/sys/class/backlight/*` (verified: `intel_backlight`, max `38400`) without hardcoded device paths.
  2. Supports adjusting brightness unprivileged via `systemd-logind` D-Bus (`org.freedesktop.login1.Session.SetBrightness`) with `brightnessctl` fallback, plus optional multi-display DDC/CI via `ddcutil`.
  3. Respects minimum safe floor (default `1%` so screen never goes pitch black unintentionally) and displays brightness OSD.

### US3 — Top-Edge Media Playback Control (Priority: P1)
As a user, sliding left or right along the top edge skips to the previous or next media track (and optionally double-tapping or tapping/gesturing plays/pauses) across MPRIS-compatible players.

- **Acceptance Criteria**:
  1. Integrates natively over session D-Bus (`org.mpris.MediaPlayer2.*`) with zero requirement for `playerctl`.
  2. Selects the currently playing player first, falling back to the most recently active controllable player.
  3. Sliding horizontally beyond the discrete trigger threshold along the top edge invokes `Next` or `Previous` (with cooldown to prevent accidental double-skips) and shows track/action OSD feedback.
  4. Optional top-edge tap (short touch within threshold and duration) toggles `PlayPause`.

### US4 — Extensible Action System (Priority: P2)
As a power user, I can map any edge gesture (left/right/top/bottom slide or discrete swipe) to built-in or custom actions:
- Volume up/down/mute
- Brightness up/down
- Media next/previous/play-pause
- Hyprland workspace navigation (`workspace_next`, `workspace_prev`, or arbitrary `hyprctl dispatch`)
- Custom keyboard shortcuts (via Hyprland `sendshortcut`)
- Custom shell commands (explicitly configured by the user)
- Application-specific overrides matched against active Hyprland window class (`hyprctl activewindow -j`)

### US5 — Safe Calibration, Diagnostics & CLI (Priority: P1)
As a user or troubleshooter, I can inspect detected hardware, verify permissions, visualize live touch coordinates, calibrate my touchpad's comfortable edge zones interactively, and test gestures in `--dry-run` mode.

- **CLI Commands**:
  - `asus-smart-gesture daemon [--config <path>] [--dry-run] [--verbose]`
  - `asus-smart-gesture devices [--json]`
  - `asus-smart-gesture diagnose [--json]`
  - `asus-smart-gesture monitor [--device <path>] [--raw]`
  - `asus-smart-gesture calibrate [--device <path>]`
  - `asus-smart-gesture status [--json]`
  - `asus-smart-gesture config <path|init|validate|show|reset>`
  - `asus-smart-gesture version`

### US6 — Native Wayland GUI, First-Run Experience & System Tray (Priority: P1)
As an ordinary Omarchy user, I can open **ASUS Smart Gesture** from the app launcher to complete a guided first-run check, enable the background service with one click, configure edge zones/sensitivity/steps/inversions/actions visually, test gestures on a live touchpad preview, run interactive calibration, view diagnostics, and optionally keep a lightweight tray icon in the Omarchy bar.

- **Acceptance Criteria**:
  1. Follows Omarchy's active theme colors (`~/.local/state/omarchy/current/theme/colors.toml`) and Hyprland corner rounding live.
  2. Configuration changes save atomically to `~/.config/asus-smart-gesture/config.toml` and hot-reload in the running daemon automatically (via inotify/`QFileSystemWatcher` + `SIGHUP`).
  3. Tray icon exposes `org.kde.StatusNotifierItem` over session D-Bus (verified compatible with Omarchy's `org.kde.StatusNotifierWatcher`) with Pause/Resume gestures, Open Settings, Service Status, Restart Service, Diagnostics, and Quit.

### US7 — Effortless Reversible Installation & Uninstallation (Priority: P1)
As an Omarchy/Arch user, I can install via `PKGBUILD` (AUR-ready) or `scripts/install.sh`, have touchpad `uaccess` permissions and the `systemd --user` service configured cleanly, and completely uninstall with an option to preserve or remove `~/.config/asus-smart-gesture/`.

## 3. Non-Functional Requirements

- **Zero Cursor Interference**: Passive `O_RDONLY` `evdev` monitoring only; never grabs the device (`EVIOCGRAB` forbidden).
- **Low Latency & Footprint**: Event wakeup latency < 2 ms; daemon idle CPU ~0% (blocking `poll()`), RSS < 15 MB.
- **Fault Tolerance**: Hotplug & suspend/resume recovery (automatic device rediscovery if `/dev/input/event*` disappears or returns `ENODEV`); clean signal handling (`SIGINT`, `SIGTERM`, `SIGHUP`).
- **Security**: Unprivileged `systemd --user` service hardened with `NoNewPrivileges=yes`, `PrivateTmp=yes`, `ProtectSystem=strict`, `RestrictAddressFamilies=AF_UNIX`, `LockPersonality=yes`, `MemoryDenyWriteExecute=yes` (where compatible with Qt/daemon).
- **Reproducible Builds & Tests**: Clean CMake C++20 build with `-Wall -Wextra -Wpedantic`, zero external downloads, 100% passing unit + integration + QML offscreen tests.
