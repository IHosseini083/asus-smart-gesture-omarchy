#pragma once

#include "actions/audio_controller.h"
#include "actions/brightness_controller.h"
#include "actions/hyprland_controller.h"
#include "actions/media_controller.h"
#include "core/config.h"
#include "core/gesture_engine.h"
#include "osd/osd_backend.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace asg {

struct ActionResult {
    bool executed = false;
    bool dry_run = false;
    std::string resolved_action;
    std::string summary;
    std::optional<int> value_percent;
};

class ActionDispatcher {
public:
    ActionDispatcher(Config config,
                     std::unique_ptr<IAudioController> audio,
                     std::unique_ptr<IBrightnessController> brightness,
                     std::unique_ptr<IMediaController> media,
                     std::unique_ptr<IHyprlandController> hyprland,
                     std::unique_ptr<IOsdBackend> osd);

    static ActionDispatcher create_default(const Config& config);

    void update_config(const Config& config);
    ActionResult dispatch(const GestureEvent& gesture);

    static std::vector<std::string> builtin_action_names();

private:
    std::string resolve_action_with_app_rules(const GestureEvent& gesture);
    static std::string volume_icon_for(int percent, bool muted);

    Config config_;
    std::unique_ptr<IAudioController> audio_;
    std::unique_ptr<IBrightnessController> brightness_;
    std::unique_ptr<IMediaController> media_;
    std::unique_ptr<IHyprlandController> hyprland_;
    std::unique_ptr<IOsdBackend> osd_;
};

}  // namespace asg
