# Troubleshooting Guide

Start every troubleshooting session with:

```bash
asus-smart-gesture diagnose
asus-smart-gesture devices
```

## 1. `Cannot open /dev/input/eventX: Permission denied`

**Cause**: By default, `/dev/input/event*` is owned by `root:input` (`0660`), and standard desktop users are not in the `input` group.

**Fix (Recommended — seat-scoped touchpad-only access)**:
```bash
sudo install -Dm644 packaging/udev/60-asus-smart-gesture.rules /etc/udev/rules.d/60-asus-smart-gesture.rules
sudo udevadm control --reload-rules
sudo udevadm trigger --subsystem-match=input --action=change
```
Verify immediately (no logout required):
```bash
getfacl /dev/input/event5   # should show user:<your-user>:rw-
asus-smart-gesture diagnose
```

## 2. Touchpad Not Detected (`No touchpad detected`)

1. Run `asus-smart-gesture devices --json` to see all discovered touchpads.
2. Check kernel input devices: `cat /proc/bus/input/devices | grep -i -A6 touchpad`.
3. If your touchpad name is unusual, set `device = "/dev/input/eventX"` or a name substring in `~/.config/asus-smart-gesture/config.toml`.

## 3. Accidental Triggers While Moving Cursor

- Increase `general.corner_deadzone` (e.g. `0.10`) or narrow `edges.<edge>.zone_width` (e.g. `0.07`).
- Run interactive calibration to match your natural edge reach:
  ```bash
  asus-smart-gesture calibrate
  ```
- Confirm `cancel_on_multitouch = true` and `cancel_on_click = true`.

## 4. Brightness Gesture Has No Effect

- Check discovered backlights: `asus-smart-gesture devices`.
- Verify `systemd-logind` session or `brightnessctl`:
  ```bash
  brightnessctl -l
  ```
- For external monitors over DisplayPort/HDMI/USB-C, install `ddcutil` and enable `brightness.include_external_ddc = true`.

## 5. Volume Gesture Has No Effect

- Verify PipeWire / WirePlumber is active:
  ```bash
  wpctl get-volume @DEFAULT_AUDIO_SINK@
  ```
- Ensure `wireplumber` is installed and running (`systemctl --user status wireplumber`).

## 6. Media Gestures Don't Control My Player

- Confirm your media player exposes MPRIS2 on session D-Bus:
  ```bash
  busctl --user list | grep mpris
  ```
- If multiple players are open, set `media.preferred_player = "spotify"` (or leave empty to target the currently playing player).

## 7. OSD Doesn't Appear

- On Omarchy, verify `omarchy-osd -i volume-high -p 50` works.
- On other Wayland compositors, set `osd.backend = "wayland"` in `config.toml` (or in the GUI under **OSD & System**) to use the built-in `LayerShellQt` overlay.

## 8. Viewing Live Logs & Raw Coordinates

```bash
# Service logs
journalctl --user -u asus-smart-gesture.service -f

# Live terminal touch visualizer (no actions executed)
asus-smart-gesture monitor

# Foreground verbose dry-run
asus-smart-gesture daemon --dry-run --verbose
```
