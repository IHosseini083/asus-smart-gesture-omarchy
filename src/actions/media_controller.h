#pragma once

#include <optional>
#include <string>

namespace asg {

struct MediaFeedback {
    std::string player_name;
    std::string status;   // Playing | Paused | Stopped
    std::string title;
    std::string artist;
};

class IMediaController {
public:
    virtual ~IMediaController() = default;
    virtual std::optional<MediaFeedback> next(const std::string& preferred_player) = 0;
    virtual std::optional<MediaFeedback> previous(const std::string& preferred_player) = 0;
    virtual std::optional<MediaFeedback> play_pause(const std::string& preferred_player) = 0;
};

class MprisMediaController : public IMediaController {
public:
    std::optional<MediaFeedback> next(const std::string& preferred_player) override;
    std::optional<MediaFeedback> previous(const std::string& preferred_player) override;
    std::optional<MediaFeedback> play_pause(const std::string& preferred_player) override;

private:
    std::optional<std::string> select_player_service(const std::string& preferred_player);
    std::optional<MediaFeedback> invoke_player_method(const std::string& method,
                                                      const std::string& preferred_player);
    MediaFeedback read_metadata(const std::string& service);
};

}  // namespace asg
