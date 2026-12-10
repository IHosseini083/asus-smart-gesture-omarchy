# Development Guide

## Prerequisites

Install Arch/Omarchy development packages:

```bash
sudo pacman -S --needed \
  base-devel cmake pkgconf \
  libevdev systemd-libs tomlplusplus \
  qt6-base qt6-declarative qt6-wayland qt6-svg layer-shell-qt \
  wireplumber
```

## Building

```bash
cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -DASG_BUILD_TESTS=ON
cmake --build build -j"$(nproc)"
```

Build options:
- `-DASG_BUILD_TESTS=ON|OFF` — build automated unit/integration/GUI tests
- `-DASG_BUILD_DAEMON=ON|OFF` — build `asus-smart-gesture` daemon & CLI
- `-DASG_BUILD_GUI=ON|OFF` — build `asus-smart-gesture-gui` Qt6/QML app & tray

## Running Tests & Linters

### 1. Automated Test Suite (Core + Actions + CLI + Offscreen Qt6/QML GUI)
```bash
ctest --test-dir build --output-on-failure -V
```

### 2. QML Static Linting
```bash
/usr/lib/qt6/bin/qmllint --unqualified disable src/gui/qml/*.qml
```

### 3. Shell & PKGBUILD Syntax Verification
```bash
bash -n scripts/install.sh scripts/uninstall.sh packaging/arch/PKGBUILD packaging/arch/asus-smart-gesture.install
```

### 4. Offscreen Visual Rendering Check
Capture a screenshot of the settings GUI without opening a live window:
```bash
QT_QPA_PLATFORM=offscreen OMARCHY_LOOK_SCREENSHOT=/tmp/asg-gui.png ./build/asus-smart-gesture-gui
```

## Debugging & Sanitizers

To compile with AddressSanitizer + UndefinedBehaviorSanitizer:

```bash
cmake -B build-asan -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
cmake --build build-asan -j"$(nproc)"
ctest --test-dir build-asan --output-on-failure
```

## Project Layout

- `src/core/` — Pure C++20 library (no Qt/Wayland/Hyprland dependencies)
- `src/actions/` — PipeWire, Backlight/logind/DDC, MPRIS2 D-Bus, Hyprland IPC, ActionDispatcher
- `src/osd/` — Omarchy native OSD & built-in `LayerShellQt` Wayland overlay
- `src/daemon/` — Event loop, `signalfd`, `inotify` config hot-reload, UNIX IPC server
- `src/cli/` — Subcommand router, diagnostics, monitor, and terminal calibrator
- `src/tray/` — Native D-Bus `org.kde.StatusNotifierItem` + `com.canonical.dbusmenu`
- `src/gui/` — Qt6/QML Material interface, live Omarchy theme watcher, and `SettingsBackend`
- `specs/001-touchpad-edge-gestures/` — Spec Kit specification, hardware research, plan, data model, and task list
