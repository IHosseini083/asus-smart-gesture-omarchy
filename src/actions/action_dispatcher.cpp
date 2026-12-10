#include "actions/action_dispatcher.h"

#include "core/logger.h"

#include <QProcess>

#include <algorithm>
#include <sstream>

namespace asg {

namespace {

std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

}  // namespace

ActionDispatcher::ActionDispatcher(Config config,
                                   std::unique_ptr<IAudioController> audio,
                                   std::unique_ptr<IBrightnessController> brightness,
                                   std::unique_ptr<IMediaController> media,
                                   std::unique_ptr<IHyprlandController> hyprland,
                                   std::unique_ptr<IOsdBackend> osd)
    : config_(std::move(config)),
      audio_(std::move(audio)),
      brightness_(std::move(brightness)),
      media_(std::move(media)),
      hyprland_(std::move(hyprland)),
      osd_(std::move(osd)) {}

ActionDispatcher ActionDispatcher::create_default(const Config& config) {
    return ActionDispatcher(
        config,
        std::make_unique<WirePlumberAudioController>(config.volume.backend),
        std::make_unique<LinuxBrightnessController>(),
        std::make_unique<MprisMediaController>(),
        std::make_unique<HyprlandController>(),
        std::make_unique<CompositeOsdBackend>());
}

void ActionDispatcher::update_config(const Config& config) {
    config_ = config;
}

std::vector<std::string> ActionDispatcher::builtin_action_names() {
    return {
        "none",
        "volume_up",
        "volume_down",
        "volume_mute",
        "brightness_up",
        "brightness_down",
        "media_next",
        "media_previous",
        "media_play_pause",
        "workspace_next",
        "workspace_prev",
    };
}

std::string ActionDispatcher::volume_icon_for(int percent, bool muted) {
    if (muted || percent <= 0) return "volume-muted";
    if (percent <= 33) return "volume-low";
    if (percent <= 66) return "volume-medium";
    return "volume-high";
}

std::string ActionDispatcher::resolve_action_with_app_rules(const GestureEvent& gesture) {
    if (config_.app_rules.empty() || !hyprland_ || !hyprland_->is_available()) {
        return gesture.action;
    }

    const auto win_class = hyprland_->active_window_class();
    if (!win_class.has_value() || win_class->empty()) {
        return gesture.action;
    }

    const std::string lower_class = to_lower(*win_class);
    for (const auto& rule : config_.app_rules) {
        if (rule.edge != gesture.edge) continue;
        if (lower_class.find(to_lower(rule.match_class)) == std::string::npos) continue;

        if (gesture.direction == GestureDirection::Tap && !rule.action_tap.empty()) {
            return rule.action_tap;
        }
        const bool positive_semantic =
            (gesture.direction == GestureDirection::Up || gesture.direction == GestureDirection::Right);
        const bool effective_inc = config_.edge(gesture.edge).invert ? !positive_semantic : positive_semantic;
        if (effective_inc && !rule.action_increase.empty()) return rule.action_increase;
        if (!effective_inc && !rule.action_decrease.empty()) return rule.action_decrease;
    }

    return gesture.action;
}

ActionResult ActionDispatcher::dispatch(const GestureEvent& gesture) {
    ActionResult res;
    res.resolved_action = resolve_action_with_app_rules(gesture);

    if (res.resolved_action.empty() || res.resolved_action == "none") {
        return res;
    }

    if (config_.general.dry_run) {
        res.executed = true;
        res.dry_run = true;
        res.summary = "[dry-run] " + std::string(edge_name(gesture.edge)) + ":" +
                      std::string(gesture_direction_name(gesture.direction)) + " -> " +
                      res.resolved_action;
        log_info("action", res.summary);
        return res;
    }

    const std::string& act = res.resolved_action;

    if (act == "volume_up" || act == "volume_down") {
        const int delta = (act == "volume_up") ? config_.volume.step_percent : -config_.volume.step_percent;
        if (auto st = audio_->adjust_volume(delta, config_.volume.max_percent)) {
            res.executed = true;
            res.value_percent = st->volume_percent;
            res.summary = "Volume " + std::to_string(st->volume_percent) + "%";
            if (osd_) {
                osd_->show({volume_icon_for(st->volume_percent, st->muted), "", st->volume_percent,
                            config_.osd.duration_ms},
                           config_.osd);
            }
        }
        return res;
    }

    if (act == "volume_mute") {
        if (auto st = audio_->toggle_mute()) {
            res.executed = true;
            res.value_percent = st->volume_percent;
            res.summary = st->muted ? "Volume muted" : ("Volume " + std::to_string(st->volume_percent) + "%");
            if (osd_) {
                osd_->show({volume_icon_for(st->volume_percent, st->muted), "",
                            st->muted ? 0 : st->volume_percent, config_.osd.duration_ms},
                           config_.osd);
            }
        }
        return res;
    }

    if (act == "brightness_up" || act == "brightness_down") {
        const int delta =
            (act == "brightness_up") ? config_.brightness.step_percent : -config_.brightness.step_percent;
        if (auto st = brightness_->adjust_brightness(delta, config_.brightness)) {
            res.executed = true;
            res.value_percent = st->percent;
            res.summary = "Brightness " + std::to_string(st->percent) + "%";
            if (osd_) {
                osd_->show({"brightness", "", st->percent, config_.osd.duration_ms}, config_.osd);
            }
        }
        return res;
    }

    if (act == "media_next" || act == "media_previous" || act == "media_play_pause") {
        std::optional<MediaFeedback> fb;
        std::string icon = "media";
        std::string label;
        if (act == "media_next") {
            fb = media_->next(config_.media.preferred_player);
            icon = "media-next";
            label = "Next Track";
        } else if (act == "media_previous") {
            fb = media_->previous(config_.media.preferred_player);
            icon = "media-previous";
            label = "Previous Track";
        } else {
            fb = media_->play_pause(config_.media.preferred_player);
            icon = (fb && fb->status == "Paused") ? "media-pause" : "media-play";
            label = (fb && fb->status == "Paused") ? "Paused" : "Play / Pause";
        }

        if (fb.has_value()) {
            res.executed = true;
            if (!fb->title.empty()) {
                res.summary = fb->artist.empty() ? fb->title : (fb->artist + " — " + fb->title);
            } else {
                res.summary = label;
            }
            if (osd_) {
                osd_->show({icon, res.summary, std::nullopt, config_.osd.duration_ms}, config_.osd);
            }
        } else {
            res.summary = "No active MPRIS player";
            log_debug("action", res.summary);
        }
        return res;
    }

    if (act == "workspace_next" || act == "workspace_prev") {
        if (hyprland_ && hyprland_->dispatch("workspace", act == "workspace_next" ? "r+1" : "r-1")) {
            res.executed = true;
            res.summary = (act == "workspace_next") ? "Next workspace" : "Previous workspace";
        }
        return res;
    }

    if (act.rfind("hypr:", 0) == 0) {
        const std::string payload = act.substr(5);
        const auto sp = payload.find(' ');
        const std::string dispatcher = (sp == std::string::npos) ? payload : payload.substr(0, sp);
        const std::string args = (sp == std::string::npos) ? std::string{} : payload.substr(sp + 1);
        if (hyprland_ && hyprland_->dispatch(dispatcher, args)) {
            res.executed = true;
            res.summary = "Hyprland: " + payload;
        }
        return res;
    }

    if (act.rfind("shortcut:", 0) == 0) {
        const std::string shortcut = act.substr(9);
        if (hyprland_ && hyprland_->dispatch("sendshortcut", shortcut)) {
            res.executed = true;
            res.summary = "Shortcut: " + shortcut;
        }
        return res;
    }

    if (act.rfind("cmd:", 0) == 0) {
        const std::string command = act.substr(4);
        if (!command.empty() &&
            QProcess::startDetached(QStringLiteral("/bin/sh"), {QStringLiteral("-c"), QString::fromStdString(command)})) {
            res.executed = true;
            res.summary = "Command: " + command;
        }
        return res;
    }

    log_warn("action", "Unknown gesture action: " + act);
    return res;
}

}  // namespace asg
