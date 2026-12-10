#include "osd/osd_backend.h"

#include "core/device_discovery.h"
#include "core/logger.h"
#include "osd/omarchy_osd.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QProcess>

namespace asg {

namespace {

bool show_wayland_osd(const OsdEvent& event, const OsdConfig& cfg) {
    // 1. Try already-running GUI/tray Wayland OSD service over session D-Bus (instant, zero fork)
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.isConnected()) {
        QDBusMessage msg = QDBusMessage::createMethodCall(
            QStringLiteral("org.omarchy.AsusSmartGesture"),
            QStringLiteral("/Osd"),
            QStringLiteral("org.omarchy.AsusSmartGesture.Osd"),
            QStringLiteral("Show"));
        msg << QString::fromStdString(event.icon)
            << QString::fromStdString(event.message)
            << (event.progress.has_value() ? *event.progress : -1)
            << QString::fromStdString(cfg.position)
            << cfg.scale
            << (event.duration_ms > 0 ? event.duration_ms : cfg.duration_ms);
        QDBusMessage reply = bus.call(msg, QDBus::Block, 150);
        if (reply.type() == QDBusMessage::ReplyMessage) {
            return true;
        }
    }

    // 2. Fallback to launching the standalone focus-free LayerShellQt OSD helper if installed
    if (command_exists_in_path("asus-smart-gesture-gui")) {
        QStringList args = {
            "--osd-only",
            "--osd-icon", QString::fromStdString(event.icon),
            "--osd-message", QString::fromStdString(event.message),
            "--osd-progress", QString::number(event.progress.has_value() ? *event.progress : -1),
            "--osd-position", QString::fromStdString(cfg.position),
            "--osd-scale", QString::number(cfg.scale, 'f', 2),
            "--osd-duration", QString::number(event.duration_ms > 0 ? event.duration_ms : cfg.duration_ms),
        };
        return QProcess::startDetached(QStringLiteral("asus-smart-gesture-gui"), args);
    }

    return false;
}

}  // namespace

void CompositeOsdBackend::show(const OsdEvent& event, const OsdConfig& cfg) {
    if (!cfg.enabled || cfg.backend == "none") return;

    if (cfg.backend == "omarchy") {
        if (!show_omarchy_osd(event, cfg)) {
            log_debug("osd", "omarchy-osd unavailable");
        }
        return;
    }

    if (cfg.backend == "wayland") {
        if (!show_wayland_osd(event, cfg)) {
            show_omarchy_osd(event, cfg);
        }
        return;
    }

    // auto: prefer native Omarchy OSD when running on Omarchy, otherwise built-in Wayland LayerShell OSD
    if (omarchy_osd_available()) {
        show_omarchy_osd(event, cfg);
    } else {
        show_wayland_osd(event, cfg);
    }
}

}  // namespace asg
