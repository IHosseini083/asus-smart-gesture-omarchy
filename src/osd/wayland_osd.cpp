#include "osd/wayland_osd.h"

#include "gui/theme.h"

#include <LayerShellQt/Window>
#include <QDBusConnection>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QUrl>

#include <algorithm>

namespace asg {

WaylandOsdController::WaylandOsdController(OmarchyTheme* theme, QObject* parent)
    : QObject(parent), theme_(theme) {
    hide_timer_.setSingleShot(true);
    connect(&hide_timer_, &QTimer::timeout, this, [this]() {
        showing_ = false;
        emit updated();
        if (window_) {
            window_->hide();
        }
        emit dismissed();
    });
}

void WaylandOsdController::register_dbus() {
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) return;
    bus.registerService(QStringLiteral("org.omarchy.AsusSmartGesture"));
    bus.registerObject(QStringLiteral("/Osd"), this, QDBusConnection::ExportScriptableSlots);
}

QString WaylandOsdController::glyph_for_icon(const QString& icon) {
    const QString k = icon.toLower();
    if (k == "volume-muted") return QStringLiteral("");
    if (k == "volume-low") return QStringLiteral("");
    if (k == "volume-medium") return QStringLiteral("");
    if (k == "volume-high" || k == "volume") return QStringLiteral("");
    if (k == "brightness" || k == "display") return QStringLiteral("󰍹");
    if (k == "media-play") return QStringLiteral("󰐊");
    if (k == "media-pause") return QStringLiteral("󰏤");
    if (k == "media-next") return QStringLiteral("󰒭");
    if (k == "media-previous") return QStringLiteral("󰒮");
    if (k == "touchpad") return QStringLiteral("󰟸");
    return QStringLiteral("󰟸");
}

void WaylandOsdController::ensure_window() {
    if (window_) return;
    engine_ = new QQmlApplicationEngine(this);
    engine_->rootContext()->setContextProperty(QStringLiteral("osdModel"), this);
    engine_->rootContext()->setContextProperty(QStringLiteral("theme"), theme_);
    engine_->load(QUrl(QStringLiteral("qrc:/qml/OsdOverlay.qml")));

    if (!engine_->rootObjects().isEmpty()) {
        window_ = qobject_cast<QQuickWindow*>(engine_->rootObjects().first());
        if (window_) {
            window_->setFlags(Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus | Qt::Tool);
            if (auto* lsw = LayerShellQt::Window::get(window_)) {
                lsw->setLayer(LayerShellQt::Window::LayerOverlay);
                lsw->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
                lsw->setExclusiveZone(0);
                lsw->setScope(QStringLiteral("asus-smart-gesture-osd"));
            }
        }
    }
}

void WaylandOsdController::apply_layer_shell_position(const QString& position) {
    if (!window_) return;
    auto* lsw = LayerShellQt::Window::get(window_);
    if (!lsw) return;

    const QString pos = position.toLower();
    if (pos == "top-center") {
        lsw->setAnchors(LayerShellQt::Window::AnchorTop);
        lsw->setMargins(QMargins(0, 32, 0, 0));
    } else if (pos == "top-right") {
        lsw->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop |
                                                      LayerShellQt::Window::AnchorRight));
        lsw->setMargins(QMargins(0, 32, 32, 0));
    } else if (pos == "bottom-right") {
        lsw->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorBottom |
                                                      LayerShellQt::Window::AnchorRight));
        lsw->setMargins(QMargins(0, 0, 32, 48));
    } else {
        // Default: bottom-center
        lsw->setAnchors(LayerShellQt::Window::AnchorBottom);
        lsw->setMargins(QMargins(0, 0, 0, 56));
    }
}

void WaylandOsdController::Show(const QString& icon,
                                const QString& message,
                                int progress,
                                const QString& position,
                                double scale,
                                int durationMs) {
    ensure_window();
    icon_glyph_ = glyph_for_icon(icon);
    message_ = message;
    progress_ = progress;
    scale_ = std::clamp(scale, 0.75, 2.0);
    showing_ = true;

    apply_layer_shell_position(position);
    emit updated();

    if (window_) {
        window_->show();
    }
    hide_timer_.start(std::clamp(durationMs, 300, 5000));
}

}  // namespace asg
