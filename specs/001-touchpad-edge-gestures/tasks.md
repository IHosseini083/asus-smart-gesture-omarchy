# Task Breakdown: ASUS Smart Gesture

## Phase 1: Project Setup & Spec Kit Foundations
- [x] T001 Inspect real target hardware (touchpad capabilities, permissions, backlight, PipeWire, MPRIS, Omarchy OSD, tray)
- [x] T002 Initialize Git repository, `.gitignore`, `.gitattributes`, `LICENSE` (MIT), and Spec Kit constitution
- [x] T003 Author Spec Kit `spec.md`, `research.md`, `plan.md`, `data-model.md`, and `tasks.md`

## Phase 2: Pure C++20 Core Library (`edgegesture_core`) & Unit Tests
- [x] T004 Create root `CMakeLists.txt` with C++20, strict warnings, pkg-config/Qt6 discovery, CTest, and install targets
- [x] T005 Implement `core/version.h` and `core/logger.{h,cpp}`
- [x] T006 Implement `core/config.{h,cpp}` with TOML parsing/serialization, validation, XDG paths, and atomic writes
- [x] T007 Implement `core/device_discovery.{h,cpp}` (sysfs/udev/evdev touchpad discovery, axis bounds, backlight & permission diagnostics)
- [x] T008 Implement `core/evdev_reader.{h,cpp}` (passive read-only `O_RDONLY` `libevdev` RAII reader, `SYN_DROPPED` resync, hotplug recovery)
- [x] T009 Implement `core/gesture_engine.{h,cpp}` (MT Protocol B + single-touch fallback, edge zones, corner deadzones, EMA smoothing, thresholds, continuous/discrete gestures, multi-touch & click cancellation)
- [x] T010 Write and pass unit tests: `tests/test_gesture_engine.cpp` and `tests/test_config.cpp`

## Phase 3: System Integrations, OSD, Daemon & CLI (`asus-smart-gesture`)
- [x] T011 Implement `actions/audio_controller.{h,cpp}` (PipeWire/WirePlumber via `wpctl`)
- [x] T012 Implement `actions/brightness_controller.{h,cpp}` (sysfs read + `systemd-logind` D-Bus `SetBrightness` + `brightnessctl` fallback + optional `ddcutil`)
- [x] T013 Implement `actions/media_controller.{h,cpp}` (native `Qt6DBus` MPRIS2 client)
- [x] T014 Implement `actions/hyprland_controller.{h,cpp}` (Hyprland UNIX socket IPC for workspace navigation, active window class, shortcuts, rounding)
- [x] T015 Implement `actions/action_dispatcher.{h,cpp}` (extensible registry, built-in actions, custom commands, app-specific overrides, dry-run)
- [x] T016 Implement `osd/osd_backend.{h,cpp}`, `osd/omarchy_osd.{h,cpp}`, and `osd/wayland_osd.{h,cpp}` (`LayerShellQt` focus-free overlay)
- [x] T017 Implement `daemon/daemon_runner.{h,cpp}` (signal handling, hot-reload watcher, hotplug retry, user-only UNIX telemetry/control socket)
- [x] T018 Implement `cli/cli.{h,cpp}` and `cli/main.cpp` (`daemon`, `devices`, `diagnose`, `monitor`, `calibrate`, `status`, `config`, `version`)
- [x] T019 Write and pass `tests/test_action_dispatcher.cpp` and `tests/test_cli.cpp`

## Phase 4: Native Wayland Qt6/QML GUI & StatusNotifierItem System Tray (`asus-smart-gesture-gui`)
- [x] T020 Implement `gui/theme.{h,cpp}` (live Omarchy `colors.toml` watcher + Hyprland rounding)
- [x] T021 Implement `tray/status_notifier.{h,cpp}` (native D-Bus `org.kde.StatusNotifierItem` + `com.canonical.dbusmenu` for Omarchy tray)
- [x] T022 Implement `gui/settings_backend.{h,cpp}` (live config read/write, daemon socket client, systemd user service control, diagnostics, interactive calibration)
- [x] T023 Implement QML UI (`Main.qml`, `TouchpadCanvas.qml`, `FirstRunBanner.qml`, `GesturesPage.qml`, `CalibrationPage.qml`, `OsdAndAppPage.qml`, `DiagnosticsPage.qml`, `OsdOverlay.qml`)
- [x] T024 Lint all QML with `qmllint`, write & pass offscreen `tests/test_gui.cpp`, and visually verify with `omarchy agent look app`

## Phase 5: Packaging, Scripts, CI & Complete Documentation
- [x] T025 Add `packaging/udev/60-asus-smart-gesture.rules`, `packaging/systemd/asus-smart-gesture.service`, `.desktop`, SVG icon, `config/config.example.toml`
- [x] T026 Add Arch Linux `packaging/arch/PKGBUILD` & `asus-smart-gesture.install`, `scripts/install.sh`, `scripts/uninstall.sh`
- [x] T027 Add `.github/workflows/ci.yml`
- [x] T028 Write comprehensive docs: `README.md`, `INSTALL.md`, `CONTRIBUTING.md`, `CHANGELOG.md`, `SECURITY.md`, `CODE_OF_CONDUCT.md`, `docs/ARCHITECTURE.md`, `docs/CONFIGURATION.md`, `docs/TROUBLESHOOTING.md`, `docs/DEVELOPMENT.md`

## Phase 6: Final Verification & Release Readiness
- [x] T029 Run full build, `qmllint`, `ctest`, CLI hardware diagnostics, install/uninstall dry-run checks, and clean Git history audit
