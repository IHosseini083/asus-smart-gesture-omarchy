#include "tray/status_notifier.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCall>

QDBusArgument& operator<<(QDBusArgument& arg, const asg::DBusMenuItem& item) {
    arg.beginStructure();
    arg << item.id << item.properties << item.children;
    arg.endStructure();
    return arg;
}

const QDBusArgument& operator>>(const QDBusArgument& arg, asg::DBusMenuItem& item) {
    arg.beginStructure();
    arg >> item.id >> item.properties >> item.children;
    arg.endStructure();
    return arg;
}

namespace asg {

namespace {

constexpr int kMenuStatus = 1;
constexpr int kMenuTogglePause = 2;
constexpr int kMenuOpenSettings = 3;
constexpr int kMenuRestartService = 4;
constexpr int kMenuDiagnostics = 5;
constexpr int kMenuSeparator = 6;
constexpr int kMenuQuit = 7;

QVariant make_child(int id, const QVariantMap& props) {
    DBusMenuItem item;
    item.id = id;
    item.properties = props;
    return QVariant::fromValue(item);
}

}  // namespace

DBusMenuAdapter::DBusMenuAdapter(QObject* parent) : QObject(parent) {
    qDBusRegisterMetaType<DBusMenuItem>();
}

void DBusMenuAdapter::set_state(bool service_running, bool paused) {
    if (service_running_ == service_running && paused_ == paused) return;
    service_running_ = service_running;
    paused_ = paused;
    ++revision_;
    emit LayoutUpdated(revision_, 0);
}

uint DBusMenuAdapter::GetLayout(int parentId, int, const QStringList&, DBusMenuItem& layout) {
    layout.id = parentId;
    layout.properties = {{QStringLiteral("children-display"), QStringLiteral("submenu")}};
    layout.children.clear();

    if (parentId == 0) {
        const QString status_label =
            !service_running_ ? QStringLiteral("Service: Stopped")
                              : (paused_ ? QStringLiteral("Service: Paused") : QStringLiteral("Service: Active"));
        layout.children
            << make_child(kMenuStatus, {{QStringLiteral("label"), status_label},
                                        {QStringLiteral("enabled"), false}})
            << make_child(kMenuTogglePause,
                          {{QStringLiteral("label"),
                            paused_ ? QStringLiteral("Resume Gestures") : QStringLiteral("Pause Gestures")},
                           {QStringLiteral("enabled"), service_running_}})
            << make_child(kMenuOpenSettings, {{QStringLiteral("label"), QStringLiteral("Open Settings")}})
            << make_child(kMenuRestartService, {{QStringLiteral("label"), QStringLiteral("Restart Service")}})
            << make_child(kMenuDiagnostics, {{QStringLiteral("label"), QStringLiteral("Diagnostics")}})
            << make_child(kMenuSeparator, {{QStringLiteral("type"), QStringLiteral("separator")}})
            << make_child(kMenuQuit, {{QStringLiteral("label"), QStringLiteral("Quit")}});
    }
    return revision_;
}

void DBusMenuAdapter::Event(int id, const QString& eventId, const QDBusVariant&, uint) {
    if (eventId == QStringLiteral("clicked")) {
        emit actionTriggered(id);
    }
}

bool DBusMenuAdapter::AboutToShow(int) {
    return false;
}

StatusNotifierItem::StatusNotifierItem(QObject* parent) : QObject(parent), menu_adapter_(this) {
    connect(&menu_adapter_, &DBusMenuAdapter::actionTriggered, this, [this](int id) {
        switch (id) {
            case kMenuTogglePause:    emit togglePauseRequested(); break;
            case kMenuOpenSettings:   emit openSettingsRequested(); break;
            case kMenuRestartService: emit restartServiceRequested(); break;
            case kMenuDiagnostics:    emit openDiagnosticsRequested(); break;
            case kMenuQuit:           emit quitRequested(); break;
            default: break;
        }
    });
}

bool StatusNotifierItem::register_with_watcher() {
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) return false;

    const QString service_name =
        QStringLiteral("org.kde.StatusNotifierItem-%1-1").arg(QCoreApplication::applicationPid());
    if (!bus.registerService(service_name)) return false;

    bus.registerObject(QStringLiteral("/StatusNotifierItem"), this,
                       QDBusConnection::ExportScriptableContents | QDBusConnection::ExportAllProperties);
    bus.registerObject(QStringLiteral("/MenuBar"), &menu_adapter_,
                       QDBusConnection::ExportScriptableContents | QDBusConnection::ExportAllProperties);

    QDBusMessage reg = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.StatusNotifierWatcher"),
        QStringLiteral("/StatusNotifierWatcher"),
        QStringLiteral("org.kde.StatusNotifierWatcher"),
        QStringLiteral("RegisterStatusNotifierItem"));
    reg << service_name;
    bus.asyncCall(reg);
    return true;
}

void StatusNotifierItem::update_state(bool service_running, bool paused) {
    service_running_ = service_running;
    paused_ = paused;
    menu_adapter_.set_state(service_running, paused);
    emit stateChanged();
    emit NewIcon();
    emit NewStatus(status());
}

void StatusNotifierItem::Activate(int, int) {
    emit openSettingsRequested();
}

void StatusNotifierItem::SecondaryActivate(int, int) {
    emit togglePauseRequested();
}

void StatusNotifierItem::ContextMenu(int, int) {
    emit openSettingsRequested();
}

}  // namespace asg
