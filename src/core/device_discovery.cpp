#include "core/device_discovery.h"

#include <fcntl.h>
#include <grp.h>
#include <libevdev/libevdev.h>
#include <libudev.h>
#include <linux/input-event-codes.h>
#include <sys/utsname.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace asg {

namespace {

std::string read_trimmed_file(const std::filesystem::path& p) {
    std::ifstream ifs(p);
    if (!ifs.is_open()) return {};
    std::string line;
    std::getline(ifs, line);
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r' || line.back() == ' ')) {
        line.pop_back();
    }
    return line;
}

uint16_t read_hex_u16(const std::filesystem::path& p) {
    const std::string s = read_trimmed_file(p);
    if (s.empty()) return 0;
    try {
        return static_cast<uint16_t>(std::stoul(s, nullptr, 16));
    } catch (...) {
        return 0;
    }
}

bool sysfs_bit_set(const std::string& hex_words, unsigned int bit) {
    // Kernel sysfs bitmask format: space-separated hex words, most significant word first.
    std::vector<uint64_t> words;
    std::istringstream iss(hex_words);
    std::string token;
    while (iss >> token) {
        try {
            words.push_back(std::stoull(token, nullptr, 16));
        } catch (...) {
            return false;
        }
    }
    if (words.empty()) return false;

    constexpr unsigned int bits_per_word = sizeof(unsigned long) * 8;
    const size_t word_from_lsb = bit / bits_per_word;
    const unsigned int bit_in_word = bit % bits_per_word;
    if (word_from_lsb >= words.size()) return false;
    const size_t idx = words.size() - 1 - word_from_lsb;
    return (words[idx] & (uint64_t{1} << bit_in_word)) != 0;
}

std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

bool is_user_in_group(const char* group_name) {
    struct group* grp = getgrnam(group_name);
    if (!grp) return false;
    const gid_t target_gid = grp->gr_gid;
    if (getegid() == target_gid) return true;

    int ngroups = getgroups(0, nullptr);
    if (ngroups <= 0) return false;
    std::vector<gid_t> groups(static_cast<size_t>(ngroups));
    ngroups = getgroups(ngroups, groups.data());
    if (ngroups < 0) return false;
    return std::find(groups.begin(), groups.begin() + ngroups, target_gid) != groups.begin() + ngroups;
}

std::string read_os_pretty_name() {
    std::ifstream ifs("/etc/os-release");
    std::string line;
    while (std::getline(ifs, line)) {
        if (line.rfind("PRETTY_NAME=", 0) == 0) {
            std::string val = line.substr(12);
            if (val.size() >= 2 && val.front() == '"' && val.back() == '"') {
                val = val.substr(1, val.size() - 2);
            }
            return val;
        }
    }
    return "Linux";
}

}  // namespace

int BacklightInfo::percent() const {
    if (max <= 0) return 0;
    const double pct = (static_cast<double>(current) * 100.0) / static_cast<double>(max);
    return std::clamp(static_cast<int>(std::lround(pct)), 0, 100);
}

bool command_exists_in_path(const std::string& cmd) {
    if (cmd.empty()) return false;
    if (cmd.find('/') != std::string::npos) {
        return ::access(cmd.c_str(), X_OK) == 0;
    }
    const char* path_env = std::getenv("PATH");
    if (!path_env) return false;
    std::istringstream iss(path_env);
    std::string dir;
    while (std::getline(iss, dir, ':')) {
        if (dir.empty()) continue;
        const auto candidate = std::filesystem::path(dir) / cmd;
        if (::access(candidate.c_str(), X_OK) == 0) {
            return true;
        }
    }
    return false;
}

std::vector<TouchpadInfo> discover_touchpads() {
    std::vector<TouchpadInfo> results;

    struct udev* udev_ctx = udev_new();
    struct udev_enumerate* enumerate = udev_ctx ? udev_enumerate_new(udev_ctx) : nullptr;
    if (enumerate) {
        udev_enumerate_add_match_subsystem(enumerate, "input");
        udev_enumerate_scan_devices(enumerate);

        struct udev_list_entry* entry = nullptr;
        udev_list_entry_foreach(entry, udev_enumerate_get_list_entry(enumerate)) {
            const char* syspath = udev_list_entry_get_name(entry);
            if (!syspath) continue;

            struct udev_device* dev = udev_device_new_from_syspath(udev_ctx, syspath);
            if (!dev) continue;

            const char* devnode = udev_device_get_devnode(dev);
            if (!devnode || std::string_view(devnode).find("/dev/input/event") != 0) {
                udev_device_unref(dev);
                continue;
            }

            const char* prop_touchpad = udev_device_get_property_value(dev, "ID_INPUT_TOUCHPAD");
            const bool udev_is_touchpad = prop_touchpad && std::string_view(prop_touchpad) == "1";

            // Also inspect sysfs capabilities so we can identify touchpads even if udev rules are minimal
            const std::filesystem::path event_sysfs(syspath);
            const std::filesystem::path input_dev = event_sysfs / "device";

            const std::string name = read_trimmed_file(input_dev / "name");
            const std::string phys = read_trimmed_file(input_dev / "phys");
            const std::string abs_caps = read_trimmed_file(input_dev / "capabilities" / "abs");
            const std::string key_caps = read_trimmed_file(input_dev / "capabilities" / "key");
            const std::string props_caps = read_trimmed_file(input_dev / "properties");

            const bool has_abs_x = sysfs_bit_set(abs_caps, ABS_X);
            const bool has_abs_y = sysfs_bit_set(abs_caps, ABS_Y);
            const bool has_mt_x = sysfs_bit_set(abs_caps, ABS_MT_POSITION_X);
            const bool has_mt_y = sysfs_bit_set(abs_caps, ABS_MT_POSITION_Y);
            const bool has_finger = sysfs_bit_set(key_caps, BTN_TOOL_FINGER);
            const bool has_touch = sysfs_bit_set(key_caps, BTN_TOUCH);
            const bool is_pointer = sysfs_bit_set(props_caps, INPUT_PROP_POINTER);
            const bool is_direct = sysfs_bit_set(props_caps, INPUT_PROP_DIRECT);
            const bool is_buttonpad = sysfs_bit_set(props_caps, INPUT_PROP_BUTTONPAD);

            const bool sysfs_looks_like_touchpad =
                !is_direct && ((has_mt_x && has_mt_y) || (has_abs_x && has_abs_y)) &&
                (has_finger || (is_pointer && has_touch));

            if (!udev_is_touchpad && !sysfs_looks_like_touchpad) {
                udev_device_unref(dev);
                continue;
            }

            TouchpadInfo info;
            info.device_path = devnode;
            info.sysfs_path = syspath;
            info.name = name;
            info.phys = phys;
            info.vendor_id = read_hex_u16(input_dev / "id" / "vendor");
            info.product_id = read_hex_u16(input_dev / "id" / "product");
            info.bus_type = read_hex_u16(input_dev / "id" / "bustype");
            info.is_udev_touchpad = udev_is_touchpad;
            info.is_clickpad = is_buttonpad;
            info.has_multitouch = has_mt_x && has_mt_y;
            info.has_pressure = sysfs_bit_set(abs_caps, ABS_MT_PRESSURE) || sysfs_bit_set(abs_caps, ABS_PRESSURE);
            info.has_touch_major = sysfs_bit_set(abs_caps, ABS_MT_TOUCH_MAJOR);

            if (const char* wmm = udev_device_get_property_value(dev, "ID_INPUT_WIDTH_MM"); wmm && *wmm) {
                try { info.width_mm = std::stod(wmm); } catch (...) {}
            }
            if (const char* hmm = udev_device_get_property_value(dev, "ID_INPUT_HEIGHT_MM"); hmm && *hmm) {
                try { info.height_mm = std::stod(hmm); } catch (...) {}
            }

            // Probe exact axis bounds via libevdev (O_RDONLY | O_NONBLOCK — strictly passive)
            const int fd = ::open(devnode, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
            if (fd >= 0) {
                struct libevdev* evdev = nullptr;
                if (libevdev_new_from_fd(fd, &evdev) == 0 && evdev != nullptr) {
                    info.readable = true;
                    if (const auto* mt_x = libevdev_get_abs_info(evdev, ABS_MT_POSITION_X); mt_x != nullptr) {
                        info.x_axis = {mt_x->minimum, mt_x->maximum, mt_x->resolution};
                    } else if (const auto* ax = libevdev_get_abs_info(evdev, ABS_X); ax != nullptr) {
                        info.x_axis = {ax->minimum, ax->maximum, ax->resolution};
                    }

                    if (const auto* mt_y = libevdev_get_abs_info(evdev, ABS_MT_POSITION_Y); mt_y != nullptr) {
                        info.y_axis = {mt_y->minimum, mt_y->maximum, mt_y->resolution};
                    } else if (const auto* ay = libevdev_get_abs_info(evdev, ABS_Y); ay != nullptr) {
                        info.y_axis = {ay->minimum, ay->maximum, ay->resolution};
                    }

                    if (const int slots = libevdev_get_num_slots(evdev); slots > 0) {
                        info.max_slots = slots;
                    }
                    if (info.width_mm <= 0.0 && info.x_axis.valid() && info.x_axis.resolution > 0) {
                        info.width_mm = static_cast<double>(info.x_axis.span()) / info.x_axis.resolution;
                    }
                    if (info.height_mm <= 0.0 && info.y_axis.valid() && info.y_axis.resolution > 0) {
                        info.height_mm = static_cast<double>(info.y_axis.span()) / info.y_axis.resolution;
                    }
                    libevdev_free(evdev);
                } else {
                    info.access_error = "libevdev_new_from_fd failed";
                }
                ::close(fd);
            } else {
                info.readable = false;
                info.access_error = std::strerror(errno);
            }

            // Score device for automatic selection
            int score = 0;
            if (info.is_udev_touchpad) score += 50;
            if (info.has_multitouch) score += 30;
            if (info.readable) score += 20;
            const std::string lower_name = to_lower(info.name);
            if (lower_name.find("touchpad") != std::string::npos ||
                lower_name.find("trackpad") != std::string::npos) {
                score += 20;
            }
            if (lower_name.find("virtual") != std::string::npos) {
                score -= 10;
            }
            info.priority_score = score;

            results.push_back(std::move(info));
            udev_device_unref(dev);
        }

        udev_enumerate_unref(enumerate);
    }
    if (udev_ctx) {
        udev_unref(udev_ctx);
    }

    std::sort(results.begin(), results.end(), [](const TouchpadInfo& a, const TouchpadInfo& b) {
        if (a.priority_score != b.priority_score) return a.priority_score > b.priority_score;
        return a.device_path < b.device_path;
    });

    return results;
}

std::optional<TouchpadInfo> select_touchpad(const std::vector<TouchpadInfo>& devices,
                                            const std::string& preference) {
    if (devices.empty()) return std::nullopt;
    if (preference.empty() || preference == "auto") {
        // Prefer highest-priority readable device; fall back to highest-priority overall
        for (const auto& d : devices) {
            if (d.readable) return d;
        }
        return devices.front();
    }

    // Exact path match first
    for (const auto& d : devices) {
        if (d.device_path == preference) return d;
    }

    // Case-insensitive substring match against device name or phys
    const std::string needle = to_lower(preference);
    for (const auto& d : devices) {
        if (to_lower(d.name).find(needle) != std::string::npos ||
            to_lower(d.phys).find(needle) != std::string::npos) {
            return d;
        }
    }

    return std::nullopt;
}

std::vector<BacklightInfo> discover_backlights() {
    std::vector<BacklightInfo> result;
    const std::filesystem::path base("/sys/class/backlight");
    std::error_code ec;
    if (!std::filesystem::exists(base, ec)) return result;

    for (const auto& entry : std::filesystem::directory_iterator(base, ec)) {
        if (ec) break;
        BacklightInfo info;
        info.name = entry.path().filename().string();
        info.sysfs_path = entry.path().string();
        try {
            const std::string max_s = read_trimmed_file(entry.path() / "max_brightness");
            const std::string cur_s = read_trimmed_file(entry.path() / "actual_brightness");
            const std::string fallback_cur = read_trimmed_file(entry.path() / "brightness");
            if (!max_s.empty()) info.max = std::stoll(max_s);
            if (!cur_s.empty()) {
                info.current = std::stoll(cur_s);
            } else if (!fallback_cur.empty()) {
                info.current = std::stoll(fallback_cur);
            }
        } catch (...) {
            continue;
        }
        if (info.max > 0) {
            result.push_back(std::move(info));
        }
    }

    std::sort(result.begin(), result.end(), [](const BacklightInfo& a, const BacklightInfo& b) {
        return a.name < b.name;
    });
    return result;
}

SystemDiagnostics run_system_diagnostics(const std::string& device_preference) {
    SystemDiagnostics diag;
    diag.os_name = read_os_pretty_name();

    struct utsname uts{};
    if (uname(&uts) == 0) {
        diag.kernel_version = std::string(uts.release) + " " + uts.machine;
    }

    diag.hardware_vendor = read_trimmed_file("/sys/class/dmi/id/sys_vendor");
    diag.hardware_model = read_trimmed_file("/sys/class/dmi/id/product_name");
    diag.wayland_session = std::getenv("WAYLAND_DISPLAY") != nullptr;
    diag.hyprland_detected = std::getenv("HYPRLAND_INSTANCE_SIGNATURE") != nullptr;
    diag.omarchy_detected = std::filesystem::exists("/usr/share/omarchy");
    diag.user_in_input_group = is_user_in_group("input");
    diag.touchpads = discover_touchpads();
    diag.backlights = discover_backlights();

    // Check 1: Touchpad hardware presence
    const auto selected = select_touchpad(diag.touchpads, device_preference);
    if (selected.has_value()) {
        diag.checks.push_back({
            "touchpad_hardware",
            true,
            false,
            selected->name + " (" + selected->device_path + ")",
            "",
        });

        // Check 2: Touchpad read permission
        if (selected->readable) {
            std::ostringstream detail;
            detail << "Readable (" << selected->device_path << ")";
            if (selected->x_axis.valid() && selected->y_axis.valid()) {
                detail << ", X=[" << selected->x_axis.min << ".." << selected->x_axis.max
                       << "], Y=[" << selected->y_axis.min << ".." << selected->y_axis.max << "]";
            }
            diag.checks.push_back({"touchpad_permissions", true, false, detail.str(), ""});
        } else {
            diag.checks.push_back({
                "touchpad_permissions",
                false,
                false,
                "Cannot open " + selected->device_path + ": " + selected->access_error,
                "Install the seat-scoped udev rule (70-asus-smart-gesture.rules) and run "
                "'sudo udevadm control --reload-rules && sudo udevadm trigger --subsystem-match=input --action=change', "
                "or run scripts/install.sh.",
            });
        }
    } else {
        diag.checks.push_back({
            "touchpad_hardware",
            false,
            false,
            "No touchpad detected matching '" + device_preference + "'",
            "Verify kernel I2C/HID touchpad driver is loaded and run 'asus-smart-gesture devices'.",
        });
    }

    // Check 3: Audio (PipeWire / WirePlumber)
    const bool has_wpctl = command_exists_in_path("wpctl");
    diag.checks.push_back({
        "audio_wireplumber",
        has_wpctl,
        false,
        has_wpctl ? "wpctl available (PipeWire/WirePlumber)" : "wpctl not found in PATH",
        has_wpctl ? "" : "Install wireplumber: sudo pacman -S wireplumber",
    });

    // Check 4: Backlight
    const bool has_backlight = !diag.backlights.empty();
    const bool has_bctl = command_exists_in_path("brightnessctl");
    diag.checks.push_back({
        "display_backlight",
        has_backlight,
        true,
        has_backlight ? (diag.backlights.front().name + " (" +
                         std::to_string(diag.backlights.front().percent()) + "%)")
                      : "No /sys/class/backlight devices found",
        has_backlight ? (has_bctl ? "" : "Optional: install brightnessctl for fallback backlight writes")
                      : "Desktop displays require DDC/CI (ddcutil) with include_external_ddc = true.",
    });

    // Check 5: OSD
    const bool has_omarchy_osd = command_exists_in_path("omarchy-osd");
    diag.checks.push_back({
        "osd_backend",
        true,
        true,
        has_omarchy_osd ? "Native Omarchy OSD (omarchy-osd) + built-in Wayland LayerShell OSD available"
                        : "Built-in Wayland LayerShell OSD available",
        "",
    });

    // Check 6: Wayland / Hyprland session
    diag.checks.push_back({
        "wayland_session",
        diag.wayland_session,
        true,
        diag.hyprland_detected ? "Wayland + Hyprland active"
                               : (diag.wayland_session ? "Wayland session active" : "No WAYLAND_DISPLAY in environment"),
        diag.wayland_session ? "" : "Run inside your active Wayland/Hyprland user session for OSD & GUI.",
    });

    return diag;
}

}  // namespace asg
