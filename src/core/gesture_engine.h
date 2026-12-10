#pragma once

#include "core/config.h"
#include "core/device_discovery.h"

#include <linux/input.h>

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace asg {

enum class GestureState {
    Idle = 0,
    Armed,
    Active,
    Cancelled,
};

std::string_view gesture_state_name(GestureState state);

enum class GestureDirection {
    None = 0,
    Up,
    Down,
    Left,
    Right,
    Tap,
};

std::string_view gesture_direction_name(GestureDirection dir);

struct GestureEvent {
    Edge edge = Edge::None;
    GestureDirection direction = GestureDirection::None;
    std::string action;          // Resolved action name (e.g. "volume_up", "media_next")
    double norm_x = 0.0;
    double norm_y = 0.0;
    int steps = 1;               // Number of discrete steps emitted
    int64_t timestamp_ms = 0;
};

struct TouchSnapshot {
    double x = 0.0;              // Normalized [0..1]
    double y = 0.0;              // Normalized [0..1]
    int active_fingers = 0;
    bool button_pressed = false;
    Edge edge = Edge::None;
    GestureState state = GestureState::Idle;
    int64_t timestamp_ms = 0;
};

class GestureEngine {
public:
    GestureEngine(Config config, AxisRange x_axis, AxisRange y_axis);

    void update_config(const Config& config);
    void set_axes(AxisRange x_axis, AxisRange y_axis);
    void reset();

    // Feed a raw Linux input_event (from libevdev or unit test fixture).
    // Returns any gesture events triggered on SYN_REPORT.
    std::vector<GestureEvent> process_event(const input_event& ev);

    const TouchSnapshot& snapshot() const { return snapshot_; }
    GestureState state() const { return state_; }
    Edge active_edge() const { return active_edge_; }

    static bool is_discrete_action(std::string_view action);

private:
    static constexpr size_t kMaxSlots = 16;

    struct Slot {
        int32_t tracking_id = -1;
        int32_t raw_x = 0;
        int32_t raw_y = 0;
        bool has_x = false;
        bool has_y = false;
        bool active() const { return tracking_id >= 0; }
    };

    double normalize_x(int32_t raw) const;
    double normalize_y(int32_t raw) const;
    Edge classify_edge(double nx, double ny) const;
    bool within_edge_corridor(Edge edge, double nx, double ny) const;
    int count_active_fingers() const;
    const Slot* first_active_slot() const;

    void handle_frame(int64_t timestamp_ms, std::vector<GestureEvent>& out);
    void emit_step(Edge edge, bool positive_semantic, double nx, double ny,
                   int64_t timestamp_ms, std::vector<GestureEvent>& out);

    Config config_;
    AxisRange x_axis_;
    AxisRange y_axis_;

    std::array<Slot, kMaxSlots> slots_{};
    size_t current_slot_ = 0;
    bool saw_mt_protocol_ = false;
    bool st_touch_active_ = false;
    int32_t st_raw_x_ = 0;
    int32_t st_raw_y_ = 0;
    bool button_pressed_ = false;

    GestureState state_ = GestureState::Idle;
    Edge active_edge_ = Edge::None;
    int prev_active_fingers_ = 0;

    double start_x_ = 0.0;
    double start_y_ = 0.0;
    double filtered_x_ = 0.0;
    double filtered_y_ = 0.0;
    double prev_raw_x_ = 0.0;
    double prev_raw_y_ = 0.0;
    double anchor_axis_ = 0.0;
    double max_travel_ = 0.0;
    int last_step_sign_ = 0;     // +1 or -1 for reversal hysteresis deadband
    int64_t start_time_ms_ = 0;
    int64_t last_discrete_ms_ = 0;

    TouchSnapshot snapshot_{};
};

}  // namespace asg
