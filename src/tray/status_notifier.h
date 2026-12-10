#pragma once

#include <QDBusArgument>
#include <QDBusObjectPath>
#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

namespace asg {

struct DBusMenuItem {
    int id = 0;
    QVariantMap properties;
    QVariantList children;
};

class DBusMenuAdapter : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.canonical.dbusmenu")
    Q_PROPERTY(uint Version READ version CONSTANT)
    Q_PROPERTY(QString Status READ status CONSTANT)

public:
    explicit DBusMenuAdapter(QObject* parent = nullptr);

    uint version() const { return 3; }
    QString status() const { return QStringLiteral("normal"); }

    void set_state(bool service_running, bool paused);

public slots:
    Q_SCRIPTABLE uint GetLayout(int parentId, int recursionDepth, const QStringList& propertyNames,
                                DBusMenuItem& layout);
    Q_SCRIPTABLE void Event(int id, const QString& eventId, const QDBusVariant& data, uint timestamp);
    Q_SCRIPTABLE bool AboutToShow(int id);

signals:
    Q_SCRIPTABLE void LayoutUpdated(uint revision, int parent);
    void actionTriggered(int id);

private:
    bool service_running_ = false;
    bool paused_ = false;
    uint revision_ = 1;
};

class StatusNotifierItem : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.StatusNotifierItem")
    Q_PROPERTY(QString Category READ category CONSTANT)
    Q_PROPERTY(QString Id READ id CONSTANT)
    Q_PROPERTY(QString Title READ title CONSTANT)
    Q_PROPERTY(QString Status READ status NOTIFY stateChanged)
    Q_PROPERTY(QString IconName READ iconName NOTIFY stateChanged)
    Q_PROPERTY(QDBusObjectPath Menu READ menu CONSTANT)
    Q_PROPERTY(bool ItemIsMenu READ itemIsMenu CONSTANT)

public:
    explicit StatusNotifierItem(QObject* parent = nullptr);

    bool register_with_watcher();
    void update_state(bool service_running, bool paused);

    QString category() const { return QStringLiteral("SystemServices"); }
    QString id() const { return QStringLiteral("asus-smart-gesture"); }
    QString title() const { return QStringLiteral("ASUS Smart Gesture"); }
    QString status() const { return QStringLiteral("Active"); }
    QString iconName() const {
        if (!service_running_ || paused_) return QStringLiteral("input-touchpad-off");
        return QStringLiteral("input-touchpad");
    }
    QDBusObjectPath menu() const { return QDBusObjectPath(QStringLiteral("/MenuBar")); }
    bool itemIsMenu() const { return false; }

public slots:
    Q_SCRIPTABLE void Activate(int x, int y);
    Q_SCRIPTABLE void SecondaryActivate(int x, int y);
    Q_SCRIPTABLE void ContextMenu(int x, int y);

signals:
    Q_SCRIPTABLE void NewIcon();
    Q_SCRIPTABLE void NewStatus(const QString& status);
    void stateChanged();

    void openSettingsRequested();
    void togglePauseRequested();
    void restartServiceRequested();
    void openDiagnosticsRequested();
    void quitRequested();

private:
    DBusMenuAdapter menu_adapter_;
    bool service_running_ = false;
    bool paused_ = false;
};

}  // namespace asg

Q_DECLARE_METATYPE(asg::DBusMenuItem)
