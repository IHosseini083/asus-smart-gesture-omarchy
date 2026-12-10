#include "actions/brightness_controller.h"

#include "core/logger.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QProcess>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace asg {

namespace {

std::optional<BacklightInfo> select_backlight(const std::string& preferred) {
    const auto devices = discover_backlights();
    if (devices.empty()) return std::nullopt;
    if (preferred.empty() || preferred == "auto") {
        // Prefer intel_backlight / amdgpu_bl / nvidia_wmi / acpi_video in order if multiple exist
        for (const auto& d : devices) {
            if (d.name.find("intel") != std::string::npos ||
                d.name.find("amdgpu") != std::string::npos) {
                return d;
            }
        }
        return devices.front();
    }
    for (const auto& d : devices) {
        if (d.name == preferred) return d;
    }
    return devices.front();
}

}  // namespace

std::optional<BrightnessState> LinuxBrightnessController::read_state(const std::string& preferred_device) {
    const auto dev = select_backlight(preferred_device);
    if (!dev.has_value()) return std::nullopt;
    return BrightnessState{dev->name, dev->percent()};
}

bool LinuxBrightnessController::set_via_logind(const std::string& device_name, uint32_t raw_value) {
    QDBusConnection bus = QDBusConnection::systemBus();
    if (!bus.isConnected()) return false;

    QDBusInterface iface("org.freedesktop.login1",
                         "/org/freedesktop/login1/session/auto",
                         "org.freedesktop.login1.Session",
                         bus);
    if (!iface.isValid()) return false;

    QDBusReply<void> reply = iface.call("SetBrightness",
                                        QStringLiteral("backlight"),
                                        QString::fromStdString(device_name),
                                        raw_value);
    return reply.isValid();
}

bool LinuxBrightnessController::set_via_brightnessctl(const std::string& device_name, int target_percent) {
    QProcess proc;
    proc.start("brightnessctl",
               {"-q", "-d", QString::fromStdString(device_name), "set",
                QString("%1%").arg(target_percent)});
    if (!proc.waitForFinished(1500)) {
        proc.kill();
        proc.waitForFinished(200);
        return false;
    }
    return proc.exitStatus() == QProcess::NormalExit && proc.exitCode() == 0;
}

void LinuxBrightnessController::adjust_external_ddc_async(int delta_percent) {
    if (!command_exists_in_path("ddcutil")) return;
    const QString op = delta_percent >= 0 ? "+" : "-";
    const QString mag = QString::number(std::abs(delta_percent));
    QProcess::startDetached("ddcutil", {"setvcp", "10", op, mag, "--noverify"});
}

std::optional<BrightnessState> LinuxBrightnessController::adjust_brightness(int delta_percent,
                                                                            const BrightnessConfig& cfg) {
    const auto dev = select_backlight(cfg.device);
    if (!dev.has_value()) {
        if (cfg.include_external_ddc && command_exists_in_path("ddcutil")) {
            adjust_external_ddc_async(delta_percent);
            return BrightnessState{"ddc-external", std::clamp(50 + delta_percent, 0, 100)};
        }
        log_warn("brightness", "No /sys/class/backlight devices discovered");
        return std::nullopt;
    }

    const int current_pct = dev->percent();
    const int min_pct = std::clamp(cfg.min_percent, 0, 20);
    const int target_pct = std::clamp(current_pct + delta_percent, min_pct, 100);
    const uint32_t raw_target = static_cast<uint32_t>(
        std::clamp<int64_t>(
            static_cast<int64_t>(std::lround((static_cast<double>(target_pct) / 100.0) *
                                             static_cast<double>(dev->max))),
            0, dev->max));

    bool ok = false;
    if (cfg.backend == "brightnessctl") {
        ok = set_via_brightnessctl(dev->name, target_pct);
    } else if (cfg.backend == "logind") {
        ok = set_via_logind(dev->name, raw_target);
    } else {
        // Auto: fast native systemd-logind D-Bus first, fallback to brightnessctl
        ok = set_via_logind(dev->name, raw_target);
        if (!ok) {
            ok = set_via_brightnessctl(dev->name, target_pct);
        }
    }

    if (!ok) {
        log_warn("brightness", "Failed to adjust brightness for " + dev->name);
        return std::nullopt;
    }

    if (cfg.include_external_ddc) {
        adjust_external_ddc_async(delta_percent);
    }

    return BrightnessState{dev->name, target_pct};
}

}  // namespace asg
