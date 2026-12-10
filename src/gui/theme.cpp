#include "gui/theme.h"

#include "actions/hyprland_controller.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTextStream>

#include <algorithm>
#include <cmath>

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
}

QString OmarchyTheme::resolve_colors_path() const {
    if (!explicit_path_.isEmpty()) return explicit_path_;

    const QString home = QDir::homePath();
    const QString state_path = home + "/.local/state/omarchy/current/theme/colors.toml";
    if (QFileInfo::exists(state_path)) return state_path;

    const QString config_path = home + "/.config/omarchy/current/theme/colors.toml";
    if (QFileInfo::exists(config_path)) return config_path;

    return state_path;
}

void OmarchyTheme::arm_watcher() {
    if (!watcher_.files().isEmpty()) watcher_.removePaths(watcher_.files());
    if (!watcher_.directories().isEmpty()) watcher_.removePaths(watcher_.directories());

    const QString target = resolve_colors_path();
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
}

void OmarchyTheme::reload() {
    // Defaults (Omarchy warm dark palette)
    background_ = QColor("#1c1c1e");
    surface_ = QColor("#242426");
    surface_elevated_ = QColor("#2c2c2e");
    foreground_ = QColor("#f5f5f7");
    muted_ = QColor("#98989d");
    accent_ = QColor("#ff9f0a");
    border_ = QColor("#3a3a3c");
    success_ = QColor("#30d158");
    warning_ = QColor("#ffd60a");
    danger_ = QColor("#ff5f4a");
    light_ = false;

    QString mode_val;
    QColor lighter_bg;
    QColor darker_bg;
    QColor selection_col;
    QColor green_col;
    QColor yellow_col;
    QColor red_col;

    QFile file(resolve_colors_path());
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        static const QRegularExpression kv_re(R"(^\s*([a-zA-Z0-9_]+)\s*=\s*["']?([^"'\n#]+|#[0-9a-fA-F]{6,8})["']?)");
        while (!in.atEnd()) {
            const QString line = in.readLine().trimmed();
            if (line.isEmpty() || line.startsWith('#')) continue;
            const auto m = kv_re.match(line);
            if (!m.hasMatch()) continue;
            const QString key = m.captured(1).trimmed();
            const QString val = m.captured(2).trimmed();

            if (key == "mode") {
                mode_val = val.toLower();
                continue;
            }
            const QColor c(val);
            if (!c.isValid()) continue;

            if (key == "background") background_ = c;
            else if (key == "lighter_background") lighter_bg = c;
            else if (key == "darker_background") darker_bg = c;
            else if (key == "foreground") foreground_ = c;
            else if (key == "muted" || key == "dark_foreground") muted_ = c;
            else if (key == "accent") accent_ = c;
            else if (key == "selection") selection_col = c;
            else if (key == "green") green_col = c;
            else if (key == "yellow") yellow_col = c;
            else if (key == "red") red_col = c;
        }
    }

    if (mode_val == "light") {
        light_ = true;
    } else if (mode_val == "dark") {
        light_ = false;
    } else {
        light_ = relative_luminance(background_) > 0.45;
    }

    if (lighter_bg.isValid()) {
        surface_ = light_ ? background_.darker(104) : lighter_bg;
        surface_elevated_ = light_ ? background_.darker(108) : lighter_bg.lighter(115);
    } else {
        surface_ = light_ ? background_.darker(104) : background_.lighter(118);
        surface_elevated_ = light_ ? background_.darker(108) : background_.lighter(132);
    }

    if (selection_col.isValid()) {
        border_ = selection_col;
    } else {
        border_ = light_ ? background_.darker(120) : background_.lighter(145);
    }

    if (green_col.isValid() && green_col != accent_) success_ = green_col;
    if (yellow_col.isValid()) warning_ = yellow_col;
    if (red_col.isValid()) danger_ = red_col;

    accent_foreground_ = relative_luminance(accent_) > 0.35 ? QColor("#111111") : QColor("#ffffff");

    HyprlandController hypr;
    if (hypr.is_available()) {
        radius_ = std::clamp(hypr.window_rounding(), 0, 16);
    } else {
        radius_ = 8;
    }

    emit changed();
}

}  // namespace asg
