# ASUS Smart Gesture

A standalone, native Linux touchpad edge-gesture utility built for **Omarchy Linux** and **Hyprland** (Wayland), verified on the **ASUS ExpertBook P5 (P5405CSA)** and designed to work cleanly across modern Linux laptops.

Slide one finger along the outer edges of your touchpad to control **system volume**, **display brightness**, and **media playback** — with **zero cursor latency**, **zero exclusive device grabbing**, native **Omarchy OSD** / **Wayland LayerShell** feedback, an intuitive **Qt6/QML Wayland settings & calibration app**, and optional **system tray** integration.

![ASUS Smart Gesture Settings GUI](docs/images/settings-gui.png)

## Key Features

- **Fail-Safe Passive Input Architecture**: Opens your touchpad strictly read-only (`O_RDONLY` via `libevdev`) — never calls `EVIOCGRAB` or injects virtual `uinput` devices. Normal cursor movement, tapping, clickpad clicks, scrolling, and Hyprland 3/4-finger gestures remain 100% untouched even if the service stops or crashes.
- **Left Edge — System Volume**: Smooth upward/downward slides adjust PipeWire/WirePlumber volume (`wpctl`) with configurable step size, sensitivity, max cap, and inversion.
- **Right Edge — Display Brightness**: Automatically discovers `/sys/class/backlight/*` devices (unprivileged via `systemd-logind` D-Bus with `brightnessctl` fallback) and optionally controls external monitors via `ddcutil`.
- **Top Edge — Media Controls**: Native session D-Bus MPRIS2 (`org.mpris.MediaPlayer2.*`) track skipping and optional quick-tap Play/Pause with zero `playerctl` dependency.
- **Extensible Action System**: Built-in support for Hyprland workspace navigation, custom shortcuts (`shortcut:`), Hyprland dispatchers (`hypr:`), custom commands (`cmd:`), and active window-class rules (`[[app_rules]]`).
- **Native Omarchy & Wayland Experience**: Live-follows Omarchy's active theme (`colors.toml`) and Hyprland corner rounding, integrates with native `omarchy-osd` or its built-in focus-free `LayerShellQt` overlay, and supports Omarchy's `StatusNotifierItem` bar tray.
- **Zero-Friction Setup & Calibration**: Guided first-run checks, interactive live touchpad visualizer & calibration, instant hot-reload TOML config (`~/.config/asus-smart-gesture/config.toml`), and reversible installation/uninstallation.

## Supported Environments & Verified Hardware

| Component | Verified Environment |
|-----------|----------------------|
| **Hardware** | ASUS ExpertBook P5 (`P5405CSA`) — ELAN I2C Clickpad `ASCE1203:00 04F3:330C` |
| **Distribution** | Omarchy Linux 4.6.1 (Arch Linux based), kernel `7.3.6-omarchy` |
| **Compositor** | Hyprland `0.57+` (Wayland) |
| **Audio** | PipeWire + WirePlumber (`wpctl`) |
| **Display** | Linux sysfs backlight (`intel_backlight`) + `systemd-logind` / `brightnessctl` / optional `ddcutil` |
| **Media** | Any MPRIS2-compatible player over session D-Bus |
| **Service Manager** | `systemd --user` |

Any Linux laptop with an `evdev` multitouch (Protocol B) or single-touch absolute touchpad is supported through dynamic hardware discovery — no device paths or axis bounds are hardcoded.

## Installation

See [INSTALL.md](INSTALL.md) for full details.

### Method 1: One-Command Install Script (Recommended from source)

```bash
git clone https://github.com/IHosseini083/asus-smart-gesture-omarchy.git
cd asus-smart-gesture-omarchy
./scripts/install.sh
```

The installer verifies dependencies, builds and tests the binaries, installs the seat-scoped touchpad udev rule (no logout required!), initializes default settings, runs hardware diagnostics, and offers to enable the `systemd --user` service.

### Method 2: Arch Linux Package (`PKGBUILD` / AUR-ready)

```bash
cd packaging/arch
makepkg -si
systemctl --user daemon-reload
systemctl --user enable --now asus-smart-gesture.service
```

## Quick Start

1. **Check hardware & permissions**:
   ```bash
   asus-smart-gesture diagnose
   ```
2. **Open the graphical settings & calibration app** from your launcher (`Super + Space` → **ASUS Smart Gesture**) or terminal:
   ```bash
   asus-smart-gesture-gui
   ```
   Or start minimized in the Omarchy system tray:
   ```bash
   asus-smart-gesture-gui --tray
   ```
3. **Try gestures immediately** — or test safely without changing system state using dry-run mode:
   ```bash
   asus-smart-gesture daemon --dry-run --verbose
   ```

## Default Gesture Reference

| Touchpad Edge | Gesture | Default Action | Backend |
|---------------|---------|----------------|---------|
| **Left Edge** | Slide Up / Down | Volume Up / Down (`±3%`) | PipeWire / WirePlumber (`wpctl`) |
| **Right Edge** | Slide Up / Down | Brightness Up / Down (`±5%`) | `systemd-logind` / sysfs backlight / `brightnessctl` |
| **Top Edge** | Slide Right / Left | Next / Previous Track | Native D-Bus MPRIS2 |
| **Top Edge** | Short Tap | Play / Pause | Native D-Bus MPRIS2 |
| **Bottom Edge** | Slide Right / Left *(disabled by default)* | Next / Previous Workspace | Hyprland UNIX Socket IPC |

Multi-finger touches (2/3/4 fingers) and clickpad clicks immediately cancel any active edge gesture so normal scrolling and Hyprland gestures are never disrupted.

## Configuration & Customization

- **Graphical Settings**: Use **ASUS Smart Gesture** (`asus-smart-gesture-gui`) to adjust edge zones, sensitivity, steps, direction inversion, action mappings, OSD style, and interactive calibration. Changes save atomically and hot-reload automatically.
- **Manual TOML Config**: Edit `~/.config/asus-smart-gesture/config.toml` directly (see [docs/CONFIGURATION.md](docs/CONFIGURATION.md) and [config/config.example.toml](config/config.example.toml)).
- **CLI Config Helpers**:
  ```bash
  asus-smart-gesture config path       # Print active config path
  asus-smart-gesture config validate   # Validate syntax and ranges
  asus-smart-gesture config reset      # Restore clean defaults
  asus-smart-gesture calibrate         # Interactive terminal calibration
  asus-smart-gesture monitor           # Live coordinate & gesture viewer
  ```

## Service Management

```bash
systemctl --user status asus-smart-gesture.service
systemctl --user restart asus-smart-gesture.service
journalctl --user -u asus-smart-gesture.service -f

# Runtime daemon controls (via user-only UNIX socket)
asus-smart-gesture status
asus-smart-gesture pause
asus-smart-gesture resume
asus-smart-gesture reload
```

## Updating

Keep your installation up to date while preserving `~/.config/asus-smart-gesture/config.toml`:

```bash
cd /path/to/asus-smart-gesture-omarchy
./scripts/update.sh
```

For Arch package upgrades, schema migration notes, and rollback instructions, see [docs/UPDATING.md](docs/UPDATING.md).

## Uninstallation

### From Source Install
```bash
./scripts/uninstall.sh
```
Stops and disables the service, removes binaries, desktop file, icon, systemd unit, and udev rule, and prompts whether to keep or delete `~/.config/asus-smart-gesture/`.

### From Pacman / Arch Package
```bash
systemctl --user disable --now asus-smart-gesture.service
sudo pacman -Rns asus-smart-gesture
```

## Troubleshooting

Run `asus-smart-gesture diagnose` for an automated check of your touchpad, permissions, PipeWire, backlight, and Wayland session. For detailed guides and solutions, see [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md).

## Documentation

- [INSTALL.md](INSTALL.md) — Detailed installation and clean removal
- [docs/UPDATING.md](docs/UPDATING.md) — Updating, upgrading, config preservation, and rollbacks
- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) — System design, security model, and input architecture
- [docs/CONFIGURATION.md](docs/CONFIGURATION.md) — Full TOML configuration reference and examples
- [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md) — Diagnostics and common fixes
- [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md) — Building, testing, QML linting, and debugging
- [SECURITY.md](SECURITY.md) — Security model and reporting policy
- [CONTRIBUTING.md](CONTRIBUTING.md) — How to contribute
- [CHANGELOG.md](CHANGELOG.md) — Release history

## License

Released under the [MIT License](LICENSE).
