# Configuration Reference

Configuration is stored as human-readable TOML at:

```text
~/.config/asus-smart-gesture/config.toml
```

(Or `$XDG_CONFIG_HOME/asus-smart-gesture/config.toml` when `XDG_CONFIG_HOME` is set.)

Changes saved via the GUI or your text editor are **hot-reloaded automatically** via `inotify` without restarting the service. Validate manual edits anytime with:

```bash
asus-smart-gesture config validate
```

## Sections & Options

### `[general]`
| Key | Type | Default | Range / Values | Description |
|-----|------|---------|----------------|-------------|
| `enabled` | bool | `true` | `true` / `false` | Master enable toggle |
| `device` | string | `"auto"` | `"auto"`, name substring, or `/dev/input/eventX` | Touchpad device selector |
| `log_level` | string | `"info"` | `error`, `warn`, `info`, `debug`, `trace` | Logging verbosity |
| `dry_run` | bool | `false` | `true` / `false` | Log recognized gestures without executing actions |
| `paused` | bool | `false` | `true` / `false` | Initial paused state |
| `cancel_on_multitouch` | bool | `true` | `true` / `false` | Abort edge gesture when ≥2 fingers touch |
| `cancel_on_click` | bool | `true` | `true` / `false` | Abort edge gesture on clickpad press |
| `corner_deadzone` | float | `0.08` | `0.00` – `0.30` | Corner exclusion fraction to prevent zone overlap |
| `smoothing_alpha` | float | `0.35` | `0.05` – `1.00` | EMA coordinate smoothing (lower = smoother) |
| `min_gesture_duration_ms` | int | `25` | `0` – `500` | Ignore ultra-brief accidental brushes |
| `tap_max_duration_ms` | int | `220` | `50` – `600` | Maximum duration for edge tap actions |
| `palm_reject_edge_jump` | float | `0.25` | `0.05` – `0.80` | Cancel gesture on sudden coordinate jump |

### `[volume]`
| Key | Default | Range | Description |
|-----|---------|-------|-------------|
| `backend` | `"auto"` | `auto`, `wpctl`, `omarchy` | Audio controller backend |
| `step_percent` | `3` | `1` – `25` | Volume increment per gesture step |
| `max_percent` | `100` | `50` – `150` | Maximum volume ceiling |

### `[brightness]`
| Key | Default | Range | Description |
|-----|---------|-------|-------------|
| `backend` | `"auto"` | `auto`, `logind`, `brightnessctl` | Backlight write mechanism |
| `device` | `"auto"` | `"auto"` or sysfs name | Target `/sys/class/backlight/*` device |
| `step_percent` | `5` | `1` – `25` | Brightness increment per gesture step |
| `min_percent` | `1` | `0` – `20` | Safe minimum floor so display stays visible |
| `include_external_ddc` | `false` | `true` / `false` | Also adjust external displays via `ddcutil` |

### `[media]`
| Key | Default | Range | Description |
|-----|---------|-------|-------------|
| `backend` | `"mpris"` | `mpris` | Native D-Bus MPRIS2 controller |
| `preferred_player` | `""` | player name substring | Prioritize specific player (empty = active playing) |
| `cooldown_ms` | `350` | `100` – `2000` | Debounce between discrete track skips |

### `[osd]`
| Key | Default | Values | Description |
|-----|---------|--------|-------------|
| `enabled` | `true` | `true` / `false` | Enable visual OSD feedback |
| `backend` | `"auto"` | `auto`, `omarchy`, `wayland`, `none` | Prefer `omarchy-osd` on Omarchy or built-in LayerShell OSD |
| `position` | `"bottom-center"` | `top-center`, `bottom-center`, `top-right`, `bottom-right` | Built-in Wayland OSD anchor |
| `scale` | `1.0` | `0.75` – `2.0` | Built-in Wayland OSD scale factor |
| `duration_ms` | `1200` | `300` – `5000` | Auto-dismiss timeout |

### `[edges.left]`, `[edges.right]`, `[edges.top]`, `[edges.bottom]`
| Key | Default (L / R / T / B) | Range | Description |
|-----|--------------------------|-------|-------------|
| `enabled` | `true` / `true` / `true` / `false` | bool | Enable this edge zone |
| `zone_width` | `0.09` / `0.09` / `0.11` / `0.09` | `0.03` – `0.35` | Active border thickness (fraction of touchpad) |
| `activation_threshold` | `0.04` / `0.04` / `0.10` / `0.10` | `0.01` – `0.40` | Travel required to activate gesture |
| `step_distance` | `0.045` / `0.045` / `0.18` / `0.18` | `0.01` – `0.40` | Travel per step after activation |
| `invert` | `false` | bool | Reverse slide direction |
| `action_increase` | `volume_up` / `brightness_up` / `media_next` / `workspace_next` | action | Up (L/R) or Right (T/B) action |
| `action_decrease` | `volume_down` / `brightness_down` / `media_previous` / `workspace_prev` | action | Down (L/R) or Left (T/B) action |
| `action_tap` | `none` / `none` / `media_play_pause` / `none` | action | Optional quick edge tap action |

## Available Action Strings

- **Built-in**: `none`, `volume_up`, `volume_down`, `volume_mute`, `brightness_up`, `brightness_down`, `media_next`, `media_previous`, `media_play_pause`, `workspace_next`, `workspace_prev`
- **Hyprland dispatcher**: `hypr:<dispatcher> <args>` (e.g. `hypr:fullscreen 1`)
- **Hyprland shortcut**: `shortcut:<MODS>,<KEY>` (e.g. `shortcut:CTRL,Tab`)
- **Custom command**: `cmd:<shell command>` (e.g. `cmd:omarchy-capture-screenshot`)

## Application-Specific Overrides (`[[app_rules]]`)

Override any edge's actions when a specific Hyprland window class is focused:

```toml
[[app_rules]]
match_class = "firefox"
edge = "top"
action_increase = "shortcut:CTRL,Tab"
action_decrease = "shortcut:CTRL SHIFT,Tab"
action_tap = "none"
```

See [config/config.example.toml](../config/config.example.toml) for a complete template.
