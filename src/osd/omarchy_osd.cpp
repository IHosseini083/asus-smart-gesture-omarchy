#include "osd/omarchy_osd.h"

#include "core/device_discovery.h"

#include <QProcess>

#include <chrono>

namespace asg {

bool omarchy_osd_available() {
    static const bool available = command_exists_in_path("omarchy-osd");
    return available;
}

bool show_omarchy_osd(const OsdEvent& event, const OsdConfig& cfg) {
    if (!omarchy_osd_available()) return false;

    // Coalesce burst OSD spawns (< 35 ms apart) during fast slides to keep latency silky smooth.
    static auto last_dispatch = std::chrono::steady_clock::time_point{};
    static std::string last_icon;
    const auto now = std::chrono::steady_clock::now();
    if (event.icon == last_icon && (now - last_dispatch) < std::chrono::milliseconds(35)) {
        return true;
    }
    last_dispatch = now;
    last_icon = event.icon;

    QStringList args;
    if (!event.icon.empty()) {
        args << "-i" << QString::fromStdString(event.icon);
    }
    if (event.progress.has_value()) {
        args << "-p" << QString::number(*event.progress);
    } else if (!event.message.empty()) {
        args << "-m" << QString::fromStdString(event.message);
    }
    const int dur = event.duration_ms > 0 ? event.duration_ms : cfg.duration_ms;
    args << "-d" << QString::number(dur);

    return QProcess::startDetached(QStringLiteral("omarchy-osd"), args);
}

}  // namespace asg
