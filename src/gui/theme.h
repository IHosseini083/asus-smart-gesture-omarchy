#pragma once

#include <QColor>
#include <QFileSystemWatcher>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantMap>

class QLocalSocket;

namespace asg {

class OmarchyTheme : public QObject {
    Q_OBJECT

    Q_PROPERTY(QColor background READ background NOTIFY changed)
    Q_PROPERTY(QColor darkBackground READ darkBackground NOTIFY changed)
    Q_PROPERTY(QColor darkerBackground READ darkerBackground NOTIFY changed)
    Q_PROPERTY(QColor surface READ surface NOTIFY changed)
    Q_PROPERTY(QColor surfaceElevated READ surfaceElevated NOTIFY changed)
    Q_PROPERTY(QColor foreground READ foreground NOTIFY changed)
    Q_PROPERTY(QColor muted READ muted NOTIFY changed)
    Q_PROPERTY(QColor accent READ accent NOTIFY changed)
    Q_PROPERTY(QColor accentForeground READ accentForeground NOTIFY changed)
    Q_PROPERTY(QColor selection READ selection NOTIFY changed)
    Q_PROPERTY(QColor border READ border NOTIFY changed)
    Q_PROPERTY(QColor success READ success NOTIFY changed)
    Q_PROPERTY(QColor warning READ warning NOTIFY changed)
    Q_PROPERTY(QColor danger READ danger NOTIFY changed)
    Q_PROPERTY(QColor cyan READ cyan NOTIFY changed)
    Q_PROPERTY(QColor blue READ blue NOTIFY changed)
    Q_PROPERTY(bool light READ light NOTIFY changed)
    Q_PROPERTY(int radius READ radius NOTIFY changed)
    Q_PROPERTY(int textSize READ textSize NOTIFY changed)
    Q_PROPERTY(QVariantMap colors READ colors NOTIFY changed)

public:
    explicit OmarchyTheme(const QString& colors_path = {}, QObject* parent = nullptr);

    QColor background() const { return background_; }
    QColor darkBackground() const { return dark_background_; }
    QColor darkerBackground() const { return darker_background_; }
    QColor surface() const { return surface_; }
    QColor surfaceElevated() const { return surface_elevated_; }
    QColor foreground() const { return foreground_; }
    QColor muted() const { return muted_; }
    QColor accent() const { return accent_; }
    QColor accentForeground() const { return accent_foreground_; }
    QColor selection() const { return selection_; }
    QColor border() const { return border_; }
    QColor success() const { return success_; }
    QColor warning() const { return warning_; }
    QColor danger() const { return danger_; }
    QColor cyan() const { return cyan_; }
    QColor blue() const { return blue_; }
    bool light() const { return light_; }
    int radius() const { return radius_; }
    int textSize() const { return text_size_; }
    QVariantMap colors() const { return colors_; }

    Q_INVOKABLE void reload();

signals:
    void changed();

private:
    void arm_watcher();
    void connect_hyprland_events();
    void read_shell_font_size();
    QString resolve_colors_path() const;
    QString resolve_user_shell_toml() const;

    QString explicit_path_;
    QFileSystemWatcher watcher_;
    QLocalSocket* hypr_events_ = nullptr;
    QByteArray hypr_buf_;
    QTimer hypr_reconnect_;

    QColor background_{"#1c1c1e"};
    QColor dark_background_{"#161618"};
    QColor darker_background_{"#0e0e10"};
    QColor surface_{"#242426"};
    QColor surface_elevated_{"#2c2c2e"};
    QColor foreground_{"#f5f5f7"};
    QColor muted_{"#98989d"};
    QColor accent_{"#ff9f0a"};
    QColor accent_foreground_{"#111111"};
    QColor selection_{"#3a3a3c"};
    QColor border_{"#3a3a3c"};
    QColor success_{"#30d158"};
    QColor warning_{"#ffc27a"};
    QColor danger_{"#ff5f4a"};
    QColor cyan_{"#a6dcef"};
    QColor blue_{"#8fb8de"};
    bool light_ = false;
    int radius_ = 8;
    int text_size_ = 12;
    QVariantMap colors_;
};

}  // namespace asg
