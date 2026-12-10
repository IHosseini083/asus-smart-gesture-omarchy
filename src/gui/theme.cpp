#include "gui/theme.h"

#include "actions/hyprland_controller.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocalSocket>
#include <QRegularExpression>
#include <QTextStream>

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace asg {

namespace {

double relative_luminance(const QColor& c) {
    auto lin = [](double v) {
        return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * lin(c.redF()) + 0.7152 * lin(c.greenF()) + 0.0722 * lin(c.blueF());
}

}  // namespace

OmarchyTheme::OmarchyTheme(const QString& colors_path, QObject* parent)
    : QObject(parent), explicit_path_(colors_path) {
    connect(&watcher_, &QFileSystemWatcher::fileChanged, this, [this]() {
        reload();
        arm_watcher();
    });
    connect(&watcher_, &QFileSystemWatcher::directoryChanged, this, [this]() {
        reload();
        arm_watcher();
    });

    reload();
    arm_watcher();

    // React live to Hyprland config reloads (window rounding, etc.) without polling.
    if (explicit_path_.isEmpty()) {
        hypr_events_ = new QLocalSocket(this);
        connect(hypr_events_, &QLocalSocket::readyRead, this, [this]() {
            hypr_buf_.append(hypr_events_->readAll());
            qsizetype nl = -1;
            bool reloaded = false;
            while ((nl = hypr_buf_.indexOf('\n')) >= 0) {
                const QByteArray line = hypr_buf_.left(nl);
                hypr_buf_.remove(0, nl + 1);
                if (line.startsWith("configreloaded>>")) {
                    reloaded = true;
                }
            }
            if (reloaded) {
                reload();
            }
        });
        connect(hypr_events_, &QLocalSocket::disconnected, this, [this]() {
            hypr_reconnect_.start();
        });
        hypr_reconnect_.setSingleShot(true);
        hypr_reconnect_.setInterval(3000);
        connect(&hypr_reconnect_, &QTimer::timeout, this, &OmarchyTheme::connect_hyprland_events);
        connect_hyprland_events();
    }
}

void OmarchyTheme::connect_hyprland_events() {
    if (!hypr_events_) return;
    const char* sig = std::getenv("HYPRLAND_INSTANCE_SIGNATURE");
    const char* runtime = std::getenv("XDG_RUNTIME_DIR");
    if (!sig || !*sig || !runtime || !*runtime) return;

    const QString path = QString::fromUtf8(runtime) + QStringLiteral("/hypr/") +
                         QString::fromUtf8(sig) + QStringLiteral("/.socket2.sock");
    if (QFileInfo::exists(path)) {
        hypr_events_->connectToServer(path);
    }
}

QString OmarchyTheme::resolve_colors_path() const {
    if (!explicit_path_.isEmpty()) return explicit_path_;

    const QString home = QDir::homePath();
    const QString state_path = home + QStringLiteral("/.local/state/omarchy/current/theme/colors.toml");
    if (QFileInfo::exists(state_path)) return state_path;

    const QString config_path = home + QStringLiteral("/.config/omarchy/current/theme/colors.toml");
    if (QFileInfo::exists(config_path)) return config_path;

    return state_path;
}

QString OmarchyTheme::resolve_user_shell_toml() const {
    return QDir::homePath() + QStringLiteral("/.config/omarchy/shell.toml");
}

void OmarchyTheme::arm_watcher() {
    if (!watcher_.files().isEmpty()) watcher_.removePaths(watcher_.files());
    if (!watcher_.directories().isEmpty()) watcher_.removePaths(watcher_.directories());

    auto watch_target = [this](const QString& target) {
        QFileInfo fi(target);
        if (fi.exists()) {
            watcher_.addPath(target);
        }
        QDir dir = fi.dir();
        while (!dir.exists() && dir.cdUp()) {
        }
        if (dir.exists()) {
            watcher_.addPath(dir.absolutePath());
        }
    };

    watch_target(resolve_colors_path());
    if (explicit_path_.isEmpty()) {
        watch_target(resolve_user_shell_toml());
    }
}

void OmarchyTheme::read_shell_font_size() {
    text_size_ = 12;
    if (!explicit_path_.isEmpty()) return;

    QFile file(resolve_user_shell_toml());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;

    QTextStream in(&file);
    bool in_font = false;
    static const QRegularExpression re(R"(^\s*base-size\s*=\s*([0-9]+))");
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.startsWith('[')) {
            in_font = (line == QStringLiteral("[font]"));
            continue;
        }
        if (in_font) {
            const auto m = re.match(line);
            if (m.hasMatch()) {
                text_size_ = std::clamp(m.captured(1).toInt(), 10, 18);
                break;
            }
        }
    }
}

void OmarchyTheme::reload() {
    // Defaults (Omarchy warm dark fallback)
    background_ = QColor("#1c1c1e");
    dark_background_ = QColor("#161618");
    darker_background_ = QColor("#0e0e10");
    surface_ = QColor("#242426");
    surface_elevated_ = QColor("#2c2c2e");
    foreground_ = QColor("#f5f5f7");
    muted_ = QColor("#98989d");
    accent_ = QColor("#ff9f0a");
    selection_ = QColor("#3a3a3c");
    border_ = QColor("#3a3a3c");
    success_ = QColor("#30d158");
    warning_ = QColor("#ffc27a");
    danger_ = QColor("#ff5f4a");
    cyan_ = QColor("#a6dcef");
    blue_ = QColor("#8fb8de");
    light_ = false;
    colors_.clear();

    QString mode_val;
    QColor lighter_bg;
    QColor dark_bg;
    QColor darker_bg;
    QColor muted_col;
    QColor selection_col;
    QColor green_col;
    QColor yellow_col;
    QColor red_col;
    QColor cyan_col;
    QColor blue_col;

    QFile file(resolve_colors_path());
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        static const QRegularExpression kv_re(
            R"(^\s*([a-zA-Z0-9_]+)\s*=\s*["']?([^"'\n#]+|#[0-9a-fA-F]{6,8})["']?)");
        while (!in.atEnd()) {
            const QString line = in.readLine().trimmed();
            if (line.isEmpty() || line.startsWith('#')) continue;
            const auto m = kv_re.match(line);
            if (!m.hasMatch()) continue;
            const QString key = m.captured(1).trimmed();
            const QString val = m.captured(2).trimmed();

            if (key == QStringLiteral("mode")) {
                mode_val = val.toLower();
                continue;
            }
            const QColor c(val);
            if (!c.isValid()) continue;
            colors_[key] = c;

            if (key == QStringLiteral("background")) background_ = c;
            else if (key == QStringLiteral("dark_background")) dark_bg = c;
            else if (key == QStringLiteral("darker_background")) darker_bg = c;
            else if (key == QStringLiteral("lighter_background")) lighter_bg = c;
            else if (key == QStringLiteral("foreground")) foreground_ = c;
            else if (key == QStringLiteral("muted") || key == QStringLiteral("dark_foreground")) muted_col = c;
            else if (key == QStringLiteral("accent")) accent_ = c;
            else if (key == QStringLiteral("selection")) selection_col = c;
            else if (key == QStringLiteral("green")) green_col = c;
            else if (key == QStringLiteral("yellow")) yellow_col = c;
            else if (key == QStringLiteral("red")) red_col = c;
            else if (key == QStringLiteral("cyan")) cyan_col = c;
            else if (key == QStringLiteral("blue")) blue_col = c;
        }
    }

    if (mode_val == QStringLiteral("light")) {
        light_ = true;
    } else if (mode_val == QStringLiteral("dark")) {
        light_ = false;
    } else {
        light_ = relative_luminance(background_) > 0.45;
    }

    dark_background_ = dark_bg.isValid() ? dark_bg : (light_ ? background_.darker(106) : background_.darker(115));
    darker_background_ = darker_bg.isValid() ? darker_bg : (light_ ? background_.darker(110) : background_.darker(135));

    if (lighter_bg.isValid()) {
        surface_ = light_ ? background_.lighter(103) : lighter_bg;
        surface_elevated_ = light_ ? QColor("#ffffff") : lighter_bg.lighter(115);
    } else {
        surface_ = light_ ? QColor("#ffffff") : background_.lighter(118);
        surface_elevated_ = light_ ? QColor("#ffffff") : background_.lighter(132);
    }

    if (muted_col.isValid()) {
        muted_ = muted_col;
    } else if (light_) {
        // Blend foreground toward background while keeping strong AA legibility on light surfaces.
        muted_ = QColor::fromRgbF(
            foreground_.redF() * 0.72f + background_.redF() * 0.28f,
            foreground_.greenF() * 0.72f + background_.greenF() * 0.28f,
            foreground_.blueF() * 0.72f + background_.blueF() * 0.28f);
    }

    selection_ = selection_col.isValid() ? selection_col : (light_ ? background_.darker(116) : background_.lighter(145));
    border_ = selection_;

    auto ensure_readable = [this](QColor c) {
        if (light_ && relative_luminance(c) > 0.34) {
            return c.darker(155);
        }
        return c;
    };

    if (green_col.isValid() && green_col != accent_) success_ = ensure_readable(green_col);
    else if (light_) success_ = QColor("#1f883d");
    if (yellow_col.isValid()) warning_ = ensure_readable(yellow_col);
    else if (light_) warning_ = QColor("#b05f00");
    if (red_col.isValid()) danger_ = ensure_readable(red_col);
    else if (light_) danger_ = QColor("#cf222e");
    if (cyan_col.isValid()) cyan_ = ensure_readable(cyan_col);
    else if (light_) cyan_ = QColor("#0969da");
    if (blue_col.isValid()) blue_ = ensure_readable(blue_col);
    else if (light_) blue_ = QColor("#2563eb");

    accent_foreground_ = relative_luminance(accent_) > 0.35 ? QColor("#111111") : QColor("#ffffff");

    read_shell_font_size();

    HyprlandController hypr;
    if (explicit_path_.isEmpty() && hypr.is_available()) {
        radius_ = std::clamp(hypr.window_rounding(), 0, 16);
    } else {
        radius_ = 6;
    }

    emit changed();
}

}  // namespace asg
