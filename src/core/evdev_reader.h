#pragma once

#include "core/device_discovery.h"

#include <linux/input.h>

#include <functional>
#include <string>

struct libevdev;

namespace asg {

enum class ReadResult {
    Ok,
    Again,
    Synced,
    DeviceLost,
    Error,
};

// Passive, read-only libevdev wrapper. Never grabs the device (no EVIOCGRAB).
class EvdevReader {
public:
    EvdevReader() = default;
    ~EvdevReader();

    EvdevReader(const EvdevReader&) = delete;
    EvdevReader& operator=(const EvdevReader&) = delete;
    EvdevReader(EvdevReader&& other) noexcept;
    EvdevReader& operator=(EvdevReader&& other) noexcept;

    bool open(const std::string& device_path, std::string* error_out = nullptr);
    void close();

    bool is_open() const { return fd_ >= 0 && dev_ != nullptr; }
    int fd() const { return fd_; }
    const std::string& device_path() const { return path_; }
    const std::string& device_name() const { return name_; }
    const AxisRange& x_axis() const { return x_axis_; }
    const AxisRange& y_axis() const { return y_axis_; }
    bool has_multitouch() const { return has_mt_; }

    // Drain all currently queued events non-blockingly and invoke callback for each.
    ReadResult drain_events(const std::function<void(const input_event&)>& on_event,
                            const std::function<void()>& on_sync_reset = nullptr,
                            std::string* error_out = nullptr);

private:
    int fd_ = -1;
    struct libevdev* dev_ = nullptr;
    std::string path_;
    std::string name_;
    AxisRange x_axis_;
    AxisRange y_axis_;
    bool has_mt_ = false;
};

}  // namespace asg
