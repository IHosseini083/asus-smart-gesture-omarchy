#pragma once

#include "core/config.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariantList>

#include <filesystem>
#include <optional>

class QLocalSocket;
class QNetworkAccessManager;
class QNetworkReply;

namespace asg {

struct UpdateCheckResult {
    bool valid = false;
    bool update_available = false;
    QString latest_version;
    QString release_url;
    QString error;
};

bool is_newer_version(const QString& latest, const QString& current);
UpdateCheckResult parse_github_release_json(const QByteArray& payload, const QString& current_version);

class SettingsBackend : public QObject {
    Q_OBJECT

    // General & service state
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(QString repoUrl READ repoUrl CONSTANT)
    Q_PROPERTY(QString configPath READ configPath CONSTANT)
    Q_PROPERTY(bool gesturesEnabled READ gesturesEnabled WRITE setGesturesEnabled NOTIFY configChanged)
    Q_PROPERTY(QString selectedDevice READ selectedDevice WRITE setSelectedDevice NOTIFY configChanged)
    Q_PROPERTY(QString logLevel READ logLevel WRITE setLogLevel NOTIFY configChanged)
    Q_PROPERTY(bool dryRun READ dryRun WRITE setDryRun NOTIFY configChanged)
    Q_PROPERTY(bool cancelOnMultitouch READ cancelOnMultitouch WRITE setCancelOnMultitouch NOTIFY configChanged)
    Q_PROPERTY(bool cancelOnClick READ cancelOnClick WRITE setCancelOnClick NOTIFY configChanged)
    Q_PROPERTY(double cornerDeadzone READ cornerDeadzone WRITE setCornerDeadzone NOTIFY configChanged)
    Q_PROPERTY(double smoothingAlpha READ smoothingAlpha WRITE setSmoothingAlpha NOTIFY configChanged)
    Q_PROPERTY(int minGestureDurationMs READ minGestureDurationMs WRITE setMinGestureDurationMs NOTIFY configChanged)

    // Volume, brightness, media, OSD
    Q_PROPERTY(int volumeStep READ volumeStep WRITE setVolumeStep NOTIFY configChanged)
    Q_PROPERTY(int volumeMax READ volumeMax WRITE setVolumeMax NOTIFY configChanged)
    Q_PROPERTY(int brightnessStep READ brightnessStep WRITE setBrightnessStep NOTIFY configChanged)
    Q_PROPERTY(int brightnessMin READ brightnessMin WRITE setBrightnessMin NOTIFY configChanged)
    Q_PROPERTY(bool includeExternalDdc READ includeExternalDdc WRITE setIncludeExternalDdc NOTIFY configChanged)
    Q_PROPERTY(int mediaCooldownMs READ mediaCooldownMs WRITE setMediaCooldownMs NOTIFY configChanged)
    Q_PROPERTY(QString preferredPlayer READ preferredPlayer WRITE setPreferredPlayer NOTIFY configChanged)

    Q_PROPERTY(bool osdEnabled READ osdEnabled WRITE setOsdEnabled NOTIFY configChanged)
    Q_PROPERTY(QString osdBackend READ osdBackend WRITE setOsdBackend NOTIFY configChanged)
    Q_PROPERTY(QString osdPosition READ osdPosition WRITE setOsdPosition NOTIFY configChanged)
    Q_PROPERTY(double osdScale READ osdScale WRITE setOsdScale NOTIFY configChanged)
    Q_PROPERTY(int osdDurationMs READ osdDurationMs WRITE setOsdDurationMs NOTIFY configChanged)

    // Left / Right / Top / Bottom edges
    Q_PROPERTY(bool leftEnabled READ leftEnabled WRITE setLeftEnabled NOTIFY configChanged)
    Q_PROPERTY(double leftZoneWidth READ leftZoneWidth WRITE setLeftZoneWidth NOTIFY configChanged)
    Q_PROPERTY(double leftThreshold READ leftThreshold WRITE setLeftThreshold NOTIFY configChanged)
    Q_PROPERTY(double leftStepDistance READ leftStepDistance WRITE setLeftStepDistance NOTIFY configChanged)
    Q_PROPERTY(bool leftInvert READ leftInvert WRITE setLeftInvert NOTIFY configChanged)
    Q_PROPERTY(QString leftActionIncrease READ leftActionIncrease WRITE setLeftActionIncrease NOTIFY configChanged)
    Q_PROPERTY(QString leftActionDecrease READ leftActionDecrease WRITE setLeftActionDecrease NOTIFY configChanged)
    Q_PROPERTY(QString leftActionTap READ leftActionTap WRITE setLeftActionTap NOTIFY configChanged)

    Q_PROPERTY(bool rightEnabled READ rightEnabled WRITE setRightEnabled NOTIFY configChanged)
    Q_PROPERTY(double rightZoneWidth READ rightZoneWidth WRITE setRightZoneWidth NOTIFY configChanged)
    Q_PROPERTY(double rightThreshold READ rightThreshold WRITE setRightThreshold NOTIFY configChanged)
    Q_PROPERTY(double rightStepDistance READ rightStepDistance WRITE setRightStepDistance NOTIFY configChanged)
    Q_PROPERTY(bool rightInvert READ rightInvert WRITE setRightInvert NOTIFY configChanged)
    Q_PROPERTY(QString rightActionIncrease READ rightActionIncrease WRITE setRightActionIncrease NOTIFY configChanged)
    Q_PROPERTY(QString rightActionDecrease READ rightActionDecrease WRITE setRightActionDecrease NOTIFY configChanged)
    Q_PROPERTY(QString rightActionTap READ rightActionTap WRITE setRightActionTap NOTIFY configChanged)

    Q_PROPERTY(bool topEnabled READ topEnabled WRITE setTopEnabled NOTIFY configChanged)
    Q_PROPERTY(double topZoneWidth READ topZoneWidth WRITE setTopZoneWidth NOTIFY configChanged)
    Q_PROPERTY(double topThreshold READ topThreshold WRITE setTopThreshold NOTIFY configChanged)
    Q_PROPERTY(bool topInvert READ topInvert WRITE setTopInvert NOTIFY configChanged)
    Q_PROPERTY(QString topActionIncrease READ topActionIncrease WRITE setTopActionIncrease NOTIFY configChanged)
    Q_PROPERTY(QString topActionDecrease READ topActionDecrease WRITE setTopActionDecrease NOTIFY configChanged)
    Q_PROPERTY(QString topActionTap READ topActionTap WRITE setTopActionTap NOTIFY configChanged)

    Q_PROPERTY(bool bottomEnabled READ bottomEnabled WRITE setBottomEnabled NOTIFY configChanged)
    Q_PROPERTY(double bottomZoneWidth READ bottomZoneWidth WRITE setBottomZoneWidth NOTIFY configChanged)
    Q_PROPERTY(double bottomThreshold READ bottomThreshold WRITE setBottomThreshold NOTIFY configChanged)
    Q_PROPERTY(bool bottomInvert READ bottomInvert WRITE setBottomInvert NOTIFY configChanged)
    Q_PROPERTY(QString bottomActionIncrease READ bottomActionIncrease WRITE setBottomActionIncrease NOTIFY configChanged)
    Q_PROPERTY(QString bottomActionDecrease READ bottomActionDecrease WRITE setBottomActionDecrease NOTIFY configChanged)
    Q_PROPERTY(QString bottomActionTap READ bottomActionTap WRITE setBottomActionTap NOTIFY configChanged)

    // App-specific rules
    Q_PROPERTY(QVariantList appRules READ appRules NOTIFY configChanged)
    Q_PROPERTY(QStringList openWindowClasses READ openWindowClasses NOTIFY openWindowsChanged)
    Q_PROPERTY(QStringList ruleActionOptions READ ruleActionOptions CONSTANT)

    // Discovery, physical touchpad geometry & diagnostics
    Q_PROPERTY(QStringList availableActions READ availableActions CONSTANT)
    Q_PROPERTY(QStringList detectedDevices READ detectedDevices NOTIFY diagnosticsChanged)
    Q_PROPERTY(QVariantList diagnosticChecks READ diagnosticChecks NOTIFY diagnosticsChanged)
    Q_PROPERTY(QString hardwareSummary READ hardwareSummary NOTIFY diagnosticsChanged)
    Q_PROPERTY(double padWidthMm READ padWidthMm NOTIFY diagnosticsChanged)
    Q_PROPERTY(double padHeightMm READ padHeightMm NOTIFY diagnosticsChanged)
    Q_PROPERTY(double padAspectRatio READ padAspectRatio NOTIFY diagnosticsChanged)
    Q_PROPERTY(bool permissionsOk READ permissionsOk NOTIFY diagnosticsChanged)
    Q_PROPERTY(bool needsFirstRun READ needsFirstRun NOTIFY diagnosticsChanged)

    // Daemon live state, trail & history
    Q_PROPERTY(bool daemonRunning READ daemonRunning NOTIFY telemetryChanged)
    Q_PROPERTY(bool daemonPaused READ daemonPaused NOTIFY telemetryChanged)
    Q_PROPERTY(bool testSandboxActive READ testSandboxActive WRITE setTestSandboxActive NOTIFY telemetryChanged)
    Q_PROPERTY(QString activeDeviceName READ activeDeviceName NOTIFY telemetryChanged)
    Q_PROPERTY(double liveX READ liveX NOTIFY telemetryChanged)
    Q_PROPERTY(double liveY READ liveY NOTIFY telemetryChanged)
    Q_PROPERTY(int liveFingers READ liveFingers NOTIFY telemetryChanged)
    Q_PROPERTY(QString liveEdge READ liveEdge NOTIFY telemetryChanged)
    Q_PROPERTY(QString liveState READ liveState NOTIFY telemetryChanged)
    Q_PROPERTY(QString lastGesture READ lastGesture NOTIFY telemetryChanged)
    Q_PROPERTY(QString lastGestureEdge READ lastGestureEdge NOTIFY telemetryChanged)
    Q_PROPERTY(int gestureFlashTick READ gestureFlashTick NOTIFY telemetryChanged)
    Q_PROPERTY(QVariantList liveTrail READ liveTrail NOTIFY telemetryChanged)
    Q_PROPERTY(QVariantList recentGestures READ recentGestures NOTIFY telemetryChanged)

    // Guided calibration state
    Q_PROPERTY(QString calibratingEdge READ calibratingEdge NOTIFY calibrationChanged)
    Q_PROPERTY(bool wizardActive READ wizardActive NOTIFY calibrationChanged)
    Q_PROPERTY(int wizardStep READ wizardStep NOTIFY calibrationChanged)
    Q_PROPERTY(int calibrationSamples READ calibrationSamples NOTIFY calibrationChanged)
    Q_PROPERTY(double calibrationProgress READ calibrationProgress NOTIFY calibrationChanged)
    Q_PROPERTY(double calibrationSuggestedWidth READ calibrationSuggestedWidth NOTIFY calibrationChanged)
    Q_PROPERTY(double calibrationSuggestedMm READ calibrationSuggestedMm NOTIFY calibrationChanged)

    // Undo / reset, updates & status banner
    Q_PROPERTY(bool canUndoReset READ canUndoReset NOTIFY undoStateChanged)
    Q_PROPERTY(QString statusBanner READ statusBanner NOTIFY statusBannerChanged)
    Q_PROPERTY(QString updateState READ updateState NOTIFY updateChanged)
    Q_PROPERTY(QString updateMessage READ updateMessage NOTIFY updateChanged)
    Q_PROPERTY(QString latestVersion READ latestVersion NOTIFY updateChanged)
    Q_PROPERTY(QString latestReleaseUrl READ latestReleaseUrl NOTIFY updateChanged)

public:
    explicit SettingsBackend(const std::filesystem::path& config_path = {},
                             bool connect_ipc = true,
                             QObject* parent = nullptr);
    ~SettingsBackend() override;

    QString appVersion() const;
    QString repoUrl() const;
    QString configPath() const;

    bool gesturesEnabled() const { return cfg_.general.enabled; }
    void setGesturesEnabled(bool v);
    QString selectedDevice() const { return QString::fromStdString(cfg_.general.device); }
    void setSelectedDevice(const QString& v);
    QString logLevel() const { return QString::fromStdString(cfg_.general.log_level); }
    void setLogLevel(const QString& v);
    bool dryRun() const { return cfg_.general.dry_run; }
    void setDryRun(bool v);
    bool cancelOnMultitouch() const { return cfg_.general.cancel_on_multitouch; }
    void setCancelOnMultitouch(bool v);
    bool cancelOnClick() const { return cfg_.general.cancel_on_click; }
    void setCancelOnClick(bool v);
    double cornerDeadzone() const { return cfg_.general.corner_deadzone; }
    void setCornerDeadzone(double v);
    double smoothingAlpha() const { return cfg_.general.smoothing_alpha; }
    void setSmoothingAlpha(double v);
    int minGestureDurationMs() const { return cfg_.general.min_gesture_duration_ms; }
    void setMinGestureDurationMs(int v);

    int volumeStep() const { return cfg_.volume.step_percent; }
    void setVolumeStep(int v);
    int volumeMax() const { return cfg_.volume.max_percent; }
    void setVolumeMax(int v);
    int brightnessStep() const { return cfg_.brightness.step_percent; }
    void setBrightnessStep(int v);
    int brightnessMin() const { return cfg_.brightness.min_percent; }
    void setBrightnessMin(int v);
    bool includeExternalDdc() const { return cfg_.brightness.include_external_ddc; }
    void setIncludeExternalDdc(bool v);
    int mediaCooldownMs() const { return cfg_.media.cooldown_ms; }
    void setMediaCooldownMs(int v);
    QString preferredPlayer() const { return QString::fromStdString(cfg_.media.preferred_player); }
    void setPreferredPlayer(const QString& v);

    bool osdEnabled() const { return cfg_.osd.enabled; }
    void setOsdEnabled(bool v);
    QString osdBackend() const { return QString::fromStdString(cfg_.osd.backend); }
    void setOsdBackend(const QString& v);
    QString osdPosition() const { return QString::fromStdString(cfg_.osd.position); }
    void setOsdPosition(const QString& v);
    double osdScale() const { return cfg_.osd.scale; }
    void setOsdScale(double v);
    int osdDurationMs() const { return cfg_.osd.duration_ms; }
    void setOsdDurationMs(int v);

    bool leftEnabled() const { return cfg_.left.enabled; }
    void setLeftEnabled(bool v);
    double leftZoneWidth() const { return cfg_.left.zone_width; }
    void setLeftZoneWidth(double v);
    double leftThreshold() const { return cfg_.left.activation_threshold; }
    void setLeftThreshold(double v);
    double leftStepDistance() const { return cfg_.left.step_distance; }
    void setLeftStepDistance(double v);
    bool leftInvert() const { return cfg_.left.invert; }
    void setLeftInvert(bool v);
    QString leftActionIncrease() const { return QString::fromStdString(cfg_.left.action_increase); }
    void setLeftActionIncrease(const QString& v);
    QString leftActionDecrease() const { return QString::fromStdString(cfg_.left.action_decrease); }
    void setLeftActionDecrease(const QString& v);
    QString leftActionTap() const { return QString::fromStdString(cfg_.left.action_tap); }
    void setLeftActionTap(const QString& v);

    bool rightEnabled() const { return cfg_.right.enabled; }
    void setRightEnabled(bool v);
    double rightZoneWidth() const { return cfg_.right.zone_width; }
    void setRightZoneWidth(double v);
    double rightThreshold() const { return cfg_.right.activation_threshold; }
    void setRightThreshold(double v);
    double rightStepDistance() const { return cfg_.right.step_distance; }
    void setRightStepDistance(double v);
    bool rightInvert() const { return cfg_.right.invert; }
    void setRightInvert(bool v);
    QString rightActionIncrease() const { return QString::fromStdString(cfg_.right.action_increase); }
    void setRightActionIncrease(const QString& v);
    QString rightActionDecrease() const { return QString::fromStdString(cfg_.right.action_decrease); }
    void setRightActionDecrease(const QString& v);
    QString rightActionTap() const { return QString::fromStdString(cfg_.right.action_tap); }
    void setRightActionTap(const QString& v);

    bool topEnabled() const { return cfg_.top.enabled; }
    void setTopEnabled(bool v);
    double topZoneWidth() const { return cfg_.top.zone_width; }
    void setTopZoneWidth(double v);
    double topThreshold() const { return cfg_.top.activation_threshold; }
    void setTopThreshold(double v);
    bool topInvert() const { return cfg_.top.invert; }
    void setTopInvert(bool v);
    QString topActionIncrease() const { return QString::fromStdString(cfg_.top.action_increase); }
    void setTopActionIncrease(const QString& v);
    QString topActionDecrease() const { return QString::fromStdString(cfg_.top.action_decrease); }
    void setTopActionDecrease(const QString& v);
    QString topActionTap() const { return QString::fromStdString(cfg_.top.action_tap); }
    void setTopActionTap(const QString& v);

    bool bottomEnabled() const { return cfg_.bottom.enabled; }
    void setBottomEnabled(bool v);
    double bottomZoneWidth() const { return cfg_.bottom.zone_width; }
    void setBottomZoneWidth(double v);
    double bottomThreshold() const { return cfg_.bottom.activation_threshold; }
    void setBottomThreshold(double v);
    bool bottomInvert() const { return cfg_.bottom.invert; }
    void setBottomInvert(bool v);
    QString bottomActionIncrease() const { return QString::fromStdString(cfg_.bottom.action_increase); }
    void setBottomActionIncrease(const QString& v);
    QString bottomActionDecrease() const { return QString::fromStdString(cfg_.bottom.action_decrease); }
    void setBottomActionDecrease(const QString& v);
    QString bottomActionTap() const { return QString::fromStdString(cfg_.bottom.action_tap); }
    void setBottomActionTap(const QString& v);

    QVariantList appRules() const;
    QStringList openWindowClasses() const { return open_window_classes_; }
    QStringList ruleActionOptions() const;
    QStringList availableActions() const;
    QStringList detectedDevices() const { return detected_devices_; }
    QVariantList diagnosticChecks() const { return diagnostic_checks_; }
    QString hardwareSummary() const { return hardware_summary_; }
    double padWidthMm() const { return pad_width_mm_; }
    double padHeightMm() const { return pad_height_mm_; }
    double padAspectRatio() const {
        return (pad_width_mm_ > 0.0 && pad_height_mm_ > 0.0) ? (pad_width_mm_ / pad_height_mm_) : 1.54;
    }
    bool permissionsOk() const { return permissions_ok_; }
    bool needsFirstRun() const { return !config_existed_ || !permissions_ok_ || !daemon_running_; }

    bool daemonRunning() const { return daemon_running_; }
    bool daemonPaused() const { return daemon_paused_; }
    bool testSandboxActive() const { return test_sandbox_active_; }
    void setTestSandboxActive(bool v);
    QString activeDeviceName() const { return active_device_name_; }
    double liveX() const { return live_x_; }
    double liveY() const { return live_y_; }
    int liveFingers() const { return live_fingers_; }
    QString liveEdge() const { return live_edge_; }
    QString liveState() const { return live_state_; }
    QString lastGesture() const { return last_gesture_; }
    QString lastGestureEdge() const { return last_gesture_edge_; }
    int gestureFlashTick() const { return gesture_flash_tick_; }
    QVariantList liveTrail() const { return live_trail_; }
    QVariantList recentGestures() const { return recent_gestures_; }

    QString calibratingEdge() const { return calibrating_edge_; }
    bool wizardActive() const { return wizard_active_; }
    int wizardStep() const { return wizard_step_; }
    int calibrationSamples() const { return calibration_samples_; }
    double calibrationProgress() const { return std::min(1.0, static_cast<double>(calibration_samples_) / 20.0); }
    double calibrationSuggestedWidth() const { return calibration_suggested_width_; }
    double calibrationSuggestedMm() const;

    bool canUndoReset() const { return undo_snapshot_.has_value(); }
    QString statusBanner() const { return status_banner_; }
    QString updateState() const { return update_state_; }
    QString updateMessage() const { return update_message_; }
    QString latestVersion() const { return latest_version_; }
    QString latestReleaseUrl() const { return latest_release_url_; }

    Q_INVOKABLE double zoneWidthMm(const QString& edge) const;
    Q_INVOKABLE void refreshDiagnostics();
    Q_INVOKABLE void applyPreset(const QString& name);
    Q_INVOKABLE void resetEdge(const QString& edge);
    Q_INVOKABLE void resetDefaults();
    Q_INVOKABLE void undoLastReset();
    Q_INVOKABLE void saveNow();

    Q_INVOKABLE void addAppRule(const QString& matchClass, const QString& edge,
                                const QString& inc, const QString& dec, const QString& tap);
    Q_INVOKABLE void updateAppRule(int index, const QString& matchClass, const QString& edge,
                                   const QString& inc, const QString& dec, const QString& tap);
    Q_INVOKABLE void removeAppRule(int index);
    Q_INVOKABLE void applyAppRuleTemplate(const QString& templateId);
    Q_INVOKABLE void refreshOpenWindows();
    Q_INVOKABLE QString actionDisplayName(const QString& action) const;

    Q_INVOKABLE void enableAndStartService();
    Q_INVOKABLE void restartService();
    Q_INVOKABLE void stopService();
    Q_INVOKABLE void togglePause();

    Q_INVOKABLE void startCalibration(const QString& edge);
    Q_INVOKABLE void startCalibrationWizard();
    Q_INVOKABLE void advanceWizardStep(bool applyCurrent);
    Q_INVOKABLE void finishCalibration(bool apply);

    Q_INVOKABLE void simulateTouch(double nx, double ny, int fingers, const QString& edge, const QString& state);
    Q_INVOKABLE void clearRecentGestures();
    Q_INVOKABLE void testOsd();
    Q_INVOKABLE void copyDiagnosticsToClipboard();
    Q_INVOKABLE void openConfigFolder();
    Q_INVOKABLE QString diagnosticsPlainText() const;
    Q_INVOKABLE void checkForUpdates();
    Q_INVOKABLE void openGitHubRepo();
    Q_INVOKABLE void openLatestRelease();

signals:
    void configChanged();
    void diagnosticsChanged();
    void telemetryChanged();
    void calibrationChanged();
    void undoStateChanged();
    void openWindowsChanged();
    void statusBannerChanged();
    void updateChanged();

private:
    void schedule_save();
    void connect_daemon_socket();
    void handle_ipc_line(const QByteArray& line);
    void set_status_banner(const QString& msg);
    void run_systemctl_async(const QStringList& args, const QString& ok_msg);
    void send_dry_run_to_daemon(bool enable);
    void apply_calibrated_edge_value(const QString& edge, double width);

    std::filesystem::path config_path_;
    Config cfg_;
    std::optional<Config> undo_snapshot_;
    bool config_existed_ = false;
    bool connect_ipc_ = true;

    QTimer save_timer_;
    QTimer reconnect_timer_;
    QLocalSocket* socket_ = nullptr;
    QByteArray socket_buffer_;

    QStringList detected_devices_;
    QStringList open_window_classes_;
    QVariantList diagnostic_checks_;
    QString hardware_summary_;
    double pad_width_mm_ = 128.0;
    double pad_height_mm_ = 83.0;
    bool permissions_ok_ = false;

    bool daemon_running_ = false;
    bool daemon_paused_ = false;
    bool test_sandbox_active_ = false;
    QString active_device_name_;
    double live_x_ = 0.5;
    double live_y_ = 0.5;
    int live_fingers_ = 0;
    QString live_edge_{"none"};
    QString live_state_{"idle"};
    QString last_gesture_{"None yet"};
    QString last_gesture_edge_;
    int gesture_flash_tick_ = 0;
    QVariantList live_trail_;
    QVariantList recent_gestures_;

    QString calibrating_edge_;
    bool wizard_active_ = false;
    int wizard_step_ = 0;
    int calibration_samples_ = 0;
    double calibration_max_band_ = 0.0;
    double calibration_suggested_width_ = 0.09;

    QString status_banner_;

    QNetworkAccessManager* net_ = nullptr;
    QNetworkReply* active_update_reply_ = nullptr;
    QString update_state_{"idle"};
    QString update_message_{"Not checked yet"};
    QString latest_version_;
    QString latest_release_url_;
};

}  // namespace asg
