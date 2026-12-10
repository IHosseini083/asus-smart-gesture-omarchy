#include "gui/settings_backend.h"
#include "gui/theme.h"

#include <QDir>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QtTest/QtTest>

#include <fstream>

class GuiTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() {
        Q_INIT_RESOURCE(resources);
        QQuickStyle::setStyle(QStringLiteral("Material"));
    }

    void themeReadsLightAndDarkColors() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("colors.toml"));

        {
            std::ofstream ofs(path.toStdString());
            ofs << "mode = \"light\"\n"
                << "background = \"#eff1f5\"\n"
                << "foreground = \"#4c4f69\"\n"
                << "accent = \"#1e66f5\"\n";
        }

        asg::OmarchyTheme theme(path);
        QVERIFY(theme.light());
        QCOMPARE(theme.background(), QColor("#eff1f5"));
        QCOMPARE(theme.accent(), QColor("#1e66f5"));
        // Light theme fallback muted text must stay darker than light background
        QVERIFY(theme.muted().lightness() < 150);
    }

    void updateCheckerSemverAndUrlValidation() {
        QVERIFY(asg::is_newer_version(QStringLiteral("0.2.1"), QStringLiteral("0.2.0")));
        QVERIFY(asg::is_newer_version(QStringLiteral("v0.10.0"), QStringLiteral("0.2.9")));
        QVERIFY(asg::is_newer_version(QStringLiteral("1.0.0"), QStringLiteral("0.9.9")));
        QVERIFY(asg::is_newer_version(QStringLiteral("0.2.0"), QStringLiteral("0.2.0-rc1")));
        QVERIFY(!asg::is_newer_version(QStringLiteral("0.2.0"), QStringLiteral("0.2.0")));
        QVERIFY(!asg::is_newer_version(QStringLiteral("0.1.9"), QStringLiteral("0.2.0")));
        QVERIFY(!asg::is_newer_version(QStringLiteral("0.2.0-beta1"), QStringLiteral("0.2.0")));
        QVERIFY(!asg::is_newer_version(QStringLiteral("not-a-version"), QStringLiteral("0.2.0")));

        // Valid newer release with trusted GitHub URL
        const QByteArray valid_json =
            "{\"tag_name\":\"v0.3.0\","
            "\"html_url\":\"https://github.com/IHosseini083/asus-smart-gesture-omarchy/releases/tag/v0.3.0\"}";
        const auto ok_res = asg::parse_github_release_json(valid_json, QStringLiteral("0.2.0"));
        QVERIFY(ok_res.valid);
        QVERIFY(ok_res.update_available);
        QCOMPARE(ok_res.latest_version, QStringLiteral("0.3.0"));
        QCOMPARE(ok_res.release_url,
                 QStringLiteral("https://github.com/IHosseini083/asus-smart-gesture-omarchy/releases/tag/v0.3.0"));

        // Untrusted off-host or non-https html_url must fall back to canonical releases page
        const QByteArray untrusted_json =
            "{\"tag_name\":\"v0.3.0\",\"html_url\":\"https://evil.example.com/phish\"}";
        const auto safe_res = asg::parse_github_release_json(untrusted_json, QStringLiteral("0.2.0"));
        QVERIFY(safe_res.valid);
        QCOMPARE(safe_res.release_url,
                 QStringLiteral("https://github.com/IHosseini083/asus-smart-gesture-omarchy/releases"));

        // Up-to-date release with javascript: scheme rejected
        const QByteArray same_json =
            "{\"tag_name\":\"v0.2.0\",\"html_url\":\"javascript:alert(1)\"}";
        const auto same_res = asg::parse_github_release_json(same_json, QStringLiteral("0.2.0"));
        QVERIFY(same_res.valid);
        QVERIFY(!same_res.update_available);
        QCOMPARE(same_res.release_url,
                 QStringLiteral("https://github.com/IHosseini083/asus-smart-gesture-omarchy/releases"));

        // Malformed & oversized payloads rejected
        QVERIFY(!asg::parse_github_release_json("not json", QStringLiteral("0.2.0")).valid);
        QVERIFY(!asg::parse_github_release_json("{}", QStringLiteral("0.2.0")).valid);
        QVERIFY(!asg::parse_github_release_json(QByteArray(300 * 1024, 'a'), QStringLiteral("0.2.0")).valid);
    }

    void responsiveLayoutAdaptsAcrossTiledSizes() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const std::filesystem::path cfg_path = dir.filePath(QStringLiteral("config.toml")).toStdString();

        asg::OmarchyTheme theme(dir.filePath(QStringLiteral("missing.toml")));
        asg::SettingsBackend backend(cfg_path, /*connect_ipc=*/false);

        QList<QQmlError> warnings;
        QQmlApplicationEngine engine;
        QObject::connect(&engine, &QQmlApplicationEngine::warnings, &engine,
                         [&warnings](const QList<QQmlError>& list) { warnings.append(list); });

        engine.rootContext()->setContextProperty(QStringLiteral("backend"), &backend);
        engine.rootContext()->setContextProperty(QStringLiteral("theme"), &theme);
        engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));

        QVERIFY(!engine.rootObjects().isEmpty());
        auto* win = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        QVERIFY(win != nullptr);
        QVERIFY(win->minimumWidth() <= 460);

        const int widths[] = {440, 620, 780, 1020};
        for (int w : widths) {
            win->resize(w, 680);
            QCoreApplication::processEvents();
            QCOMPARE(win->property("compactShell").toBool(), w < 780);
            for (int tab = 0; tab < 4; ++tab) {
                win->setProperty("currentTab", tab);
                QCoreApplication::processEvents();
            }
        }

        // Verify collapsible sidebar on wide desktop widths
        win->resize(1020, 680);
        win->setProperty("sidebarCollapsed", true);
        QCoreApplication::processEvents();
        QVERIFY(win->property("sidebarCollapsed").toBool());
        win->setProperty("sidebarCollapsed", false);
        QCoreApplication::processEvents();

        if (!warnings.isEmpty()) {
            for (const auto& w : warnings) {
                qWarning() << "QML warning:" << w.toString();
            }
        }
        QVERIFY2(warnings.isEmpty(), "QML warnings detected across responsive breakpoints");
    }

    void mainWindowLoadsWithoutWarningsAndPersistsSettings() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const std::filesystem::path cfg_path = dir.filePath(QStringLiteral("config.toml")).toStdString();

        asg::OmarchyTheme theme(dir.filePath(QStringLiteral("missing.toml")));
        asg::SettingsBackend backend(cfg_path, /*connect_ipc=*/false);

        QList<QQmlError> warnings;
        QQmlApplicationEngine engine;
        QObject::connect(&engine, &QQmlApplicationEngine::warnings, &engine,
                         [&warnings](const QList<QQmlError>& list) { warnings.append(list); });

        engine.rootContext()->setContextProperty(QStringLiteral("backend"), &backend);
        engine.rootContext()->setContextProperty(QStringLiteral("theme"), &theme);
        engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));

        QVERIFY2(!engine.rootObjects().isEmpty(), "Main.qml failed to load");
        auto* win = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        QVERIFY(win != nullptr);

        // Exercise tab switching across all 4 pages
        for (int tab = 0; tab < 4; ++tab) {
            win->setProperty("currentTab", tab);
            QCoreApplication::processEvents();
        }

        // Exercise presets, per-edge reset, factory reset, undo, and app rules
        backend.applyPreset(QStringLiteral("comfort"));
        QVERIFY(std::abs(backend.leftZoneWidth() - 0.12) < 1e-4);
        QVERIFY(backend.canUndoReset());

        backend.setLeftZoneWidth(0.19);
        backend.resetEdge(QStringLiteral("left"));
        QVERIFY(std::abs(backend.leftZoneWidth() - 0.09) < 1e-4);

        backend.addAppRule(QStringLiteral("firefox"), QStringLiteral("top"),
                           QStringLiteral("workspace_next"), QStringLiteral("workspace_prev"),
                           QStringLiteral("none"));
        QCOMPARE(backend.appRules().size(), 1);
        backend.updateAppRule(0, QStringLiteral("firefox"), QStringLiteral("top"),
                              QStringLiteral("shortcut:CTRL,Tab"), QStringLiteral("shortcut:CTRL SHIFT,Tab"),
                              QStringLiteral("media_play_pause"));
        QCOMPARE(backend.appRules().first().toMap().value("actionIncrease").toString(),
                 QStringLiteral("shortcut:CTRL,Tab"));
        QCOMPARE(backend.actionDisplayName(QStringLiteral("shortcut:CTRL,Tab")),
                 QStringLiteral("Keys: CTRL + Tab"));
        backend.removeAppRule(0);
        QCOMPARE(backend.appRules().size(), 0);
        backend.applyAppRuleTemplate(QStringLiteral("spotify_media"));
        QCOMPARE(backend.appRules().size(), 1);
        backend.removeAppRule(0);
        QCOMPARE(backend.appRules().size(), 0);

        backend.setVolumeStep(7);
        backend.resetDefaults();
        QCOMPARE(backend.volumeStep(), 3);
        backend.undoLastReset();
        QCOMPARE(backend.volumeStep(), 7);

        // Exercise guided calibration wizard
        backend.startCalibrationWizard();
        QCOMPARE(backend.calibratingEdge(), QStringLiteral("left"));
        QVERIFY(backend.wizardActive());
        backend.advanceWizardStep(false);
        QCOMPARE(backend.calibratingEdge(), QStringLiteral("right"));
        backend.finishCalibration(false);
        QCOMPARE(backend.calibratingEdge(), QStringLiteral(""));

        backend.setVolumeStep(7);
        backend.setLeftZoneWidth(0.11);
        backend.saveNow();

        const auto reloaded = asg::load_config(cfg_path);
        QVERIFY(reloaded.ok());
        QCOMPARE(reloaded.config.volume.step_percent, 7);
        QVERIFY(std::abs(reloaded.config.left.zone_width - 0.11) < 1e-4);

        // Fail if any QML runtime warning occurred
        if (!warnings.isEmpty()) {
            for (const auto& w : warnings) {
                qWarning() << "QML warning:" << w.toString();
            }
        }
        QVERIFY2(warnings.isEmpty(), "QML warnings detected while loading Main.qml");
    }
};

QTEST_MAIN(GuiTest)
#include "test_gui.moc"
