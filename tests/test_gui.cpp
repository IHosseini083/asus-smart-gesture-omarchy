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
    }

    void mainWindowLoadsWithoutWarningsAndPersistsSettings() {
        Q_INIT_RESOURCE(resources);
        QQuickStyle::setStyle(QStringLiteral("Material"));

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
