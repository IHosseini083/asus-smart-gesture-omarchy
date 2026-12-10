#include "core/evdev_reader.h"

#include <fcntl.h>
#include <libevdev/libevdev.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>

namespace asg {

EvdevReader::~EvdevReader() {
    close();
}

EvdevReader::EvdevReader(EvdevReader&& other) noexcept
    : fd_(other.fd_),
      dev_(other.dev_),
      path_(std::move(other.path_)),
      name_(std::move(other.name_)),
      x_axis_(other.x_axis_),
      y_axis_(other.y_axis_),
      has_mt_(other.has_mt_) {
    other.fd_ = -1;
    other.dev_ = nullptr;
}

EvdevReader& EvdevReader::operator=(EvdevReader&& other) noexcept {
    if (this != &other) {
        close();
        fd_ = other.fd_;
        dev_ = other.dev_;
        path_ = std::move(other.path_);
        name_ = std::move(other.name_);
        x_axis_ = other.x_axis_;
        y_axis_ = other.y_axis_;
        has_mt_ = other.has_mt_;
        other.fd_ = -1;
        other.dev_ = nullptr;
    }
    return *this;
}

bool EvdevReader::open(const std::string& device_path, std::string* error_out) {
    close();

    // Strictly passive O_RDONLY: never grabs input stream or modifies device state.
    const int fd = ::open(device_path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) {
        if (error_out) {
            *error_out = "open(" + device_path + ") failed: " + std::strerror(errno);
        }
        return false;
    }

    struct libevdev* dev = nullptr;
    const int rc = libevdev_new_from_fd(fd, &dev);
    if (rc < 0 || !dev) {
        if (error_out) {
            *error_out = "libevdev_new_from_fd(" + device_path + ") failed: " + std::strerror(-rc);
        }
        ::close(fd);
        return false;
    }

    const auto* mt_x = libevdev_get_abs_info(dev, ABS_MT_POSITION_X);
    const auto* mt_y = libevdev_get_abs_info(dev, ABS_MT_POSITION_Y);
    const auto* abs_x = libevdev_get_abs_info(dev, ABS_X);
    const auto* abs_y = libevdev_get_abs_info(dev, ABS_Y);

    AxisRange xr{};
    AxisRange yr{};
    bool has_mt = false;

    if (mt_x && mt_y) {
        xr = {mt_x->minimum, mt_x->maximum, mt_x->resolution};
        yr = {mt_y->minimum, mt_y->maximum, mt_y->resolution};
        has_mt = true;
    } else if (abs_x && abs_y) {
        xr = {abs_x->minimum, abs_x->maximum, abs_x->resolution};
        yr = {abs_y->minimum, abs_y->maximum, abs_y->resolution};
        has_mt = false;
    } else {
        if (error_out) {
            *error_out = "Device " + device_path + " does not expose absolute X/Y axes";
        }
        libevdev_free(dev);
        ::close(fd);
        return false;
    }

    if (!xr.valid() || !yr.valid()) {
        if (error_out) {
            *error_out = "Device " + device_path + " reported invalid axis bounds";
        }
        libevdev_free(dev);
        ::close(fd);
        return false;
    }

    fd_ = fd;
    dev_ = dev;
    path_ = device_path;
    const char* raw_name = libevdev_get_name(dev_);
    name_ = raw_name ? raw_name : device_path;
    x_axis_ = xr;
    y_axis_ = yr;
    has_mt_ = has_mt;
    return true;
}

void EvdevReader::close() {
    if (dev_) {
        libevdev_free(dev_);
        dev_ = nullptr;
    }
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
    path_.clear();
    name_.clear();
    x_axis_ = {};
    y_axis_ = {};
    has_mt_ = false;
}

ReadResult EvdevReader::drain_events(const std::function<void(const input_event&)>& on_event,
                                     const std::function<void()>& on_sync_reset,
                                     std::string* error_out) {
    if (!is_open()) {
        if (error_out) *error_out = "EvdevReader is not open";
        return ReadResult::Error;
    }

    bool had_events = false;
    bool had_sync = false;

    while (true) {
        struct input_event ev{};
        int rc = libevdev_next_event(dev_, LIBEVDEV_READ_FLAG_NORMAL, &ev);

        if (rc == LIBEVDEV_READ_STATUS_SYNC) {
            had_sync = true;
            if (on_sync_reset) {
                on_sync_reset();
            }
            while (rc == LIBEVDEV_READ_STATUS_SYNC) {
                if (on_event) on_event(ev);
                rc = libevdev_next_event(dev_, LIBEVDEV_READ_FLAG_SYNC, &ev);
            }
            if (rc == -EAGAIN) {
                return ReadResult::Synced;
            }
            if (rc < 0) {
                if (rc == -ENODEV) return ReadResult::DeviceLost;
                if (error_out) *error_out = std::strerror(-rc);
                return ReadResult::Error;
            }
            continue;
        }

        if (rc == LIBEVDEV_READ_STATUS_SUCCESS) {
            had_events = true;
            if (on_event) on_event(ev);
            continue;
        }

        if (rc == -EAGAIN) {
            if (had_sync) return ReadResult::Synced;
            return had_events ? ReadResult::Ok : ReadResult::Again;
        }

        if (rc == -ENODEV) {
            if (error_out) *error_out = "Touchpad device disconnected (ENODEV)";
            return ReadResult::DeviceLost;
        }

        if (error_out) {
            *error_out = std::string("libevdev_next_event error: ") + std::strerror(-rc);
        }
        return ReadResult::Error;
    }
}

}  // namespace asg
