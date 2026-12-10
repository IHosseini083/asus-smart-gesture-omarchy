# Implementation Plan: ASUS Smart Gesture

**Spec**: `specs/001-touchpad-edge-gestures/spec.md`  
**Stack**: C++20, CMake 3.22+, `libevdev`, `libudev`, `tomlplusplus`, `Qt6` (Core, DBus, Gui, Quick, QuickControls2, WaylandClient, Svg, Test), `LayerShellQt`

## 1. Repository & Module Architecture

```text
asus-smart-gesture/
├── CMakeLists.txt                       # Top-level build, compiler warnings, CTest, install rules
├── packaging/
│   ├── arch/
│   │   ├── PKGBUILD                     # AUR-ready Arch Linux package
│   │   └── asus-smart-gesture.install   # Post-install / post-remove udev & user hint hooks
│   ├── systemd/
│   │   └── asus-smart-gesture.service   # Hardened systemd --user unit
│   ├── udev/
│   │   └── 60-asus-smart-gesture.rules  # Seat-scoped uaccess rule for ID_INPUT_TOUCHPAD=1
│   └── desktop/
│       ├── asus-smart-gesture.desktop   # App launcher entry
│       └── asus-smart-gesture.svg       # Clean vector icon
├── config/
│   └── config.example.toml              # Documented example configuration
├── scripts/
│   ├── install.sh                       # One-command build + install + udev + optional service
│   └── uninstall.sh                     # Safe reversible removal with config preserve/delete prompt
├── src/
│   ├── core/                            # Pure C++20 library (ZERO Qt/Wayland dependency)
│   │   ├── version.h                    # Semantic version constants (0.1.0)
│   │   ├── logger.{h,cpp}               # Structured thread-safe logger with verbosity levels
│   │   ├── config.{h,cpp}               # TOML config structs, validation, atomic save, defaults
│   │   ├── device_discovery.{h,cpp}     # sysfs + libudev + libevdev touchpad & backlight discovery
│   │   ├── evdev_reader.{h,cpp}         # RAII O_RDONLY libevdev reader with poll() & hotplug/resume
│   │   └── gesture_engine.{h,cpp}       # MT Protocol B state machine, zones, EMA smoothing, thresholds
│   ├── actions/                         # System & desktop action executors
│   │   ├── action_dispatcher.{h,cpp}    # Extensible action registry & app-specific rule resolver
│   │   ├── audio_controller.{h,cpp}     # PipeWire/WirePlumber control (wpctl) + volume reader
│   │   ├── brightness_controller.{h,cpp}# sysfs + logind D-Bus SetBrightness + brightnessctl + ddcutil
│   │   ├── media_controller.{h,cpp}     # Native QtDBus MPRIS2 controller (PlayPause/Next/Prev + metadata)
│   │   └── hyprland_controller.{h,cpp}  # Direct Hyprland UNIX socket IPC (active window, dispatch, rounding)
│   ├── osd/                             # On-screen display abstraction
│   │   ├── osd_backend.{h,cpp}          # Strategy selector: auto | omarchy | wayland | none
│   │   ├── omarchy_osd.{h,cpp}          # Native Omarchy Quickshell OSD integration
│   │   └── wayland_osd.{h,cpp}          # Built-in focus-free LayerShellQt Wayland overlay OSD
│   ├── daemon/
│   │   └── daemon_runner.{h,cpp}        # Event loop, signal handling (SIGTERM/SIGINT/SIGHUP), inotify config reload, live Unix status socket
│   ├── cli/
│   │   ├── cli.{h,cpp}                  # Subcommands: daemon, devices, diagnose, monitor, calibrate, status, config, version
│   │   └── main.cpp                     # Daemon/CLI entry point (asus-smart-gesture)
│   ├── tray/
│   │   └── status_notifier.{h,cpp}      # Native D-Bus org.kde.StatusNotifierItem + DBusMenu for Omarchy bar
│   └── gui/
│       ├── gui_main.cpp                 # GUI/Tray entry point (asus-smart-gesture-gui)
│       ├── theme.{h,cpp}                # Live Omarchy colors.toml watcher + Hyprland rounding
│       ├── settings_backend.{h,cpp}     # QObject bridge for config, systemd service, diagnostics, live preview & calibration
│       ├── qml/
│       │   ├── Main.qml                 # Adaptive window with navigation rail & keyboard shortcuts
│       │   ├── TouchpadCanvas.qml       # Interactive real-time touchpad zone & finger visualizer
│       │   ├── FirstRunBanner.qml       # Guided compatibility, permission & service onboarding
│       │   ├── GesturesPage.qml         # Left/Right/Top/Bottom edge controls, sensitivity, steps, direction, actions
│       │   ├── CalibrationPage.qml      # Interactive edge calibration & live gesture tester
│       │   ├── OsdAndAppPage.qml        # OSD backend/position/scale, tray, device picker, logging
│       │   ├── DiagnosticsPage.qml      # Hardware, permissions, service logs & copyable report
│       │   └── OsdOverlay.qml           # LayerShellQt native Wayland OSD QML surface
│       └── resources.qrc
├── tests/
│   ├── test_gesture_engine.cpp          # Pure C++ unit tests for MT tracking, zones, smoothing, cancellation
│   ├── test_config.cpp                  # TOML load, save, validation, defaults, edge cases
│   ├── test_action_dispatcher.cpp       # Action mapping, inversion, app overrides, dry-run
│   ├── test_cli.cpp                     # CLI subcommands (version, config validate, devices --json, diagnose --json)
│   └── test_gui.cpp                     # Offscreen Qt6/QML window & backend tests (fails on QML warnings)
├── .github/workflows/ci.yml             # Arch Linux CI: build, qmllint, ctest, packaging lint
└── docs/                                # ARCHITECTURE.md, CONFIGURATION.md, TROUBLESHOOTING.md, DEVELOPMENT.md
```

## 2. Two-Binary Clean Separation

1. **`asus-smart-gesture`** (Core daemon + CLI + optional headless `LayerShellQt` OSD helper):
   - Minimal dependencies for background execution (`libevdev`, `libudev`, `toml++`, `Qt6Core`, `Qt6DBus`).
   - Runs under `systemd --user` with strict sandboxing, zero GUI window overhead, ~6–10 MB RSS.
   - Exposes a local user-only runtime UNIX socket (`$XDG_RUNTIME_DIR/asus-smart-gesture.sock`, mode `0600`) for live telemetry streaming (finger coordinates + recognized gestures to the GUI live visualizer/calibrator), pause/resume toggle, and instant config reload!
2. **`asus-smart-gesture-gui`** (Graphical Settings, Calibration, First-Run Wizard, Optional Tray & Native Wayland OSD):
   - Native Wayland Qt6/QML Material app launched from the Omarchy app launcher (`asus-smart-gesture.desktop`) or CLI (`asus-smart-gesture-gui --tray` / `--osd`).
   - Connects to the daemon's runtime socket for live finger visualization, gesture test feedback, and pause/resume; also reads/writes `~/.config/asus-smart-gesture/config.toml` atomically, triggering instant daemon reload.

## 3. Verification & Quality Gates

1. `cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -DASG_BUILD_TESTS=ON` — zero compiler warnings.
2. `/usr/lib/qt6/bin/qmllint --unqualified disable src/gui/qml/*.qml` — zero QML errors.
3. `ctest --test-dir build --output-on-failure` — all C++ core, integration, CLI, and offscreen QML tests pass.
4. `omarchy agent look app` — visual offscreen rendering check of the GUI in dark and light Omarchy themes.
5. Real hardware CLI checks (`devices`, `diagnose`, `config validate`, `dry-run` simulation) on the ASUS ExpertBook P5405CSA.
