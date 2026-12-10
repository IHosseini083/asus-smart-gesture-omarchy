#pragma once

#include "core/config.h"
#include "core/device_discovery.h"

#include <optional>
#include <string>

namespace asg {

struct BrightnessState {
    std::string device_name;
    int percent = 0;
};

class IBrightnessController {
public:
    virtual ~IBrightnessController() = default;
    virtual std::optional<BrightnessState> read_state(const std::string& preferred_device) = 0;
    virtual std::optional<BrightnessState> adjust_brightness(int delta_percent,
                                                             const BrightnessConfig& cfg) = 0;
};

class LinuxBrightnessController : public IBrightnessController {
public:
    std::optional<BrightnessState> read_state(const std::string& preferred_device) override;
    std::optional<BrightnessState> adjust_brightness(int delta_percent,
                                                     const BrightnessConfig& cfg) override;

private:
    bool set_via_logind(const std::string& device_name, uint32_t raw_value);
    bool set_via_brightnessctl(const std::string& device_name, int target_percent);
    void adjust_external_ddc_async(int delta_percent);
};

}  // namespace asg
