#include "core/gesture_engine.h"

#include <linux/input-event-codes.h>

#include <algorithm>
#include <cmath>

namespace asg {

namespace {

int64_t event_time_ms(const input_event& ev) {
    return static_cast<int64_t>(ev.input_event_sec) * 1000 +
           static_cast<int64_t>(ev.input_event_usec) / 1000;
}

bool is_vertical_edge(Edge edge) {
    return edge == Edge::Left || edge == Edge::Right;
}

}  // namespace

std::string_view gesture_state_name(GestureState state) {
    switch (state) {
        case GestureState::Idle:      return "idle";
        case GestureState::Armed:     return "armed";
        case GestureState::Active:    return "active";
        case GestureState::Cancelled: return "cancelled";
    }
    return "idle";
}

std::string_view gesture_direction_name(GestureDirection dir) {
    switch (dir) {
        case GestureDirection::None:  return "none";
        case GestureDirection::Up:    return "up";
        case GestureDirection::Down:  return "down";
        case GestureDirection::Left:  return "left";
        case GestureDirection::Right: return "right";
        case GestureDirection::Tap:   return "tap";
    }
    return "none";
}

GestureEngine::GestureEngine(Config config, AxisRange x_axis, AxisRange y_axis)
    : config_(std::move(config)), x_axis_(x_axis), y_axis_(y_axis) {}

void GestureEngine::update_config(const Config& config) {
    config_ = config;
}

void GestureEngine::set_axes(AxisRange x_axis, AxisRange y_axis) {
    x_axis_ = x_axis;
    y_axis_ = y_axis;
    reset();
}

void GestureEngine::reset() {
    for (auto& s : slots_) {
        s = Slot{};
    }
    current_slot_ = 0;
    st_touch_active_ = false;
    button_pressed_ = false;
    state_ = GestureState::Idle;
    active_edge_ = Edge::None;
    prev_active_fingers_ = 0;
    max_travel_ = 0.0;
    last_step_sign_ = 0;
    snapshot_ = TouchSnapshot{};
}

bool GestureEngine::is_discrete_action(std::string_view action) {
    if (action == "volume_up" || action == "volume_down" ||
        action == "brightness_up" || action == "brightness_down" ||
        action == "scroll_up" || action == "scroll_down" ||
        action == "scroll_left" || action == "scroll_right") {
        return false;
    }
    return true;
}

double GestureEngine::normalize_x(int32_t raw) const {
    if (!x_axis_.valid()) return 0.5;
    const double n = static_cast<double>(raw - x_axis_.min) / static_cast<double>(x_axis_.span());
    return std::clamp(n, 0.0, 1.0);
}

double GestureEngine::normalize_y(int32_t raw) const {
    if (!y_axis_.valid()) return 0.5;
    const double n = static_cast<double>(raw - y_axis_.min) / static_cast<double>(y_axis_.span());
    return std::clamp(n, 0.0, 1.0);
}

Edge GestureEngine::classify_edge(double nx, double ny) const {
    const double c = config_.general.corner_deadzone;

    struct Candidate {
        Edge edge;
        double dist;
    };
    std::vector<Candidate> candidates;

    if (config_.left.enabled && nx <= config_.left.zone_width && ny >= c && ny <= (1.0 - c)) {
        candidates.push_back({Edge::Left, nx});
    }
    if (config_.right.enabled && nx >= (1.0 - config_.right.zone_width) && ny >= c && ny <= (1.0 - c)) {
        candidates.push_back({Edge::Right, 1.0 - nx});
    }
    if (config_.top.enabled && ny <= config_.top.zone_width && nx >= c && nx <= (1.0 - c)) {
        candidates.push_back({Edge::Top, ny});
    }
    if (config_.bottom.enabled && ny >= (1.0 - config_.bottom.zone_width) && nx >= c && nx <= (1.0 - c)) {
        candidates.push_back({Edge::Bottom, 1.0 - ny});
    }

    if (candidates.empty()) return Edge::None;
    const auto best = std::min_element(candidates.begin(), candidates.end(),
                                       [](const Candidate& a, const Candidate& b) {
                                           return a.dist < b.dist;
                                       });
    return best->edge;
}

bool GestureEngine::within_edge_corridor(Edge edge, double nx, double ny) const {
    const double width = config_.edge(edge).zone_width;
    // Allow slight natural finger wobble while sliding along the edge, but cancel deliberate diagonal sweeps inward.
    const double corridor = std::min(0.45, width * 1.85 + 0.04);
    switch (edge) {
        case Edge::Left:   return nx <= corridor;
        case Edge::Right:  return nx >= (1.0 - corridor);
        case Edge::Top:    return ny <= corridor;
        case Edge::Bottom: return ny >= (1.0 - corridor);
        case Edge::None:   return false;
    }
    return false;
}

int GestureEngine::count_active_fingers() const {
    if (saw_mt_protocol_) {
        int count = 0;
        for (const auto& s : slots_) {
            if (s.active()) ++count;
        }
        return count;
    }
    return st_touch_active_ ? 1 : 0;
}

const GestureEngine::Slot* GestureEngine::first_active_slot() const {
    for (const auto& s : slots_) {
        if (s.active()) return &s;
    }
    return nullptr;
}

std::vector<GestureEvent> GestureEngine::process_event(const input_event& ev) {
    std::vector<GestureEvent> out;

    switch (ev.type) {
        case EV_ABS: {
            switch (ev.code) {
                case ABS_MT_SLOT:
                    saw_mt_protocol_ = true;
                    if (ev.value >= 0 && static_cast<size_t>(ev.value) < kMaxSlots) {
                        current_slot_ = static_cast<size_t>(ev.value);
                    }
                    break;
                case ABS_MT_TRACKING_ID:
                    saw_mt_protocol_ = true;
                    slots_[current_slot_].tracking_id = ev.value;
                    if (ev.value < 0) {
                        slots_[current_slot_].has_x = false;
                        slots_[current_slot_].has_y = false;
                    }
                    break;
                case ABS_MT_POSITION_X:
                    saw_mt_protocol_ = true;
                    slots_[current_slot_].raw_x = ev.value;
                    slots_[current_slot_].has_x = true;
                    break;
                case ABS_MT_POSITION_Y:
                    saw_mt_protocol_ = true;
                    slots_[current_slot_].raw_y = ev.value;
                    slots_[current_slot_].has_y = true;
                    break;
                case ABS_X:
                    st_raw_x_ = ev.value;
                    break;
                case ABS_Y:
                    st_raw_y_ = ev.value;
                    break;
                default:
                    break;
            }
            break;
        }

        case EV_KEY: {
            switch (ev.code) {
                case BTN_TOUCH:
                    st_touch_active_ = (ev.value != 0);
                    break;
                case BTN_LEFT:
                case BTN_RIGHT:
                case BTN_MIDDLE:
                    button_pressed_ = (ev.value != 0);
                    break;
                default:
                    break;
            }
            break;
        }

        case EV_SYN: {
            if (ev.code == SYN_REPORT) {
                handle_frame(event_time_ms(ev), out);
            }
            break;
        }

        default:
            break;
    }

    return out;
}

void GestureEngine::emit_step(Edge edge, bool positive_semantic, double nx, double ny,
                              int64_t timestamp_ms, std::vector<GestureEvent>& out) {
    const EdgeConfig& ec = config_.edge(edge);
    const bool effective_increase = ec.invert ? !positive_semantic : positive_semantic;

    const std::string& action = effective_increase ? ec.action_increase : ec.action_decrease;
    if (action.empty() || action == "none") return;

    GestureDirection dir = GestureDirection::None;
    if (is_vertical_edge(edge)) {
        dir = positive_semantic ? GestureDirection::Up : GestureDirection::Down;
    } else {
        dir = positive_semantic ? GestureDirection::Right : GestureDirection::Left;
    }

    out.push_back(GestureEvent{
        edge,
        dir,
        action,
        nx,
        ny,
        1,
        timestamp_ms,
    });
}

void GestureEngine::handle_frame(int64_t timestamp_ms, std::vector<GestureEvent>& out) {
    const int active_fingers = count_active_fingers();

    double nx = snapshot_.x;
    double ny = snapshot_.y;
    bool have_coords = false;

    if (active_fingers > 0) {
        if (saw_mt_protocol_) {
            if (const Slot* s = first_active_slot()) {
                if (s->has_x && s->has_y) {
                    nx = normalize_x(s->raw_x);
                    ny = normalize_y(s->raw_y);
                    have_coords = true;
                }
            }
        } else {
            nx = normalize_x(st_raw_x_);
            ny = normalize_y(st_raw_y_);
            have_coords = true;
        }
    }

    // If gestures are globally disabled or paused, still keep TouchSnapshot updated for live GUI visualizer.
    if (!config_.general.enabled || config_.general.paused) {
        state_ = GestureState::Idle;
        active_edge_ = Edge::None;
        prev_active_fingers_ = active_fingers;
        snapshot_ = {nx, ny, active_fingers, button_pressed_, classify_edge(nx, ny), state_, timestamp_ms};
        return;
    }

    // All fingers lifted: evaluate optional edge tap if we were Armed, then return cleanly to Idle.
    if (active_fingers == 0) {
        if (state_ == GestureState::Armed && active_edge_ != Edge::None) {
            const EdgeConfig& ec = config_.edge(active_edge_);
            const int64_t duration = timestamp_ms - start_time_ms_;
            if (!ec.action_tap.empty() && ec.action_tap != "none" &&
                duration >= config_.general.min_gesture_duration_ms &&
                duration <= config_.general.tap_max_duration_ms &&
                max_travel_ < ec.activation_threshold * 0.75) {
                out.push_back(GestureEvent{
                    active_edge_,
                    GestureDirection::Tap,
                    ec.action_tap,
                    filtered_x_,
                    filtered_y_,
                    1,
                    timestamp_ms,
                });
            }
        }

        state_ = GestureState::Idle;
        active_edge_ = Edge::None;
        prev_active_fingers_ = 0;
        max_travel_ = 0.0;
        last_step_sign_ = 0;
        snapshot_ = {nx, ny, 0, button_pressed_, Edge::None, state_, timestamp_ms};
        return;
    }

    // Cancel immediately on clickpad press or multi-finger touch (preserving Hyprland 2/3/4-finger gestures).
    if ((config_.general.cancel_on_click && button_pressed_) ||
        (config_.general.cancel_on_multitouch && active_fingers > 1)) {
        state_ = GestureState::Cancelled;
        active_edge_ = Edge::None;
        prev_active_fingers_ = active_fingers;
        snapshot_ = {nx, ny, active_fingers, button_pressed_, Edge::None, state_, timestamp_ms};
        return;
    }

    if (!have_coords) {
        prev_active_fingers_ = active_fingers;
        snapshot_ = {nx, ny, active_fingers, button_pressed_, active_edge_, state_, timestamp_ms};
        return;
    }

    // Fresh 0 -> 1 finger touchdown: only arm if finger lands directly inside an enabled edge zone.
    if (state_ == GestureState::Idle) {
        if (prev_active_fingers_ == 0) {
            const Edge e = classify_edge(nx, ny);
            if (e != Edge::None) {
                state_ = GestureState::Armed;
                active_edge_ = e;
                start_x_ = nx;
                start_y_ = ny;
                filtered_x_ = nx;
                filtered_y_ = ny;
                prev_raw_x_ = nx;
                prev_raw_y_ = ny;
                anchor_axis_ = is_vertical_edge(e) ? ny : nx;
                max_travel_ = 0.0;
                last_step_sign_ = 0;
                start_time_ms_ = timestamp_ms;
            } else {
                // Touch started in normal center touchpad area -> remain Cancelled until lift so sliding
                // into the edge during ordinary cursor movement never hijacks volume/brightness.
                state_ = GestureState::Cancelled;
                active_edge_ = Edge::None;
            }
        }
        prev_active_fingers_ = active_fingers;
        snapshot_ = {nx, ny, active_fingers, button_pressed_, active_edge_, state_, timestamp_ms};
        return;
    }

    if (state_ == GestureState::Cancelled) {
        prev_active_fingers_ = active_fingers;
        snapshot_ = {nx, ny, active_fingers, button_pressed_, Edge::None, state_, timestamp_ms};
        return;
    }

    // Sudden large coordinate jump -> likely palm contact or sensor glitch -> cancel safely.
    const double raw_jump = std::hypot(nx - prev_raw_x_, ny - prev_raw_y_);
    prev_raw_x_ = nx;
    prev_raw_y_ = ny;
    if (raw_jump > config_.general.palm_reject_edge_jump) {
        state_ = GestureState::Cancelled;
        active_edge_ = Edge::None;
        prev_active_fingers_ = active_fingers;
        snapshot_ = {nx, ny, active_fingers, button_pressed_, Edge::None, state_, timestamp_ms};
        return;
    }

    // Apply exponential moving average (EMA) smoothing.
    const double alpha = config_.general.smoothing_alpha;
    filtered_x_ = alpha * nx + (1.0 - alpha) * filtered_x_;
    filtered_y_ = alpha * ny + (1.0 - alpha) * filtered_y_;

    const double total_dx = filtered_x_ - start_x_;
    const double total_dy = filtered_y_ - start_y_;
    max_travel_ = std::max(max_travel_, std::hypot(total_dx, total_dy));

    const EdgeConfig& ec = config_.edge(active_edge_);
    const bool vertical = is_vertical_edge(active_edge_);
    const double primary_total = vertical ? -total_dy : total_dx;   // Up (-Y) and Right (+X) are positive semantic
    const double perp_total = vertical ? std::abs(total_dx) : std::abs(total_dy);

    if (state_ == GestureState::Armed) {
        // Finger moved laterally out of edge corridor before activating -> treat as normal cursor move.
        if (!within_edge_corridor(active_edge_, filtered_x_, filtered_y_)) {
            state_ = GestureState::Cancelled;
            active_edge_ = Edge::None;
            prev_active_fingers_ = active_fingers;
            snapshot_ = {filtered_x_, filtered_y_, active_fingers, button_pressed_, Edge::None, state_, timestamp_ms};
            return;
        }

        const int64_t duration = timestamp_ms - start_time_ms_;
        if (std::abs(primary_total) >= ec.activation_threshold &&
            duration >= config_.general.min_gesture_duration_ms) {
            // Require motion to be clearly aligned with the edge axis, not diagonal.
            if (std::abs(primary_total) >= perp_total * 1.2) {
                state_ = GestureState::Active;
                const bool positive = primary_total > 0.0;
                const std::string& candidate_action =
                    (ec.invert ? !positive : positive) ? ec.action_increase : ec.action_decrease;

                if (is_discrete_action(candidate_action)) {
                    if (timestamp_ms - last_discrete_ms_ >= config_.media.cooldown_ms) {
                        emit_step(active_edge_, positive, filtered_x_, filtered_y_, timestamp_ms, out);
                        last_discrete_ms_ = timestamp_ms;
                    }
                    anchor_axis_ = vertical ? filtered_y_ : filtered_x_;
                } else {
                    emit_step(active_edge_, positive, filtered_x_, filtered_y_, timestamp_ms, out);
                    anchor_axis_ = vertical ? filtered_y_ : filtered_x_;
                    last_step_sign_ = positive ? 1 : -1;
                }
            } else {
                state_ = GestureState::Cancelled;
                active_edge_ = Edge::None;
            }
        }
    } else if (state_ == GestureState::Active) {
        const double current_axis = vertical ? filtered_y_ : filtered_x_;
        const double delta = vertical ? (anchor_axis_ - current_axis) : (current_axis - anchor_axis_);

        const bool positive = delta > 0.0;
        const std::string& candidate_action =
            (ec.invert ? !positive : positive) ? ec.action_increase : ec.action_decrease;

        if (is_discrete_action(candidate_action)) {
            if (std::abs(delta) >= ec.step_distance &&
                (timestamp_ms - last_discrete_ms_ >= config_.media.cooldown_ms)) {
                emit_step(active_edge_, positive, filtered_x_, filtered_y_, timestamp_ms, out);
                last_discrete_ms_ = timestamp_ms;
                anchor_axis_ = current_axis;
                last_step_sign_ = positive ? 1 : -1;
            }
        } else {
            // Continuous gestures (volume / brightness / scroll):
            // Require a small reversal hysteresis (1.35x step_distance) when flipping direction so
            // natural finger settle never flickers +/-1 tick.
            int emitted = 0;
            constexpr int kMaxStepsPerFrame = 4;
            while (emitted < kMaxStepsPerFrame) {
                const double d = vertical ? (anchor_axis_ - current_axis) : (current_axis - anchor_axis_);
                const int sign = d >= 0.0 ? 1 : -1;
                const double required =
                    (last_step_sign_ != 0 && sign != last_step_sign_) ? (ec.step_distance * 1.35) : ec.step_distance;
                if (std::abs(d) < required) break;

                const bool pos = d > 0.0;
                emit_step(active_edge_, pos, filtered_x_, filtered_y_, timestamp_ms, out);
                if (vertical) {
                    anchor_axis_ += pos ? -ec.step_distance : ec.step_distance;
                } else {
                    anchor_axis_ += pos ? ec.step_distance : -ec.step_distance;
                }
                last_step_sign_ = sign;
                ++emitted;
            }
        }
    }

    prev_active_fingers_ = active_fingers;
    snapshot_ = {filtered_x_, filtered_y_, active_fingers, button_pressed_, active_edge_, state_, timestamp_ms};
}

}  // namespace asg
