#include "core/gesture_engine.h"
#include "test_util.h"

#include <linux/input-event-codes.h>

#include <iostream>
#include <vector>

using namespace asg;

namespace {

input_event make_ev(uint16_t type, uint16_t code, int32_t value, int64_t time_ms) {
    input_event ev{};
    ev.input_event_sec = time_ms / 1000;
    ev.input_event_usec = (time_ms % 1000) * 1000;
    ev.type = type;
    ev.code = code;
    ev.value = value;
    return ev;
}

std::vector<GestureEvent> send_mt_frame(GestureEngine& engine, int slot, int tracking_id,
                                        int32_t x, int32_t y, int64_t time_ms) {
    engine.process_event(make_ev(EV_ABS, ABS_MT_SLOT, slot, time_ms));
    if (tracking_id >= 0) {
        engine.process_event(make_ev(EV_ABS, ABS_MT_TRACKING_ID, tracking_id, time_ms));
        engine.process_event(make_ev(EV_ABS, ABS_MT_POSITION_X, x, time_ms));
        engine.process_event(make_ev(EV_ABS, ABS_MT_POSITION_Y, y, time_ms));
    } else {
        engine.process_event(make_ev(EV_ABS, ABS_MT_TRACKING_ID, -1, time_ms));
    }
    return engine.process_event(make_ev(EV_SYN, SYN_REPORT, 0, time_ms));
}

void test_left_edge_volume_up_and_down() {
    Config cfg = Config::defaults();
    cfg.general.smoothing_alpha = 1.0;  // deterministic coordinates for unit verification
    GestureEngine engine(cfg, {0, 1000, 10}, {0, 1000, 10});

    // Touch down at left edge (x=3%, y=70%)
    auto evs = send_mt_frame(engine, 0, 1, 30, 700, 100);
    ASG_CHECK(evs.empty());
    ASG_CHECK(engine.state() == GestureState::Armed);
    ASG_CHECK(engine.active_edge() == Edge::Left);

    // Slide up (decreasing Y) past activation_threshold (0.04) and multiple steps
    int up_count = 0;
    for (int i = 1; i <= 10; ++i) {
        evs = send_mt_frame(engine, 0, 1, 30, 700 - i * 25, 100 + i * 20);
        for (const auto& g : evs) {
            ASG_CHECK(g.edge == Edge::Left);
            ASG_CHECK(g.direction == GestureDirection::Up);
            ASG_CHECK(g.action == "volume_up");
            ++up_count;
        }
    }
    ASG_CHECK(engine.state() == GestureState::Active);
    ASG_CHECK(up_count >= 4);

    // Reverse direction smoothly without lifting finger -> slide down
    int down_count = 0;
    for (int i = 1; i <= 8; ++i) {
        evs = send_mt_frame(engine, 0, 1, 30, 450 + i * 25, 400 + i * 20);
        for (const auto& g : evs) {
            ASG_CHECK(g.edge == Edge::Left);
            ASG_CHECK(g.direction == GestureDirection::Down);
            ASG_CHECK(g.action == "volume_down");
            ++down_count;
        }
    }
    ASG_CHECK(down_count >= 3);

    // Lift finger -> Idle
    evs = send_mt_frame(engine, 0, -1, 0, 0, 700);
    ASG_CHECK(evs.empty());
    ASG_CHECK(engine.state() == GestureState::Idle);
}

void test_right_edge_brightness_and_inversion() {
    Config cfg = Config::defaults();
    cfg.general.smoothing_alpha = 1.0;
    cfg.right.invert = true;
    GestureEngine engine(cfg, {0, 1000, 10}, {0, 1000, 10});

    // Touch down on right edge (x=96%, y=60%)
    auto evs = send_mt_frame(engine, 0, 2, 960, 600, 1000);
    ASG_CHECK(evs.empty());
    ASG_CHECK(engine.active_edge() == Edge::Right);

    // Slide up -> with invert=true should emit brightness_down
    int triggers = 0;
    for (int i = 1; i <= 6; ++i) {
        evs = send_mt_frame(engine, 0, 2, 960, 600 - i * 30, 1000 + i * 20);
        for (const auto& g : evs) {
            ASG_CHECK(g.edge == Edge::Right);
            ASG_CHECK(g.action == "brightness_down");
            ++triggers;
        }
    }
    ASG_CHECK(triggers >= 2);
}

void test_top_edge_media_swipe_and_tap() {
    Config cfg = Config::defaults();
    cfg.general.smoothing_alpha = 1.0;
    GestureEngine engine(cfg, {0, 1000, 10}, {0, 1000, 10});

    // Swipe right along top edge (y=4%, x=30% -> 60%)
    send_mt_frame(engine, 0, 10, 300, 40, 1000);
    int next_count = 0;
    for (int i = 1; i <= 10; ++i) {
        auto evs = send_mt_frame(engine, 0, 10, 300 + i * 25, 40, 1000 + i * 20);
        for (const auto& g : evs) {
            ASG_CHECK(g.edge == Edge::Top);
            ASG_CHECK(g.direction == GestureDirection::Right);
            ASG_CHECK(g.action == "media_next");
            ++next_count;
        }
    }
    // Cooldown prevents rapid double-skip during a single swipe
    ASG_CHECK(next_count == 1);
    send_mt_frame(engine, 0, -1, 0, 0, 1300);

    // Short tap on top edge -> media_play_pause
    send_mt_frame(engine, 0, 11, 500, 40, 2000);
    auto tap_evs = send_mt_frame(engine, 0, -1, 0, 0, 2090);
    ASG_CHECK(tap_evs.size() == 1);
    ASG_CHECK(tap_evs[0].edge == Edge::Top);
    ASG_CHECK(tap_evs[0].direction == GestureDirection::Tap);
    ASG_CHECK(tap_evs[0].action == "media_play_pause");
}

void test_center_touch_sliding_into_edge_is_ignored() {
    Config cfg = Config::defaults();
    cfg.general.smoothing_alpha = 1.0;
    GestureEngine engine(cfg, {0, 1000, 10}, {0, 1000, 10});

    // Touch down in center (x=50%, y=50%)
    send_mt_frame(engine, 0, 20, 500, 500, 100);
    ASG_CHECK(engine.state() == GestureState::Cancelled);

    // Drag into left edge and slide up -> must NOT trigger any edge gesture
    for (int i = 1; i <= 10; ++i) {
        auto evs = send_mt_frame(engine, 0, 20, 30, 500 - i * 30, 100 + i * 20);
        ASG_CHECK(evs.empty());
    }
    send_mt_frame(engine, 0, -1, 0, 0, 400);
    ASG_CHECK(engine.state() == GestureState::Idle);
}

void test_multitouch_and_click_cancel_edge_gesture() {
    Config cfg = Config::defaults();
    cfg.general.smoothing_alpha = 1.0;
    GestureEngine engine(cfg, {0, 1000, 10}, {0, 1000, 10});

    // Start single finger on left edge
    send_mt_frame(engine, 0, 30, 30, 500, 100);
    ASG_CHECK(engine.state() == GestureState::Armed);

    // Add second finger in slot 1 -> must immediately cancel
    auto evs = send_mt_frame(engine, 1, 31, 400, 500, 130);
    ASG_CHECK(evs.empty());
    ASG_CHECK(engine.state() == GestureState::Cancelled);

    // Moving finger 0 while cancelled produces nothing
    evs = send_mt_frame(engine, 0, 30, 30, 200, 180);
    ASG_CHECK(evs.empty());

    // Lift both fingers
    send_mt_frame(engine, 0, -1, 0, 0, 220);
    send_mt_frame(engine, 1, -1, 0, 0, 230);
    ASG_CHECK(engine.state() == GestureState::Idle);

    // Clickpad press during left-edge touch -> immediately cancels
    send_mt_frame(engine, 0, 32, 30, 500, 300);
    ASG_CHECK(engine.state() == GestureState::Armed);
    engine.process_event(make_ev(EV_KEY, BTN_LEFT, 1, 320));
    evs = send_mt_frame(engine, 0, 32, 30, 400, 340);
    ASG_CHECK(evs.empty());
    ASG_CHECK(engine.state() == GestureState::Cancelled);
}

void test_corner_deadzone_prevents_overlap() {
    Config cfg = Config::defaults();
    cfg.general.smoothing_alpha = 1.0;
    cfg.general.corner_deadzone = 0.10;
    GestureEngine engine(cfg, {0, 1000, 10}, {0, 1000, 10});

    // Top-left corner (x=3%, y=3%) is inside corner deadzone -> must not arm
    send_mt_frame(engine, 0, 40, 30, 30, 100);
    ASG_CHECK(engine.state() == GestureState::Cancelled);
    ASG_CHECK(engine.active_edge() == Edge::None);
}

void test_single_touch_fallback() {
    Config cfg = Config::defaults();
    cfg.general.smoothing_alpha = 1.0;
    GestureEngine engine(cfg, {0, 1000, 10}, {0, 1000, 10});

    // Device sending only BTN_TOUCH + ABS_X + ABS_Y (no MT slots)
    engine.process_event(make_ev(EV_KEY, BTN_TOUCH, 1, 100));
    engine.process_event(make_ev(EV_ABS, ABS_X, 30, 100));
    engine.process_event(make_ev(EV_ABS, ABS_Y, 700, 100));
    engine.process_event(make_ev(EV_SYN, SYN_REPORT, 0, 100));
    ASG_CHECK(engine.state() == GestureState::Armed);

    int steps = 0;
    for (int i = 1; i <= 6; ++i) {
        const int64_t t = 100 + i * 25;
        engine.process_event(make_ev(EV_ABS, ABS_X, 30, t));
        engine.process_event(make_ev(EV_ABS, ABS_Y, 700 - i * 35, t));
        auto evs = engine.process_event(make_ev(EV_SYN, SYN_REPORT, 0, t));
        steps += static_cast<int>(evs.size());
    }
    ASG_CHECK(steps >= 3);
}

}  // namespace

int main() {
    test_left_edge_volume_up_and_down();
    test_right_edge_brightness_and_inversion();
    test_top_edge_media_swipe_and_tap();
    test_center_touch_sliding_into_edge_is_ignored();
    test_multitouch_and_click_cancel_edge_gesture();
    test_corner_deadzone_prevents_overlap();
    test_single_touch_fallback();
    std::cout << "All gesture_engine tests passed.\n";
    return 0;
}
