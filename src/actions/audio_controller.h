#pragma once

#include "core/config.h"

#include <optional>
#include <string>

namespace asg {

struct AudioState {
    int volume_percent = 0;
    bool muted = false;
};

class IAudioController {
public:
    virtual ~IAudioController() = default;
    virtual std::optional<AudioState> read_state() = 0;
    virtual std::optional<AudioState> adjust_volume(int delta_percent, int max_percent) = 0;
    virtual std::optional<AudioState> toggle_mute() = 0;
};

class WirePlumberAudioController : public IAudioController {
public:
    explicit WirePlumberAudioController(std::string backend = "auto");

    std::optional<AudioState> read_state() override;
    std::optional<AudioState> adjust_volume(int delta_percent, int max_percent) override;
    std::optional<AudioState> toggle_mute() override;

private:
    std::string backend_;
};

}  // namespace asg
