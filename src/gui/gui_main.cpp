#include "core/version.h"
#include "gui/settings_backend.h"
#include "gui/theme.h"
#include "osd/wayland_osd.h"
#include "tray/status_notifier.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>

#include <cstdlib>

int main(int argc, char* argv[]) {
    Q_INIT_RESOURCE(resources);
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("asus-smart-gesture"));
    QGuiApplication::setApplicationVersion(QString::fromUtf8(asg::kAppVersion.data(),
                                                             static_cast<qsizetype>(asg::kAppVersion.size())));
    QGuiApplication::setDesktopFileName(QStringLiteral("asus-smart-gesture"));
    app.setWindowIcon(QIcon(QStringLiteral(":/asus-smart-gesture.svg")));
    QQuickStyle::setStyle(QStringLiteral("Material"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("ASUS Smart Gesture Settings, Tray, and Wayland OSD"));
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption tray_opt(QStringLiteral("tray"), QStringLiteral("Start minimized in the system tray"));
    QCommandLineOption tab_opt(QStringLiteral("tab"), QStringLiteral("Initial tab index (0-3)"), QStringLiteral("index"), QStringLiteral("0"));
    QCommandLineOption width_opt(QStringLiteral("width"), QStringLiteral("Initial window width"), QStringLiteral("px"), QStringLiteral("0"));
    QCommandLineOption height_opt(QStringLiteral("height"), QStringLiteral("Initial window height"), QStringLiteral("px"), QStringLiteral("0"));
    QCommandLineOption collapsed_opt(QStringLiteral("collapsed"), QStringLiteral("Start with collapsed sidebar rail"));
    QCommandLineOption theme_opt(QStringLiteral("theme-file"), QStringLiteral("Override colors.toml path"), QStringLiteral("path"), QStringLiteral(""));
    QCommandLineOption osd_only_opt(QStringLiteral("osd-only"), QStringLiteral("Show a single Wayland OSD and exit"));
    QCommandLineOption osd_icon_opt(QStringLiteral("osd-icon"), QStringLiteral("OSD icon key"), QStringLiteral("icon"), QStringLiteral("volume-high"));
    QCommandLineOption osd_msg_opt(QStringLiteral("osd-message"), QStringLiteral("OSD message"), QStringLiteral("message"), QStringLiteral(""));
    QCommandLineOption osd_prog_opt(QStringLiteral("osd-progress"), QStringLiteral("OSD progress 0-100 or -1"), QStringLiteral("progress"), QStringLiteral("-1"));
    QCommandLineOption osd_pos_opt(QStringLiteral("osd-position"), QStringLiteral("OSD position"), QStringLiteral("pos"), QStringLiteral("bottom-center"));
    QCommandLineOption osd_scale_opt(QStringLiteral("osd-scale"), QStringLiteral("OSD scale"), QStringLiteral("scale"), QStringLiteral("1.0"));
    QCommandLineOption osd_dur_opt(QStringLiteral("osd-duration"), QStringLiteral("OSD duration ms"), QStringLiteral("ms"), QStringLiteral("1200"));
    parser.addOptions({tray_opt, tab_opt, width_opt, height_opt, collapsed_opt, theme_opt, osd_only_opt, osd_icon_opt, osd_msg_opt, osd_prog_opt, osd_pos_opt, osd_scale_opt, osd_dur_opt});
    parser.process(app);

    asg::OmarchyTheme theme(parser.value(theme_opt));

    // One-shot LayerShellQt OSD mode
    if (parser.isSet(osd_only_opt)) {
        asg::WaylandOsdController osd(&theme);
        QObject::connect(&osd, &asg::WaylandOsdController::dismissed, &app, &QCoreApplication::quit);
        osd.Show(parser.value(osd_icon_opt),
                 parser.value(osd_msg_opt),
                 parser.value(osd_prog_opt).toInt(),
                 parser.value(osd_pos_opt),
                 parser.value(osd_scale_opt).toDouble(),
                 parser.value(osd_dur_opt).toInt());
        return app.exec();
    }

    asg::SettingsBackend backend;
    asg::WaylandOsdController osd(&theme);
    osd.register_dbus();

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("backend"), &backend);
    engine.rootContext()->setContextProperty(QStringLiteral("theme"), &theme);
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));

    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    auto* main_window = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
    if (!main_window) return 1;
    if (parser.isSet(tab_opt)) {
        main_window->setProperty("currentTab", parser.value(tab_opt).toInt());
    }
    if (const int w = parser.value(width_opt).toInt(); w > 0) {
        main_window->setWidth(w);
    }
    if (const int h = parser.value(height_opt).toInt(); h > 0) {
        main_window->setHeight(h);
    }
    if (parser.isSet(collapsed_opt)) {
        main_window->setProperty("sidebarCollapsed", true);
    }

    // Optional native Wayland StatusNotifierItem system tray
    asg::StatusNotifierItem tray;
    if (parser.isSet(tray_opt)) {
        app.setQuitOnLastWindowClosed(false);
        main_window->hide();
    }
    tray.register_with_watcher();
    tray.update_state(backend.daemonRunning(), backend.daemonPaused());

    QObject::connect(&backend, &asg::SettingsBackend::telemetryChanged, &tray, [&]() {
        tray.update_state(backend.daemonRunning(), backend.daemonPaused());
    });
    QObject::connect(&tray, &asg::StatusNotifierItem::openSettingsRequested, main_window, [&]() {
        main_window->show();
        main_window->raise();
        main_window->requestActivate();
    });
    QObject::connect(&tray, &asg::StatusNotifierItem::openDiagnosticsRequested, main_window, [&]() {
        main_window->setProperty("currentTab", 3);
        main_window->show();
        main_window->raise();
        main_window->requestActivate();
    });
    QObject::connect(&tray, &asg::StatusNotifierItem::togglePauseRequested, &backend, &asg::SettingsBackend::togglePause);
    QObject::connect(&tray, &asg::StatusNotifierItem::restartServiceRequested, &backend, &asg::SettingsBackend::restartService);
    QObject::connect(&tray, &asg::StatusNotifierItem::quitRequested, &app, &QCoreApplication::quit);

    // Offscreen screenshot harness support (compatible with omarchy agent look app)
    if (const char* shot = std::getenv("OMARCHY_LOOK_SCREENSHOT"); shot && *shot) {
        const QString shot_path = QString::fromUtf8(shot);
        QTimer::singleShot(350, main_window, [main_window, shot_path, &app]() {
            const QImage img = main_window->grabWindow();
            img.save(shot_path);
            app.quit();
        });
    }

    return app.exec();
}
