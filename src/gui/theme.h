#pragma once

#include <QColor>
#include <QFileSystemWatcher>
#include <QObject>
#include <QString>

namespace asg {

class OmarchyTheme : public QObject {
    Q_OBJECT

    Q_PROPERTY(QColor background READ background NOTIFY changed)
    Q_PROPERTY(QColor surface READ surface NOTIFY changed)
    Q_PROPERTY(QColor surfaceElevated READ surfaceElevated NOTIFY changed)
    Q_PROPERTY(QColor foreground READ foreground NOTIFY changed)
    Q_PROPERTY(QColor muted READ muted NOTIFY changed)
    Q_PROPERTY(QColor accent READ accent NOTIFY changed)
    Q_PROPERTY(QColor accentForeground READ accentForeground NOTIFY changed)
    Q_PROPERTY(QColor border READ border NOTIFY changed)
    Q_PROPERTY(QColor success READ success NOTIFY changed)
    Q_PROPERTY(QColor warning READ warning NOTIFY changed)
    Q_PROPERTY(QColor danger READ danger NOTIFY changed)
    Q_PROPERTY(bool light READ light NOTIFY changed)
    Q_PROPERTY(int radius READ radius NOTIFY changed)

public:
    explicit OmarchyTheme(const QString& colors_path = {}, QObject* parent = nullptr);

    QColor background() const { return background_; }
    QColor surface() const { return surface_; }
    QColor surfaceElevated() const { return surface_elevated_; }
    QColor foreground() const { return foreground_; }
    QColor muted() const { return muted_; }
    QColor accent() const { return accent_; }
    QColor accentForeground() const { return accent_foreground_; }
    QColor border() const { return border_; }
    QColor success() const { return success_; }
    QColor warning() const { return warning_; }
    QColor danger() const { return danger_; }
    bool light() const { return light_; }
    int radius() const { return radius_; }

    Q_INVOKABLE void reload();

signals:
    void changed();

private:
    void arm_watcher();
    QString resolve_colors_path() const;

    QString explicit_path_;
    QFileSystemWatcher watcher_;

    QColor background_{"#1c1c1e"};
    QColor surface_{"#242426"};
    QColor surface_elevated_{"#2c2c2e"};
    QColor foreground_{"#f5f5f7"};
    QColor muted_{"#98989d"};
    QColor accent_{"#ff9f0a"};
    QColor accent_foreground_{"#111111"};
    QColor border_{"#3a3a3c"};
    QColor success_{"#30d158"};
    QColor warning_{"#ffd60a"};
    QColor danger_{"#ff5f4a"};
    bool light_ = false;
    int radius_ = 8;
};

}  // namespace asg
