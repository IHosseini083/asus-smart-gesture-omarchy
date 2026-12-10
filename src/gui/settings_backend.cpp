#include "gui/settings_backend.h"

#include "actions/action_dispatcher.h"
#include "core/device_discovery.h"
#include "core/version.h"
#include "daemon/daemon_runner.h"
#include "osd/osd_backend.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>
#include <QProcess>
#include <QVariantMap>

#include <algorithm>
#include <cmath>

namespace asg {

SettingsBackend::SettingsBackend(const std::filesystem::path& config_path,
                                 bool connect_ipc,
                                 QObject* parent)
    : QObject(parent),
      config_path_(config_path.empty() ? default_config_path() : config_path),
      connect_ipc_(connect_ipc) {
    const auto loaded = load_config(config_path_);
    cfg_ = loaded.ok() ? loaded.config : Config::defaults();
    config_existed_ = loaded.loaded_from_file;

    save_timer_.setSingleShot(true);
    save_timer_.setInterval(180);
    connect(&save_timer_, &QTimer::timeout, this, &SettingsBackend::saveNow);

    refreshDiagnostics();

    if (connect_ipc_) {
        socket_ = new QLocalSocket(this);
        connect(socket_, &QLocalSocket::connected, this, [this]() {
            daemon_running_ = true;
            socket_->write("{\"cmd\":\"subscribe\"}\n");
            socket_->flush();
            emit telemetryChanged();
            emit diagnosticsChanged();
        });
        connect(socket_, &QLocalSocket::readyRead, this, [this]() {
            socket_buffer_.append(socket_->readAll());
            qsizetype idx = -1;
            while ((idx = socket_buffer_.indexOf('\n')) >= 0) {
                const QByteArray line = socket_buffer_.left(idx).trimmed();
                socket_buffer_.remove(0, idx + 1);
                if (!line.isEmpty()) handle_ipc_line(line);
            }
        });
        connect(socket_, &QLocalSocket::disconnected, this, [this]() {
            daemon_running_ = false;
            live_fingers_ = 0;
            live_state_ = QStringLiteral("idle");
            emit telemetryChanged();
            emit diagnosticsChanged();
        });
        connect(socket_, &QLocalSocket::errorOccurred, this, [this](QLocalSocket::LocalSocketError) {
            if (daemon_running_) {
                daemon_running_ = false;
                emit telemetryChanged();
                emit diagnosticsChanged();
            }
        });

        reconnect_timer_.setInterval(2500);
        connect(&reconnect_timer_, &QTimer::timeout, this, &SettingsBackend::connect_daemon_socket);
        reconnect_timer_.start();
        connect_daemon_socket();
    }
}

QString SettingsBackend::appVersion() const {
    return QString::fromUtf8(kAppVersion.data(), static_cast<qsizetype>(kAppVersion.size()));
}

QString SettingsBackend::configPath() const {
    return QString::fromStdString(config_path_.string());
}

QStringList SettingsBackend::availableActions() const {
    QStringList list;
    for (const auto& name : ActionDispatcher::builtin_action_names()) {
        list.append(QString::fromStdString(name));
    }
    return list;
}

void SettingsBackend::schedule_save() {
    emit configChanged();
    save_timer_.start();
}

void SettingsBackend::saveNow() {
    save_timer_.stop();
    std::string err;
    if (save_config_atomic(cfg_, config_path_, &err)) {
        config_existed_ = true;
        set_status_banner(QStringLiteral("Saved — applied live"));
    } else {
        set_status_banner(QStringLiteral("Save error: %1").arg(QString::fromStdString(err)));
    }
}

void SettingsBackend::set_status_banner(const QString& msg) {
    status_banner_ = msg;
    emit statusBannerChanged();
}

void SettingsBackend::connect_daemon_socket() {
    if (!socket_ || socket_->state() == QLocalSocket::ConnectedState ||
        socket_->state() == QLocalSocket::ConnectingState) {
        return;
    }
    socket_->connectToServer(QString::fromStdString(default_runtime_socket_path().string()));
}

void SettingsBackend::handle_ipc_line(const QByteArray& line) {
    const auto doc = QJsonDocument::fromJson(line);
    if (!doc.isObject()) return;
    const QJsonObject obj = doc.object();
    const QString type = obj.value(QStringLiteral("type")).toString();

    if (obj.contains(QStringLiteral("running"))) {
        daemon_running_ = obj.value(QStringLiteral("running")).toBool();
        daemon_paused_ = obj.value(QStringLiteral("paused")).toBool();
        active_device_name_ = obj.value(QStringLiteral("device_name")).toString();
        const QString lg = obj.value(QStringLiteral("last_gesture")).toString();
        if (!lg.isEmpty() && lg != QStringLiteral("none")) last_gesture_ = lg;
        emit telemetryChanged();
        emit diagnosticsChanged();
        return;
    }

    if (type == QStringLiteral("touch")) {
        live_x_ = obj.value(QStringLiteral("x")).toDouble(0.5);
        live_y_ = obj.value(QStringLiteral("y")).toDouble(0.5);
        live_fingers_ = obj.value(QStringLiteral("fingers")).toInt(0);
        live_edge_ = obj.value(QStringLiteral("edge")).toString(QStringLiteral("none"));
        live_state_ = obj.value(QStringLiteral("state")).toString(QStringLiteral("idle"));

        if (!calibrating_edge_.isEmpty() && live_fingers_ == 1) {
            double band = -1.0;
            if (calibrating_edge_ == QStringLiteral("left")) band = live_x_;
            else if (calibrating_edge_ == QStringLiteral("right")) band = 1.0 - live_x_;
            else if (calibrating_edge_ == QStringLiteral("top")) band = live_y_;
            else if (calibrating_edge_ == QStringLiteral("bottom")) band = 1.0 - live_y_;

            if (band >= 0.0 && band <= 0.33) {
                calibration_max_band_ = std::max(calibration_max_band_, band);
                ++calibration_samples_;
                calibration_suggested_width_ = std::clamp(calibration_max_band_ + 0.02, 0.05, 0.25);
                emit calibrationChanged();
            }
        }
        emit telemetryChanged();
        return;
    }

    if (type == QStringLiteral("gesture")) {
        const QString summary = obj.value(QStringLiteral("summary")).toString();
        const QString action = obj.value(QStringLiteral("action")).toString();
        last_gesture_ = summary.isEmpty() ? action : summary;
        emit telemetryChanged();
    }
}

void SettingsBackend::refreshDiagnostics() {
    const auto diag = run_system_diagnostics(cfg_.general.device);

    detected_devices_.clear();
    detected_devices_.append(QStringLiteral("auto"));
    for (const auto& t : diag.touchpads) {
        detected_devices_.append(QString::fromStdString(t.name));
    }

    hardware_summary_ = QStringLiteral("%1 %2 · %3 · Kernel %4")
                            .arg(QString::fromStdString(diag.hardware_vendor),
                                 QString::fromStdString(diag.hardware_model),
                                 QString::fromStdString(diag.os_name),
                                 QString::fromStdString(diag.kernel_version));

    diagnostic_checks_.clear();
    permissions_ok_ = true;
    for (const auto& c : diag.checks) {
        QVariantMap m;
        m[QStringLiteral("name")] = QString::fromStdString(c.name);
        m[QStringLiteral("ok")] = c.ok;
        m[QStringLiteral("advisory")] = c.advisory;
        m[QStringLiteral("detail")] = QString::fromStdString(c.detail);
        m[QStringLiteral("remediation")] = QString::fromStdString(c.remediation);
        diagnostic_checks_.append(m);
        if (c.name == "touchpad_permissions" && !c.ok) {
            permissions_ok_ = false;
        }
    }

    emit diagnosticsChanged();
}

void SettingsBackend::resetDefaults() {
    cfg_ = Config::defaults();
    saveNow();
    emit configChanged();
    set_status_banner(QStringLiteral("Restored default settings"));
}

void SettingsBackend::run_systemctl_async(const QStringList& args, const QString& ok_msg) {
    auto* proc = new QProcess(this);
    connect(proc, &QProcess::finished, this, [this, proc, ok_msg](int code, QProcess::ExitStatus) {
        if (code == 0) {
            set_status_banner(ok_msg);
            QTimer::singleShot(400, this, &SettingsBackend::connect_daemon_socket);
        } else {
            const QString err = QString::fromUtf8(proc->readAllStandardError()).trimmed();
            set_status_banner(err.isEmpty() ? QStringLiteral("Service action failed") : err);
        }
        proc->deleteLater();
    });
    proc->start(QStringLiteral("systemctl"), args);
}

void SettingsBackend::enableAndStartService() {
    saveNow();
    run_systemctl_async({QStringLiteral("--user"), QStringLiteral("enable"), QStringLiteral("--now"),
                         QStringLiteral("asus-smart-gesture.service")},
                        QStringLiteral("Service enabled and started"));
}

void SettingsBackend::restartService() {
    run_systemctl_async({QStringLiteral("--user"), QStringLiteral("restart"),
                         QStringLiteral("asus-smart-gesture.service")},
                        QStringLiteral("Service restarted"));
}

void SettingsBackend::stopService() {
    run_systemctl_async({QStringLiteral("--user"), QStringLiteral("stop"),
                         QStringLiteral("asus-smart-gesture.service")},
                        QStringLiteral("Service stopped"));
}

void SettingsBackend::togglePause() {
    const std::string cmd = daemon_paused_ ? R"({"cmd":"resume"})" : R"({"cmd":"pause"})";
    std::string resp, err;
    if (send_daemon_ipc_command(cmd, &resp, &err)) {
        daemon_paused_ = !daemon_paused_;
        emit telemetryChanged();
        set_status_banner(daemon_paused_ ? QStringLiteral("Gestures paused") : QStringLiteral("Gestures active"));
    } else {
        set_status_banner(QString::fromStdString(err));
    }
}

void SettingsBackend::startCalibration(const QString& edge) {
    calibrating_edge_ = edge.toLower();
    calibration_samples_ = 0;
    calibration_max_band_ = 0.0;
    calibration_suggested_width_ = 0.09;
    emit calibrationChanged();
    set_status_banner(QStringLiteral("Calibrating %1 edge — slide comfortably along the edge").arg(calibrating_edge_));
}

void SettingsBackend::finishCalibration(bool apply) {
    if (apply && !calibrating_edge_.isEmpty() && calibration_samples_ > 0) {
        if (calibrating_edge_ == QStringLiteral("left")) setLeftZoneWidth(calibration_suggested_width_);
        else if (calibrating_edge_ == QStringLiteral("right")) setRightZoneWidth(calibration_suggested_width_);
        else if (calibrating_edge_ == QStringLiteral("top")) setTopZoneWidth(calibration_suggested_width_);
        else if (calibrating_edge_ == QStringLiteral("bottom")) setBottomZoneWidth(calibration_suggested_width_);
        saveNow();
        set_status_banner(QStringLiteral("Applied calibrated %1 zone width (%2%)")
                              .arg(calibrating_edge_)
                              .arg(qRound(calibration_suggested_width_ * 100.0)));
    }
    calibrating_edge_.clear();
    emit calibrationChanged();
}

void SettingsBackend::simulateTouch(double nx, double ny, int fingers, const QString& edge, const QString& state) {
    live_x_ = std::clamp(nx, 0.0, 1.0);
    live_y_ = std::clamp(ny, 0.0, 1.0);
    live_fingers_ = fingers;
    live_edge_ = edge;
    live_state_ = state;
    emit telemetryChanged();
}

void SettingsBackend::testOsd() {
    CompositeOsdBackend osd;
    osd.show({"volume-high", "", 65, cfg_.osd.duration_ms}, cfg_.osd);
    set_status_banner(QStringLiteral("Triggered OSD preview"));
}

QString SettingsBackend::diagnosticsPlainText() const {
    QStringList lines;
    lines << QStringLiteral("ASUS Smart Gesture v%1").arg(appVersion());
    lines << hardware_summary_;
    lines << QStringLiteral("Config: %1").arg(configPath());
    lines << QStringLiteral("Service: %1").arg(daemon_running_ ? QStringLiteral("running") : QStringLiteral("stopped"));
    lines << QString();
    for (const QVariant& item : diagnostic_checks_) {
        const QVariantMap m = item.toMap();
        const QString tag = m["ok"].toBool() ? QStringLiteral("[PASS]")
                                             : (m["advisory"].toBool() ? QStringLiteral("[WARN]")
                                                                       : QStringLiteral("[FAIL]"));
        lines << QStringLiteral("%1 %2: %3").arg(tag, m["name"].toString(), m["detail"].toString());
        if (!m["remediation"].toString().isEmpty()) {
            lines << QStringLiteral("       Fix: %1").arg(m["remediation"].toString());
        }
    }
    return lines.join('\n');
}

// --- Property setters ---
void SettingsBackend::setGesturesEnabled(bool v) { if (cfg_.general.enabled != v) { cfg_.general.enabled = v; schedule_save(); } }
void SettingsBackend::setSelectedDevice(const QString& v) { const auto s = v.toStdString(); if (cfg_.general.device != s) { cfg_.general.device = s; schedule_save(); } }
void SettingsBackend::setLogLevel(const QString& v) { const auto s = v.toStdString(); if (cfg_.general.log_level != s) { cfg_.general.log_level = s; schedule_save(); } }
void SettingsBackend::setDryRun(bool v) { if (cfg_.general.dry_run != v) { cfg_.general.dry_run = v; schedule_save(); } }
void SettingsBackend::setCancelOnMultitouch(bool v) { if (cfg_.general.cancel_on_multitouch != v) { cfg_.general.cancel_on_multitouch = v; schedule_save(); } }
void SettingsBackend::setCancelOnClick(bool v) { if (cfg_.general.cancel_on_click != v) { cfg_.general.cancel_on_click = v; schedule_save(); } }
void SettingsBackend::setCornerDeadzone(double v) { v = std::clamp(v, 0.0, 0.25); if (std::abs(cfg_.general.corner_deadzone - v) > 1e-4) { cfg_.general.corner_deadzone = v; schedule_save(); } }
void SettingsBackend::setSmoothingAlpha(double v) { v = std::clamp(v, 0.05, 1.0); if (std::abs(cfg_.general.smoothing_alpha - v) > 1e-4) { cfg_.general.smoothing_alpha = v; schedule_save(); } }

void SettingsBackend::setVolumeStep(int v) { v = std::clamp(v, 1, 25); if (cfg_.volume.step_percent != v) { cfg_.volume.step_percent = v; schedule_save(); } }
void SettingsBackend::setVolumeMax(int v) { v = std::clamp(v, 50, 150); if (cfg_.volume.max_percent != v) { cfg_.volume.max_percent = v; schedule_save(); } }
void SettingsBackend::setBrightnessStep(int v) { v = std::clamp(v, 1, 25); if (cfg_.brightness.step_percent != v) { cfg_.brightness.step_percent = v; schedule_save(); } }
void SettingsBackend::setBrightnessMin(int v) { v = std::clamp(v, 0, 20); if (cfg_.brightness.min_percent != v) { cfg_.brightness.min_percent = v; schedule_save(); } }
void SettingsBackend::setIncludeExternalDdc(bool v) { if (cfg_.brightness.include_external_ddc != v) { cfg_.brightness.include_external_ddc = v; schedule_save(); } }
void SettingsBackend::setMediaCooldownMs(int v) { v = std::clamp(v, 100, 2000); if (cfg_.media.cooldown_ms != v) { cfg_.media.cooldown_ms = v; schedule_save(); } }
void SettingsBackend::setPreferredPlayer(const QString& v) { const auto s = v.toStdString(); if (cfg_.media.preferred_player != s) { cfg_.media.preferred_player = s; schedule_save(); } }

void SettingsBackend::setOsdEnabled(bool v) { if (cfg_.osd.enabled != v) { cfg_.osd.enabled = v; schedule_save(); } }
void SettingsBackend::setOsdBackend(const QString& v) { const auto s = v.toStdString(); if (cfg_.osd.backend != s) { cfg_.osd.backend = s; schedule_save(); } }
void SettingsBackend::setOsdPosition(const QString& v) { const auto s = v.toStdString(); if (cfg_.osd.position != s) { cfg_.osd.position = s; schedule_save(); } }
void SettingsBackend::setOsdScale(double v) { v = std::clamp(v, 0.75, 2.0); if (std::abs(cfg_.osd.scale - v) > 1e-4) { cfg_.osd.scale = v; schedule_save(); } }
void SettingsBackend::setOsdDurationMs(int v) { v = std::clamp(v, 300, 5000); if (cfg_.osd.duration_ms != v) { cfg_.osd.duration_ms = v; schedule_save(); } }

void SettingsBackend::setLeftEnabled(bool v) { if (cfg_.left.enabled != v) { cfg_.left.enabled = v; schedule_save(); } }
void SettingsBackend::setLeftZoneWidth(double v) { v = std::clamp(v, 0.03, 0.30); if (std::abs(cfg_.left.zone_width - v) > 1e-4) { cfg_.left.zone_width = v; schedule_save(); } }
void SettingsBackend::setLeftStepDistance(double v) { v = std::clamp(v, 0.015, 0.20); if (std::abs(cfg_.left.step_distance - v) > 1e-4) { cfg_.left.step_distance = v; schedule_save(); } }
void SettingsBackend::setLeftInvert(bool v) { if (cfg_.left.invert != v) { cfg_.left.invert = v; schedule_save(); } }
void SettingsBackend::setLeftActionIncrease(const QString& v) { const auto s = v.toStdString(); if (cfg_.left.action_increase != s) { cfg_.left.action_increase = s; schedule_save(); } }
void SettingsBackend::setLeftActionDecrease(const QString& v) { const auto s = v.toStdString(); if (cfg_.left.action_decrease != s) { cfg_.left.action_decrease = s; schedule_save(); } }
void SettingsBackend::setLeftActionTap(const QString& v) { const auto s = v.toStdString(); if (cfg_.left.action_tap != s) { cfg_.left.action_tap = s; schedule_save(); } }

void SettingsBackend::setRightEnabled(bool v) { if (cfg_.right.enabled != v) { cfg_.right.enabled = v; schedule_save(); } }
void SettingsBackend::setRightZoneWidth(double v) { v = std::clamp(v, 0.03, 0.30); if (std::abs(cfg_.right.zone_width - v) > 1e-4) { cfg_.right.zone_width = v; schedule_save(); } }
void SettingsBackend::setRightStepDistance(double v) { v = std::clamp(v, 0.015, 0.20); if (std::abs(cfg_.right.step_distance - v) > 1e-4) { cfg_.right.step_distance = v; schedule_save(); } }
void SettingsBackend::setRightInvert(bool v) { if (cfg_.right.invert != v) { cfg_.right.invert = v; schedule_save(); } }
void SettingsBackend::setRightActionIncrease(const QString& v) { const auto s = v.toStdString(); if (cfg_.right.action_increase != s) { cfg_.right.action_increase = s; schedule_save(); } }
void SettingsBackend::setRightActionDecrease(const QString& v) { const auto s = v.toStdString(); if (cfg_.right.action_decrease != s) { cfg_.right.action_decrease = s; schedule_save(); } }
void SettingsBackend::setRightActionTap(const QString& v) { const auto s = v.toStdString(); if (cfg_.right.action_tap != s) { cfg_.right.action_tap = s; schedule_save(); } }

void SettingsBackend::setTopEnabled(bool v) { if (cfg_.top.enabled != v) { cfg_.top.enabled = v; schedule_save(); } }
void SettingsBackend::setTopZoneWidth(double v) { v = std::clamp(v, 0.03, 0.30); if (std::abs(cfg_.top.zone_width - v) > 1e-4) { cfg_.top.zone_width = v; schedule_save(); } }
void SettingsBackend::setTopThreshold(double v) { v = std::clamp(v, 0.04, 0.35); if (std::abs(cfg_.top.activation_threshold - v) > 1e-4) { cfg_.top.activation_threshold = v; schedule_save(); } }
void SettingsBackend::setTopInvert(bool v) { if (cfg_.top.invert != v) { cfg_.top.invert = v; schedule_save(); } }
void SettingsBackend::setTopActionIncrease(const QString& v) { const auto s = v.toStdString(); if (cfg_.top.action_increase != s) { cfg_.top.action_increase = s; schedule_save(); } }
void SettingsBackend::setTopActionDecrease(const QString& v) { const auto s = v.toStdString(); if (cfg_.top.action_decrease != s) { cfg_.top.action_decrease = s; schedule_save(); } }
void SettingsBackend::setTopActionTap(const QString& v) { const auto s = v.toStdString(); if (cfg_.top.action_tap != s) { cfg_.top.action_tap = s; schedule_save(); } }

void SettingsBackend::setBottomEnabled(bool v) { if (cfg_.bottom.enabled != v) { cfg_.bottom.enabled = v; schedule_save(); } }
void SettingsBackend::setBottomZoneWidth(double v) { v = std::clamp(v, 0.03, 0.30); if (std::abs(cfg_.bottom.zone_width - v) > 1e-4) { cfg_.bottom.zone_width = v; schedule_save(); } }
void SettingsBackend::setBottomThreshold(double v) { v = std::clamp(v, 0.04, 0.35); if (std::abs(cfg_.bottom.activation_threshold - v) > 1e-4) { cfg_.bottom.activation_threshold = v; schedule_save(); } }
void SettingsBackend::setBottomInvert(bool v) { if (cfg_.bottom.invert != v) { cfg_.bottom.invert = v; schedule_save(); } }
void SettingsBackend::setBottomActionIncrease(const QString& v) { const auto s = v.toStdString(); if (cfg_.bottom.action_increase != s) { cfg_.bottom.action_increase = s; schedule_save(); } }
void SettingsBackend::setBottomActionDecrease(const QString& v) { const auto s = v.toStdString(); if (cfg_.bottom.action_decrease != s) { cfg_.bottom.action_decrease = s; schedule_save(); } }
void SettingsBackend::setBottomActionTap(const QString& v) { const auto s = v.toStdString(); if (cfg_.bottom.action_tap != s) { cfg_.bottom.action_tap = s; schedule_save(); } }

}  // namespace asg
