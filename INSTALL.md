# Installation & Removal Guide

## Prerequisites (Omarchy / Arch Linux)

All required libraries are standard Arch Linux / Omarchy packages:

```bash
sudo pacman -S --needed \
  base-devel cmake pkgconf \
  libevdev systemd-libs tomlplusplus \
  qt6-base qt6-declarative qt6-wayland qt6-svg layer-shell-qt \
  wireplumber
```

Optional packages:
- `brightnessctl` — fallback backlight control if `systemd-logind` D-Bus is unavailable.
- `ddcutil` — external monitor brightness adjustment over DDC/CI.

## Option 1: One-Command Install Script

```bash
./scripts/install.sh
```

Useful flags:
- `--prefix=$HOME/.local` — install binaries into `~/.local/bin` instead of `/usr/local/bin`.
- `--enable-service` — enable and start `asus-smart-gesture.service` non-interactively.
- `--no-udev` — skip installing `/etc/udev/rules.d/70-asus-smart-gesture.rules`.

## Option 2: Arch Linux Package (`PKGBUILD`)

```bash
cd packaging/arch
makepkg -si
```

Then enable the user service:

```bash
systemctl --user daemon-reload
systemctl --user enable --now asus-smart-gesture.service
```

## Touchpad Permissions (Security Note)

By default on Arch/Omarchy, `/dev/input/event*` nodes are owned by `root:input` (`0660`). Rather than adding your user to the broad `input` group (which would expose your keyboard to every user-space process), `asus-smart-gesture` ships a minimal seat-scoped udev rule:

```udev
SUBSYSTEM=="input", KERNEL=="event*", ENV{ID_INPUT_TOUCHPAD}=="1", TAG+="uaccess"
```

This grants read access **only** to touchpad devices and **only** to the physically active console session, and takes effect immediately upon `udevadm trigger` with no logout required.

## Updating

To update an existing source installation while keeping your settings intact:

```bash
./scripts/update.sh
```

See [docs/UPDATING.md](docs/UPDATING.md) for package upgrades, migration notes, and rollbacks.

## Complete Uninstallation

### Script Installation
```bash
./scripts/uninstall.sh
```
Non-interactive flags:
- `--keep-config` — preserve `~/.config/asus-smart-gesture/`
- `--purge-config` — remove `~/.config/asus-smart-gesture/` as well

### Package Installation
```bash
systemctl --user disable --now asus-smart-gesture.service
sudo pacman -Rns asus-smart-gesture
# Optional: remove personal settings
rm -rf ~/.config/asus-smart-gesture
```

Verify no residue remains:
```bash
systemctl --user status asus-smart-gesture.service || true
ls -la "${XDG_RUNTIME_DIR}/asus-smart-gesture.sock" 2>/dev/null || echo "Clean"
```
