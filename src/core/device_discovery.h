#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace asg {

struct AxisRange {
    int32_t min = 0;
    int32_t max = 0;
    int32_t resolution = 0;  // units/mm when reported by kernel

    int32_t span() const { return max - min; }
    bool valid() const { return max > min; }
};

struct TouchpadInfo {
    std::string device_path;    // e.g. /dev/input/event5
    std::string sysfs_path;     // e.g. /sys/class/input/event5
    std::string name;           // e.g. ASCE1203:00 04F3:330C Touchpad
    std::string phys;           // e.g. i2c-ASCE1203:00
    uint16_t vendor_id = 0;
    uint16_t product_id = 0;
    uint16_t bus_type = 0;

    bool is_udev_touchpad = false;
    bool readable = false;
    std::string access_error;

    bool is_clickpad = false;
    bool has_multitouch = false;
    bool has_pressure = false;
    bool has_touch_major = false;
    int max_slots = 1;

    AxisRange x_axis;
    AxisRange y_axis;
    double width_mm = 0.0;
    double height_mm = 0.0;
    int priority_score = 0;
};

struct BacklightInfo {
    std::string name;         // e.g. intel_backlight
    std::string sysfs_path;   // e.g. /sys/class/backlight/intel_backlight
    int64_t current = 0;
    int64_t max = 0;

    int percent() const;
};

struct SystemCheck {
    std::string name;
    bool ok = false;
    bool advisory = false;
    std::string detail;
    std::string remediation;
};

struct SystemDiagnostics {
    std::string os_name;
    std::string kernel_version;
    std::string hardware_vendor;
    std::string hardware_model;
    bool wayland_session = false;
    bool hyprland_detected = false;
    bool omarchy_detected = false;
    bool user_in_input_group = false;
    std::vector<TouchpadInfo> touchpads;
    std::vector<BacklightInfo> backlights;
    std::vector<SystemCheck> checks;
};

std::vector<TouchpadInfo> discover_touchpads();
std::optional<TouchpadInfo> select_touchpad(const std::vector<TouchpadInfo>& devices,
                                            const std::string& preference);
std::vector<BacklightInfo> discover_backlights();
SystemDiagnostics run_system_diagnostics(const std::string& device_preference = "auto");

bool command_exists_in_path(const std::string& cmd);

}  // namespace asg
