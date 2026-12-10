#pragma once

#include "core/config.h"

#include <optional>
#include <string>

namespace asg {

struct OsdEvent {
    std::string icon;              // volume-high | volume-medium | volume-low | volume-muted | brightness | media-next | media-previous | media-play | media-pause | touchpad
    std::string message;           // Optional text message
    std::optional<int> progress;   // Optional 0..100 progress bar value
    int duration_ms = 1200;
};

class IOsdBackend {
public:
    virtual ~IOsdBackend() = default;
    virtual void show(const OsdEvent& event, const OsdConfig& cfg) = 0;
};

class CompositeOsdBackend : public IOsdBackend {
public:
    void show(const OsdEvent& event, const OsdConfig& cfg) override;
};

}  // namespace asg
