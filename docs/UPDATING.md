# Updating & Upgrading Guide

This guide explains how to safely update **ASUS Smart Gesture** to the latest version while preserving your personal configuration (`~/.config/asus-smart-gesture/config.toml`), how config schema migrations work, and how to roll back if needed.

## Check Your Current Version

From the settings app, press `Ctrl+U` or click **Updates** in the sidebar / **Diagnostics → About & Updates** to check GitHub Releases directly. You can also check from the terminal:

```bash
asus-smart-gesture version
asus-smart-gesture status
```

Compare against the latest release tags on [GitHub Releases](https://github.com/IHosseini083/asus-smart-gesture-omarchy/releases) or [CHANGELOG.md](../CHANGELOG.md).

---

## Method 1: One-Command Update (Source Install — Recommended)

If you installed from a Git clone using `./scripts/install.sh`, run:

```bash
cd /path/to/asus-smart-gesture-omarchy
./scripts/update.sh
```

What `scripts/update.sh` does automatically:
1. Verifies your Git working tree is clean (refuses to overwrite local edits).
2. Fetches and fast-forwards the latest commits from `origin/main`.
3. Rebuilds, runs the automated test suite (`ctest`), and installs updated binaries, desktop file, icon, systemd unit, and udev rule.
4. Reloads `systemd --user` and restarts `asus-smart-gesture.service` cleanly.
5. Preserves your existing `~/.config/asus-smart-gesture/config.toml` untouched.

Optional flags:
- `./scripts/update.sh --no-udev` — skip `sudo` udev rule reinstall when upgrading between minor versions whose udev rules haven't changed.
- `./scripts/update.sh --prefix=$HOME/.local` — match a custom user-local install prefix.

---

## Method 2: Manual Update from Source

```bash
cd /path/to/asus-smart-gesture-omarchy
git fetch --tags origin
git pull --ff-only origin main
./scripts/install.sh --enable-service
systemctl --user daemon-reload
systemctl --user restart asus-smart-gesture.service
```

---

## Method 3: Arch Linux Package (`PKGBUILD`) Upgrade

If you installed via `pacman` / `makepkg`:

```bash
cd /path/to/asus-smart-gesture-omarchy
git pull --ff-only origin main
cd packaging/arch
makepkg -si
systemctl --user daemon-reload
systemctl --user restart asus-smart-gesture.service
```

---

## Post-Update Verification

After updating, confirm everything is healthy:

```bash
asus-smart-gesture version
asus-smart-gesture diagnose
asus-smart-gesture status
```

If you keep the GUI or system tray running (`asus-smart-gesture-gui --tray`), close and relaunch it so it picks up the newly installed UI binary.

---

## Configuration Preservation & Schema Migrations

- **Your settings are never overwritten** during updates: `asus-smart-gesture config init` only creates `~/.config/asus-smart-gesture/config.toml` if it does not exist.
- `config.toml` carries `schema_version = 1`. When new options are introduced in minor releases, missing keys automatically take safe defaults.
- Validate your existing configuration against a new version at any time:
  ```bash
  asus-smart-gesture config validate
  ```
- Before major upgrades, you can optionally back up your settings:
  ```bash
  cp ~/.config/asus-smart-gesture/config.toml ~/.config/asus-smart-gesture/config.toml.bak
  ```

### Notable Upgrade Notes

- **Upgrading from `v0.1.0` → `v0.2.0+`**:
  - The seat-scoped touchpad udev rule was renamed from `60-asus-smart-gesture.rules` to `70-asus-smart-gesture.rules` so it executes after `60-input-id.rules` and before `73-seat-late.rules`.
  - Running `./scripts/update.sh` (without `--no-udev`) or `./scripts/install.sh` automatically removes the legacy `60-` file and applies `70-asus-smart-gesture.rules` immediately with no logout required.

---

## Rolling Back to a Previous Release

Every release is tagged with Semantic Versioning (`vX.Y.Z`). To revert to an earlier tag (for example `v0.2.0`):

```bash
cd /path/to/asus-smart-gesture-omarchy
git fetch --tags origin
git checkout v0.2.0
./scripts/install.sh --enable-service
systemctl --user restart asus-smart-gesture.service
```

To return to the latest `main` branch later:

```bash
git checkout main
./scripts/update.sh
```
