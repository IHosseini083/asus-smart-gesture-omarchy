# Data Model & Contracts: ASUS Smart Gesture

## 1. Configuration File Schema (`~/.config/asus-smart-gesture/config.toml`)

```toml
schema_version = 1

[general]
enabled = true
device = "auto"                  # "auto", device name substring, or "/dev/input/eventX"
log_level = "info"               # "error" | "warn" | "info" | "debug" | "trace"
dry_run = false
paused = false
cancel_on_multitouch = true      # Immediately cancel edge gesture if >= 2 fingers touch
cancel_on_click = true           # Immediately cancel edge gesture if clickpad button pressed
corner_deadzone = 0.08           # Normalized [0.0..0.30] corner exclusion to avoid zone overlap
smoothing_alpha = 0.35           # EMA smoothing factor (0.05..1.0; 1.0 = raw)
min_gesture_duration_ms = 25     # Ignore ultra-brief accidental brushes
palm_reject_edge_jump = 0.25     # Abort if single-frame jump exceeds this normalized distance

[volume]
backend = "auto"                 # "auto" | "wpctl" | "omarchy"
step_percent = 3                 # 1..25% per gesture step
max_percent = 100                # 50..150%

[brightness]
backend = "auto"                 # "auto" | "logind" | "brightnessctl"
device = "auto"                  # "auto" or sysfs backlight name (e.g. "intel_backlight")
step_percent = 5                 # 1..25% per gesture step
min_percent = 1                  # 0..20% safe minimum
include_external_ddc = false     # Also adjust external monitors via ddcutil when available

[media]
backend = "mpris"                # Native D-Bus MPRIS2
preferred_player = ""            # Optional player name filter (empty = active/playing)
cooldown_ms = 350                # Debounce between discrete track skips

[osd]
enabled = true
backend = "auto"                 # "auto" | "omarchy" | "wayland" | "none"
position = "bottom-center"       # "top-center" | "bottom-center" | "top-right" | "bottom-right"
scale = 1.0                      # 0.75..2.0 (for built-in Wayland OSD)
duration_ms = 1200               # 300..5000 ms

[edges.left]
enabled = true
zone_width = 0.09                # Normalized width [0.03..0.35] from left edge (0.0)
activation_threshold = 0.04      # Normalized travel along axis before first step
step_distance = 0.045            # Normalized travel per continuous step
invert = false
action_increase = "volume_up"    # Slide up
action_decrease = "volume_down"  # Slide down
action_tap = "none"              # Optional short tap action (e.g. "volume_mute")

[edges.right]
enabled = true
zone_width = 0.09                # Normalized width from right edge (1.0)
activation_threshold = 0.04
step_distance = 0.045
invert = false
action_increase = "brightness_up"
action_decrease = "brightness_down"
action_tap = "none"

[edges.top]
enabled = true
zone_width = 0.11                # Normalized height from top edge (0.0)
activation_threshold = 0.10      # Discrete swipe threshold along X
step_distance = 0.18
invert = false
action_increase = "media_next"   # Slide right
action_decrease = "media_previous" # Slide left
action_tap = "media_play_pause"  # Optional top-edge quick tap

[edges.bottom]
enabled = false
zone_width = 0.09
activation_threshold = 0.10
step_distance = 0.18
invert = false
action_increase = "workspace_next"
action_decrease = "workspace_prev"
action_tap = "none"

# Optional application-specific overrides (matched against Hyprland active window class regex/substring)
# [[app_rules]]
# match_class = "spotify"
# edge = "top"
# action_increase = "media_next"
# action_decrease = "media_previous"
# action_tap = "media_play_pause"
```

## 2. Gesture State Machine Model

```text
Idle
  │ (single finger down in edge zone, not in corner deadzone, no button pressed)
  ▼
Armed { edge, start_x, start_y, filtered_x, filtered_y, start_time_ms }
  │
  ├──(2nd finger down OR click button pressed OR finger leaves edge band laterally)──► Cancelled
  │
  ├──(finger lifted before activation_threshold & duration <= tap_max_ms)──► TapTriggered (if action_tap != none) ──► Idle
  │
  └──(axis travel >= activation_threshold && duration >= min_gesture_duration_ms)──► Active
        │
        ├──(continuous edges: Left/Right — emit step whenever accumulated delta >= step_distance)
        ├──(discrete edges: Top/Bottom — emit swipe once per threshold crossing with cooldown)
        ├──(2nd finger down OR click pressed OR large palm jump)──► Cancelled
        └──(finger lifted)──► Idle

Cancelled
  └──(all fingers lifted)──► Idle
```

### Coordinate Normalization
Given evdev axis bounds `[x_min, x_max]` and `[y_min, y_max]`:
- `x_norm = clamp((x - x_min) / (x_max - x_min), 0.0, 1.0)`
- `y_norm = clamp((y - y_min) / (y_max - y_min), 0.0, 1.0)`
- Note Linux touchpad Y-axis increases **downward** (`y=0` is top edge, `y=1` is bottom edge):
  - Slide **upward** means `dy < 0` → maps to `Increase` (volume up / brightness up).
  - Slide **downward** means `dy > 0` → maps to `Decrease` (volume down / brightness down).
  - Slide **right** along top/bottom edge means `dx > 0` → maps to `Increase` (next track / next workspace).
  - Slide **left** along top/bottom edge means `dx < 0` → maps to `Decrease` (previous track / prev workspace).

## 3. Local Daemon Runtime IPC Contract (`$XDG_RUNTIME_DIR/asus-smart-gesture.sock`)

Line-delimited JSON over `AF_UNIX` stream socket (mode `0600`, user-owned):
- Client → Daemon commands:
  - `{"cmd":"status"}` → returns status JSON (`running`, `paused`, `device`, `touch_count`, `last_gesture`, `config_path`, `version`)
  - `{"cmd":"pause"}` / `{"cmd":"resume"}` / `{"cmd":"reload"}`
  - `{"cmd":"subscribe"}` → streams live touch & gesture telemetry events (`{"type":"touch","x":0.04,"y":0.52,"fingers":1,"state":"active","edge":"left"}` and `{"type":"gesture","edge":"left","direction":"up","action":"volume_up","value":58}`) for the GUI live touchpad preview and interactive calibration.
