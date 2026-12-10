#include "osd/omarchy_osd.h"

#include "core/device_discovery.h"

#include <QProcess>

namespace asg {

bool omarchy_osd_available() {
    return command_exists_in_path("omarchy-osd");
}

bool show_omarchy_osd(const OsdEvent& event, const OsdConfig& cfg) {
    if (!omarchy_osd_available()) return false;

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
