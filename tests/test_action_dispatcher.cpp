#include "actions/action_dispatcher.h"
#include "test_util.h"

#include <algorithm>
#include <iostream>
#include <vector>

using namespace asg;

namespace {

class FakeAudio : public IAudioController {
public:
    AudioState state{50, false};
    std::optional<AudioState> read_state() override { return state; }
    std::optional<AudioState> adjust_volume(int delta, int max_percent) override {
        state.volume_percent = std::clamp(state.volume_percent + delta, 0, max_percent);
        if (delta > 0) state.muted = false;
        return state;
    }
    std::optional<AudioState> toggle_mute() override {
        state.muted = !state.muted;
        return state;
    }
};

class FakeBrightness : public IBrightnessController {
public:
    BrightnessState state{"intel_backlight", 40};
    std::optional<BrightnessState> read_state(const std::string&) override { return state; }
    std::optional<BrightnessState> adjust_brightness(int delta, const BrightnessConfig& cfg) override {
        state.percent = std::clamp(state.percent + delta, cfg.min_percent, 100);
        return state;
    }
};

class FakeMedia : public IMediaController {
public:
    std::string last_call;
    std::optional<MediaFeedback> next(const std::string&) override {
        last_call = "Next";
        return MediaFeedback{"Spotify", "Playing", "Track 2", "Artist"};
    }
    std::optional<MediaFeedback> previous(const std::string&) override {
        last_call = "Previous";
        return MediaFeedback{"Spotify", "Playing", "Track 1", "Artist"};
    }
    std::optional<MediaFeedback> play_pause(const std::string&) override {
        last_call = "PlayPause";
        return MediaFeedback{"Spotify", "Paused", "Track 1", "Artist"};
    }
};

class FakeHyprland : public IHyprlandController {
public:
    std::string win_class;
    std::string last_dispatcher;
    std::string last_args;
    bool is_available() const override { return true; }
    bool dispatch(const std::string& d, const std::string& a) override {
        last_dispatcher = d;
        last_args = a;
        return true;
    }
    std::optional<std::string> active_window_class() override { return win_class; }
    int window_rounding() override { return 8; }
};

class FakeOsd : public IOsdBackend {
public:
    std::vector<OsdEvent> events;
    void show(const OsdEvent& event, const OsdConfig&) override { events.push_back(event); }
};

void test_volume_brightness_media_and_osd() {
    Config cfg = Config::defaults();
    cfg.volume.step_percent = 5;
    cfg.brightness.step_percent = 10;

    auto audio = std::make_unique<FakeAudio>();
    auto bright = std::make_unique<FakeBrightness>();
    auto media = std::make_unique<FakeMedia>();
    auto hypr = std::make_unique<FakeHyprland>();
    auto osd = std::make_unique<FakeOsd>();

    auto* media_ptr = media.get();
    auto* hypr_ptr = hypr.get();
    auto* osd_ptr = osd.get();

    ActionDispatcher dispatcher(cfg, std::move(audio), std::move(bright), std::move(media),
                                std::move(hypr), std::move(osd));

    // Volume up
    auto r1 = dispatcher.dispatch({Edge::Left, GestureDirection::Up, "volume_up", 0.03, 0.5, 1, 100});
    ASG_CHECK(r1.executed);
    ASG_CHECK(r1.value_percent == 55);
    ASG_CHECK(osd_ptr->events.size() == 1);
    ASG_CHECK(osd_ptr->events.back().icon == "volume-medium");
    ASG_CHECK(osd_ptr->events.back().progress == 55);

    // Brightness down
    auto r2 = dispatcher.dispatch({Edge::Right, GestureDirection::Down, "brightness_down", 0.96, 0.5, 1, 200});
    ASG_CHECK(r2.executed);
    ASG_CHECK(r2.value_percent == 30);
    ASG_CHECK(osd_ptr->events.back().icon == "brightness");
    ASG_CHECK(osd_ptr->events.back().progress == 30);

    // Media next
    auto r3 = dispatcher.dispatch({Edge::Top, GestureDirection::Right, "media_next", 0.5, 0.04, 1, 300});
    ASG_CHECK(r3.executed);
    ASG_CHECK(media_ptr->last_call == "Next");
    ASG_CHECK(osd_ptr->events.back().icon == "media-next");
    ASG_CHECK(osd_ptr->events.back().message == "Artist — Track 2");

    // Hyprland workspace next
    auto r4 = dispatcher.dispatch({Edge::Bottom, GestureDirection::Right, "workspace_next", 0.5, 0.96, 1, 400});
    ASG_CHECK(r4.executed);
    ASG_CHECK(hypr_ptr->last_dispatcher == "workspace");
    ASG_CHECK(hypr_ptr->last_args == "r+1");

    // App-specific override
    cfg.app_rules.push_back({"firefox", Edge::Top, "workspace_next", "workspace_prev", "none"});
    dispatcher.update_config(cfg);
    hypr_ptr->win_class = "firefox";
    auto r5 = dispatcher.dispatch({Edge::Top, GestureDirection::Left, "media_previous", 0.5, 0.04, 1, 500});
    ASG_CHECK(r5.executed);
    ASG_CHECK(r5.resolved_action == "workspace_prev");
    ASG_CHECK(hypr_ptr->last_args == "r-1");

    // Dry-run mode suppresses real execution
    cfg.general.dry_run = true;
    dispatcher.update_config(cfg);
    const size_t osd_before = osd_ptr->events.size();
    auto r6 = dispatcher.dispatch({Edge::Left, GestureDirection::Up, "volume_up", 0.03, 0.5, 1, 600});
    ASG_CHECK(r6.executed);
    ASG_CHECK(r6.dry_run);
    ASG_CHECK(osd_ptr->events.size() == osd_before);
}

}  // namespace

int main() {
    test_volume_brightness_media_and_osd();
    std::cout << "All action_dispatcher tests passed.\n";
    return 0;
}
