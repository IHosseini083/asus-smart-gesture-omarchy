#include "gui/settings_backend.h"

#include "actions/action_dispatcher.h"
#include "actions/hyprland_controller.h"
#include "core/device_discovery.h"
#include "core/version.h"
#include "daemon/daemon_runner.h"
#include "osd/osd_backend.h"

#include <QClipboard>
#include <QDesktopServices>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QRegularExpression>
#include <QTime>
#include <QUrl>
#include <QVariantMap>

#include <algorithm>
#include <array>
#include <cmath>

namespace asg {

namespace {
constexpr const char* kWizardEdges[3] = {"left", "right", "top"};
constexpr qsizetype kMaxIpcBufferBytes = 64 * 1024;
constexpr qsizetype kMaxReleasePayloadBytes = 256 * 1024;

QString sanitize_single_line(const QString& input) {
    QString out = input.trimmed();
    out.remove(QChar('\r'));
    out.remove(QChar('\n'));
    out.remove(QChar('\0'));
    return out;
}

struct ParsedSemver {
    std::array<int, 3> nums{0, 0, 0};
    bool prerelease = false;
    bool valid = false;
};

ParsedSemver parse_semver(const QString& raw) {
    ParsedSemver out;
    QString s = raw.trimmed();
    if (s.startsWith('v') || s.startsWith('V')) {
        s.remove(0, 1);
    }
    const qsizetype plus_idx = s.indexOf('+');
    if (plus_idx >= 0) s = s.left(plus_idx);
    const qsizetype dash_idx = s.indexOf('-');
    if (dash_idx >= 0) {
        out.prerelease = true;
        s = s.left(dash_idx);
    }
    const QStringList parts = s.split('.');
    if (parts.isEmpty() || parts.size() > 3) return out;
    for (qsizetype i = 0; i < parts.size(); ++i) {
        bool ok = false;
        const int v = parts[i].toInt(&ok);
        if (!ok || v < 0) return out;
        out.nums[static_cast<size_t>(i)] = v;
    }
    out.valid = true;
    return out;
}

bool is_trusted_release_url(const QString& raw_url) {
    const QUrl url(raw_url.trimmed());
    if (!url.isValid() || url.scheme() != QStringLiteral("https")) return false;
    if (url.host().compare(QStringLiteral("github.com"), Qt::CaseInsensitive) != 0) return false;
    return url.path().startsWith(QStringLiteral("/IHosseini083/asus-smart-gesture-omarchy/"));
}
}  // namespace

bool is_newer_version(const QString& latest, const QString& current) {
    const ParsedSemver a = parse_semver(latest);
    const ParsedSemver b = parse_semver(current);
    if (!a.valid || !b.valid) return false;
    if (a.nums != b.nums) return a.nums > b.nums;
    // Stable release is newer than a pre-release of the same version number
    return !a.prerelease && b.prerelease;
}

UpdateCheckResult parse_github_release_json(const QByteArray& payload, const QString& current_version) {
    UpdateCheckResult res;
    if (payload.isEmpty() || payload.size() > kMaxReleasePayloadBytes) {
        res.error = QStringLiteral("Unexpected response size from GitHub Releases API");
        return res;
    }

    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(payload, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        res.error = QStringLiteral("Could not parse GitHub release metadata");
        return res;
    }

    const QJsonObject obj = doc.object();
    const QString tag = sanitize_single_line(obj.value(QStringLiteral("tag_name")).toString());
    if (tag.isEmpty()) {
        res.error = QStringLiteral("Latest GitHub release is missing a version tag");
        return res;
    }

    const QString raw_url = obj.value(QStringLiteral("html_url")).toString().trimmed();
    const QString fallback_url = QString::fromUtf8(kReleasesUrl.data(), static_cast<qsizetype>(kReleasesUrl.size()));

    res.valid = true;
    res.latest_version = tag.startsWith('v') || tag.startsWith('V') ? tag.mid(1) : tag;
    res.release_url = is_trusted_release_url(raw_url) ? raw_url : fallback_url;
    res.update_available = is_newer_version(res.latest_version, current_version);
    return res;
}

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
    save_timer_.setInterval(160);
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
            if (socket_buffer_.size() > kMaxIpcBufferBytes) {
                socket_buffer_.clear();
                socket_->abort();
                return;
            }
            qsizetype idx = -1;
            while ((idx = socket_buffer_.indexOf('\n')) >= 0) {
                const QByteArray line = socket_buffer_.left(idx).trimmed();
                socket_buffer_.remove(0, idx + 1);
                if (!line.isEmpty()) handle_ipc_line(line);
            }
        });
        connect(socket_, &QLocalSocket::disconnected, this, [this]() {
            daemon_running_ = false;
            test_sandbox_active_ = false;
            live_fingers_ = 0;
            live_state_ = QStringLiteral("idle");
            live_trail_.clear();
            if (!calibrating_edge_.isEmpty()) {
                wizard_active_ = false;
                wizard_step_ = 0;
                calibrating_edge_.clear();
                emit calibrationChanged();
            }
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

SettingsBackend::~SettingsBackend() {
    if (test_sandbox_active_) {
        send_dry_run_to_daemon(false);
    }
}

QString SettingsBackend::appVersion() const {
    return QString::fromUtf8(kAppVersion.data(), static_cast<qsizetype>(kAppVersion.size()));
}

QString SettingsBackend::repoUrl() const {
    return QString::fromUtf8(kRepoUrl.data(), static_cast<qsizetype>(kRepoUrl.size()));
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

QStringList SettingsBackend::ruleActionOptions() const {
    QStringList list = availableActions();
    list << QStringLiteral("shortcut:CTRL,Tab")
         << QStringLiteral("shortcut:CTRL SHIFT,Tab")
         << QStringLiteral("shortcut:ALT,Right")
         << QStringLiteral("shortcut:ALT,Left")
         << QStringLiteral("shortcut:CTRL,plus")
         << QStringLiteral("shortcut:CTRL,minus")
         << QStringLiteral("hypr:fullscreen 1");
    return list;
}

QString SettingsBackend::actionDisplayName(const QString& action) const {
    const QString a = action.trimmed();
    if (a.isEmpty() || a == QStringLiteral("none")) return QStringLiteral("Disabled");
    if (a == QStringLiteral("volume_up")) return QStringLiteral("Volume Up");
    if (a == QStringLiteral("volume_down")) return QStringLiteral("Volume Down");
    if (a == QStringLiteral("volume_mute")) return QStringLiteral("Mute Toggle");
    if (a == QStringLiteral("brightness_up")) return QStringLiteral("Brightness Up");
    if (a == QStringLiteral("brightness_down")) return QStringLiteral("Brightness Down");
    if (a == QStringLiteral("media_next")) return QStringLiteral("Next Track");
    if (a == QStringLiteral("media_previous")) return QStringLiteral("Previous Track");
    if (a == QStringLiteral("media_play_pause")) return QStringLiteral("Play / Pause");
    if (a == QStringLiteral("workspace_next")) return QStringLiteral("Next Workspace");
    if (a == QStringLiteral("workspace_prev")) return QStringLiteral("Prev Workspace");
    if (a.startsWith(QStringLiteral("shortcut:"))) {
        QString body = a.mid(9);
        body.replace(QStringLiteral(","), QStringLiteral(" + "));
        return QStringLiteral("Keys: %1").arg(body.trimmed());
    }
    if (a.startsWith(QStringLiteral("hypr:"))) {
        return QStringLiteral("Hypr: %1").arg(a.mid(5).trimmed());
    }
    if (a.startsWith(QStringLiteral("cmd:"))) {
        return QStringLiteral("Run: %1").arg(a.mid(4).trimmed());
    }
    return a;
}

QVariantList SettingsBackend::appRules() const {
    QVariantList out;
    for (const auto& r : cfg_.app_rules) {
        QVariantMap m;
        m[QStringLiteral("matchClass")] = QString::fromStdString(r.match_class);
        m[QStringLiteral("edge")] = QString::fromUtf8(edge_name(r.edge).data(),
                                                      static_cast<qsizetype>(edge_name(r.edge).size()));
        m[QStringLiteral("actionIncrease")] = QString::fromStdString(r.action_increase);
        m[QStringLiteral("actionDecrease")] = QString::fromStdString(r.action_decrease);
        m[QStringLiteral("actionTap")] = QString::fromStdString(r.action_tap);
        out.append(m);
    }
    return out;
}

double SettingsBackend::zoneWidthMm(const QString& edge) const {
    const QString e = edge.toLower();
    if (e == QStringLiteral("left")) return cfg_.left.zone_width * pad_width_mm_;
    if (e == QStringLiteral("right")) return cfg_.right.zone_width * pad_width_mm_;
    if (e == QStringLiteral("top")) return cfg_.top.zone_width * pad_height_mm_;
    if (e == QStringLiteral("bottom")) return cfg_.bottom.zone_width * pad_height_mm_;
    return 0.0;
}

double SettingsBackend::calibrationSuggestedMm() const {
    const bool horiz_edge =
        (calibrating_edge_ == QStringLiteral("top") || calibrating_edge_ == QStringLiteral("bottom"));
    return calibration_suggested_width_ * (horiz_edge ? pad_height_mm_ : pad_width_mm_);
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
        set_status_banner(QStringLiteral("Saved and applied live"));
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

void SettingsBackend::send_dry_run_to_daemon(bool enable) {
    if (socket_ && socket_->state() == QLocalSocket::ConnectedState) {
        const QByteArray payload =
            enable ? QByteArrayLiteral("{\"cmd\":\"set_dry_run\",\"value\":true}\n")
                   : QByteArrayLiteral("{\"cmd\":\"set_dry_run\",\"value\":false}\n");
        socket_->write(payload);
        socket_->flush();
    }
}

void SettingsBackend::setTestSandboxActive(bool v) {
    if (test_sandbox_active_ == v) return;
    test_sandbox_active_ = v;
    send_dry_run_to_daemon(v);
    emit telemetryChanged();
    set_status_banner(v ? QStringLiteral("Safe test sandbox enabled (gestures previewed only)")
                        : QStringLiteral("Live gesture actions active"));
}

void SettingsBackend::handle_ipc_line(const QByteArray& line) {
    const auto doc = QJsonDocument::fromJson(line);
    if (!doc.isObject()) return;
    const QJsonObject obj = doc.object();
    const QString type = obj.value(QStringLiteral("type")).toString();

    if (obj.contains(QStringLiteral("running"))) {
        daemon_running_ = obj.value(QStringLiteral("running")).toBool();
        daemon_paused_ = obj.value(QStringLiteral("paused")).toBool();
        cfg_.general.paused = daemon_paused_;
        active_device_name_ = obj.value(QStringLiteral("device_name")).toString();
        const double w = obj.value(QStringLiteral("width_mm")).toDouble(0.0);
        const double h = obj.value(QStringLiteral("height_mm")).toDouble(0.0);
        if (w > 20.0 && h > 20.0) {
            pad_width_mm_ = w;
            pad_height_mm_ = h;
        }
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

        if (live_fingers_ > 0) {
            QVariantMap pt;
            pt[QStringLiteral("x")] = live_x_;
            pt[QStringLiteral("y")] = live_y_;
            live_trail_.append(pt);
            while (live_trail_.size() > 28) {
                live_trail_.removeFirst();
            }
        } else {
            live_trail_.clear();
        }

        if (!calibrating_edge_.isEmpty() && live_fingers_ == 1) {
            double band = -1.0;
            if (calibrating_edge_ == QStringLiteral("left")) band = live_x_;
            else if (calibrating_edge_ == QStringLiteral("right")) band = 1.0 - live_x_;
            else if (calibrating_edge_ == QStringLiteral("top")) band = live_y_;
            else if (calibrating_edge_ == QStringLiteral("bottom")) band = 1.0 - live_y_;

            if (band >= 0.0 && band <= 0.32) {
                calibration_max_band_ = std::max(calibration_max_band_, band);
                ++calibration_samples_;
                calibration_suggested_width_ = std::clamp(calibration_max_band_ + 0.018, 0.05, 0.25);
                emit calibrationChanged();
            }
        }
        emit telemetryChanged();
        return;
    }

    if (type == QStringLiteral("gesture")) {
        const QString summary = obj.value(QStringLiteral("summary")).toString();
        const QString action = obj.value(QStringLiteral("action")).toString();
        const QString edge = obj.value(QStringLiteral("edge")).toString();
        const QString dir = obj.value(QStringLiteral("direction")).toString();
        last_gesture_ = summary.isEmpty() ? action : summary;
        last_gesture_edge_ = edge;
        ++gesture_flash_tick_;

        QVariantMap item;
        item[QStringLiteral("edge")] = edge;
        item[QStringLiteral("direction")] = dir;
        item[QStringLiteral("action")] = action;
        item[QStringLiteral("summary")] = last_gesture_;
        item[QStringLiteral("time")] = QTime::currentTime().toString(QStringLiteral("HH:mm:ss"));
        recent_gestures_.prepend(item);
        while (recent_gestures_.size() > 8) {
            recent_gestures_.removeLast();
        }
        emit telemetryChanged();
    }
}

void SettingsBackend::refreshDiagnostics() {
    const auto diag = run_system_diagnostics(cfg_.general.device);

    detected_devices_.clear();
    detected_devices_.append(QStringLiteral("auto"));
    for (const auto& t : diag.touchpads) {
        detected_devices_.append(QString::fromStdString(t.name));
        if (t.width_mm > 20.0 && t.height_mm > 20.0) {
            pad_width_mm_ = t.width_mm;
            pad_height_mm_ = t.height_mm;
        }
    }

    hardware_summary_ = QStringLiteral("%1 %2 · %3 · %4×%5 mm")
                            .arg(QString::fromStdString(diag.hardware_vendor),
                                 QString::fromStdString(diag.hardware_model),
                                 QString::fromStdString(diag.os_name))
                            .arg(qRound(pad_width_mm_))
                            .arg(qRound(pad_height_mm_));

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

void SettingsBackend::applyPreset(const QString& name) {
    undo_snapshot_ = cfg_;
    emit undoStateChanged();

    const std::string preserved_device = cfg_.general.device;
    const auto preserved_rules = cfg_.app_rules;
    cfg_ = Config::preset(name.toStdString());
    cfg_.general.device = preserved_device;
    cfg_.app_rules = preserved_rules;

    saveNow();
    emit configChanged();
    set_status_banner(QStringLiteral("Applied '%1' preset (Undo available)").arg(name));
}

void SettingsBackend::resetEdge(const QString& edge) {
    const auto parsed = parse_edge(edge.toStdString());
    if (!parsed.has_value() || *parsed == Edge::None) return;

    undo_snapshot_ = cfg_;
    emit undoStateChanged();

    cfg_.edge(*parsed) = Config::default_edge(*parsed);
    saveNow();
    emit configChanged();
    set_status_banner(QStringLiteral("Reset %1 edge to defaults").arg(edge));
}

void SettingsBackend::resetDefaults() {
    undo_snapshot_ = cfg_;
    emit undoStateChanged();

    cfg_ = Config::defaults();
    saveNow();
    emit configChanged();
    set_status_banner(QStringLiteral("All settings restored to factory defaults"));
}

void SettingsBackend::undoLastReset() {
    if (!undo_snapshot_.has_value()) return;
    cfg_ = *undo_snapshot_;
    undo_snapshot_.reset();
    emit undoStateChanged();
    saveNow();
    emit configChanged();
    set_status_banner(QStringLiteral("Previous settings restored"));
}

void SettingsBackend::addAppRule(const QString& matchClass, const QString& edge,
                                 const QString& inc, const QString& dec, const QString& tap) {
    const QString trimmed = sanitize_single_line(matchClass);
    if (trimmed.isEmpty()) return;
    const auto parsed = parse_edge(edge.toStdString());
    if (!parsed.has_value() || *parsed == Edge::None) return;

    const QString clean_inc = sanitize_single_line(inc);
    const QString clean_dec = sanitize_single_line(dec);
    const QString clean_tap = sanitize_single_line(tap);

    AppRule rule;
    rule.match_class = trimmed.toStdString();
    rule.edge = *parsed;
    rule.action_increase = clean_inc.isEmpty() ? "none" : clean_inc.toStdString();
    rule.action_decrease = clean_dec.isEmpty() ? "none" : clean_dec.toStdString();
    rule.action_tap = clean_tap.isEmpty() ? "none" : clean_tap.toStdString();
    cfg_.app_rules.push_back(std::move(rule));
    schedule_save();
    set_status_banner(QStringLiteral("Added override for %1 (%2 edge)").arg(trimmed, edge));
}

void SettingsBackend::updateAppRule(int index, const QString& matchClass, const QString& edge,
                                    const QString& inc, const QString& dec, const QString& tap) {
    if (index < 0 || static_cast<size_t>(index) >= cfg_.app_rules.size()) return;
    const QString trimmed = sanitize_single_line(matchClass);
    if (trimmed.isEmpty()) return;
    const auto parsed = parse_edge(edge.toStdString());
    if (!parsed.has_value() || *parsed == Edge::None) return;

    const QString clean_inc = sanitize_single_line(inc);
    const QString clean_dec = sanitize_single_line(dec);
    const QString clean_tap = sanitize_single_line(tap);

    AppRule& rule = cfg_.app_rules[static_cast<size_t>(index)];
    rule.match_class = trimmed.toStdString();
    rule.edge = *parsed;
    rule.action_increase = clean_inc.isEmpty() ? "none" : clean_inc.toStdString();
    rule.action_decrease = clean_dec.isEmpty() ? "none" : clean_dec.toStdString();
    rule.action_tap = clean_tap.isEmpty() ? "none" : clean_tap.toStdString();
    schedule_save();
    set_status_banner(QStringLiteral("Updated override for %1").arg(trimmed));
}

void SettingsBackend::removeAppRule(int index) {
    if (index < 0 || static_cast<size_t>(index) >= cfg_.app_rules.size()) return;
    undo_snapshot_ = cfg_;
    emit undoStateChanged();
    const QString cls = QString::fromStdString(cfg_.app_rules[static_cast<size_t>(index)].match_class);
    cfg_.app_rules.erase(cfg_.app_rules.begin() + index);
    schedule_save();
    set_status_banner(QStringLiteral("Removed override for %1 (Ctrl+Z to undo)").arg(cls));
}

void SettingsBackend::applyAppRuleTemplate(const QString& templateId) {
    if (templateId == QStringLiteral("chrome_tabs")) {
        addAppRule(QStringLiteral("chrome"), QStringLiteral("top"),
                   QStringLiteral("shortcut:CTRL,Tab"), QStringLiteral("shortcut:CTRL SHIFT,Tab"),
                   QStringLiteral("none"));
    } else if (templateId == QStringLiteral("firefox_tabs")) {
        addAppRule(QStringLiteral("firefox"), QStringLiteral("top"),
                   QStringLiteral("shortcut:CTRL,Tab"), QStringLiteral("shortcut:CTRL SHIFT,Tab"),
                   QStringLiteral("none"));
    } else if (templateId == QStringLiteral("spotify_media")) {
        addAppRule(QStringLiteral("spotify"), QStringLiteral("top"),
                   QStringLiteral("media_next"), QStringLiteral("media_previous"),
                   QStringLiteral("media_play_pause"));
    } else if (templateId == QStringLiteral("browser_history")) {
        addAppRule(QStringLiteral("chrome"), QStringLiteral("bottom"),
                   QStringLiteral("shortcut:ALT,Right"), QStringLiteral("shortcut:ALT,Left"),
                   QStringLiteral("none"));
    }
}

void SettingsBackend::refreshOpenWindows() {
    open_window_classes_.clear();
    HyprlandController hypr;
    if (hypr.is_available()) {
        for (const auto& cls : hypr.open_window_classes()) {
            open_window_classes_.append(QString::fromStdString(cls));
        }
    }
    emit openWindowsChanged();
}

void SettingsBackend::run_systemctl_async(const QStringList& args, const QString& ok_msg) {
    auto* proc = new QProcess(this);
    connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError err) {
        if (err == QProcess::FailedToStart) {
            set_status_banner(QStringLiteral("Could not launch systemctl"));
            proc->deleteLater();
        }
    });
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
    const QByteArray payload = daemon_paused_
                                   ? QByteArrayLiteral("{\"cmd\":\"resume\"}\n")
                                   : QByteArrayLiteral("{\"cmd\":\"pause\"}\n");
    if (socket_ && socket_->state() == QLocalSocket::ConnectedState) {
        if (socket_->write(payload) > 0) {
            socket_->flush();
            daemon_paused_ = !daemon_paused_;
            cfg_.general.paused = daemon_paused_;
            emit telemetryChanged();
            set_status_banner(daemon_paused_ ? QStringLiteral("Gestures paused") : QStringLiteral("Gestures active"));
            return;
        }
    }

    const std::string cmd = daemon_paused_ ? R"({"cmd":"resume"})" : R"({"cmd":"pause"})";
    std::string resp, err;
    if (send_daemon_ipc_command(cmd, &resp, &err)) {
        daemon_paused_ = !daemon_paused_;
        cfg_.general.paused = daemon_paused_;
        emit telemetryChanged();
        set_status_banner(daemon_paused_ ? QStringLiteral("Gestures paused") : QStringLiteral("Gestures active"));
    } else {
        set_status_banner(QString::fromStdString(err));
    }
}

void SettingsBackend::apply_calibrated_edge_value(const QString& edge, double width) {
    if (edge == QStringLiteral("left")) setLeftZoneWidth(width);
    else if (edge == QStringLiteral("right")) setRightZoneWidth(width);
    else if (edge == QStringLiteral("top")) setTopZoneWidth(width);
    else if (edge == QStringLiteral("bottom")) setBottomZoneWidth(width);
}

void SettingsBackend::startCalibration(const QString& edge) {
    wizard_active_ = false;
    calibrating_edge_ = edge.toLower();
    calibration_samples_ = 0;
    calibration_max_band_ = 0.0;
    calibration_suggested_width_ = 0.09;
    setTestSandboxActive(true);
    emit calibrationChanged();
    set_status_banner(QStringLiteral("Slide comfortably along the %1 edge (safe test mode active)")
                          .arg(calibrating_edge_));
}

void SettingsBackend::startCalibrationWizard() {
    wizard_active_ = true;
    wizard_step_ = 0;
    calibrating_edge_ = QString::fromLatin1(kWizardEdges[0]);
    calibration_samples_ = 0;
    calibration_max_band_ = 0.0;
    calibration_suggested_width_ = cfg_.left.zone_width;
    setTestSandboxActive(true);
    emit calibrationChanged();
    set_status_banner(QStringLiteral("Step 1 of 3: Slide along your LEFT edge"));
}

void SettingsBackend::advanceWizardStep(bool applyCurrent) {
    if (!wizard_active_) {
        finishCalibration(applyCurrent);
        return;
    }

    if (applyCurrent && calibration_samples_ > 0 && !calibrating_edge_.isEmpty()) {
        apply_calibrated_edge_value(calibrating_edge_, calibration_suggested_width_);
        saveNow();
    }

    ++wizard_step_;
    if (wizard_step_ >= 3) {
        wizard_active_ = false;
        calibrating_edge_.clear();
        setTestSandboxActive(false);
        emit calibrationChanged();
        set_status_banner(QStringLiteral("Guided calibration complete; all edge zones saved"));
        return;
    }

    calibrating_edge_ = QString::fromLatin1(kWizardEdges[wizard_step_]);
    calibration_samples_ = 0;
    calibration_max_band_ = 0.0;
    calibration_suggested_width_ =
        (wizard_step_ == 1) ? cfg_.right.zone_width : cfg_.top.zone_width;
    emit calibrationChanged();
    set_status_banner(QStringLiteral("Step %1 of 3: Slide along your %2 edge")
                          .arg(wizard_step_ + 1)
                          .arg(calibrating_edge_.toUpper()));
}

void SettingsBackend::finishCalibration(bool apply) {
    if (apply && !calibrating_edge_.isEmpty() && calibration_samples_ > 0) {
        apply_calibrated_edge_value(calibrating_edge_, calibration_suggested_width_);
        saveNow();
        set_status_banner(QStringLiteral("Applied calibrated %1 edge (%2% · %3 mm)")
                              .arg(calibrating_edge_)
                              .arg(qRound(calibration_suggested_width_ * 100.0))
                              .arg(calibrationSuggestedMm(), 0, 'f', 1));
    } else if (!calibrating_edge_.isEmpty()) {
        set_status_banner(QStringLiteral("Calibration cancelled"));
    }
    wizard_active_ = false;
    wizard_step_ = 0;
    calibrating_edge_.clear();
    setTestSandboxActive(false);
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

void SettingsBackend::clearRecentGestures() {
    recent_gestures_.clear();
    emit telemetryChanged();
}

void SettingsBackend::testOsd() {
    CompositeOsdBackend osd;
    osd.show({"volume-high", "", 65, cfg_.osd.duration_ms}, cfg_.osd);
    set_status_banner(QStringLiteral("Triggered OSD preview"));
}

void SettingsBackend::copyDiagnosticsToClipboard() {
    if (auto* cb = QGuiApplication::clipboard()) {
        cb->setText(diagnosticsPlainText());
        set_status_banner(QStringLiteral("Diagnostics report copied to clipboard"));
    }
}

void SettingsBackend::openConfigFolder() {
    const auto dir = config_path_.parent_path();
    std::error_code ec;
    if (!dir.empty()) {
        std::filesystem::create_directories(dir, ec);
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(QString::fromStdString(dir.string())));
}

void SettingsBackend::openGitHubRepo() {
    QDesktopServices::openUrl(QUrl(repoUrl()));
}

void SettingsBackend::openLatestRelease() {
    const QString target = is_trusted_release_url(latest_release_url_)
                               ? latest_release_url_
                               : QString::fromUtf8(kReleasesUrl.data(), static_cast<qsizetype>(kReleasesUrl.size()));
    QDesktopServices::openUrl(QUrl(target));
}

void SettingsBackend::checkForUpdates() {
    if (active_update_reply_) return;

    if (!net_) {
        net_ = new QNetworkAccessManager(this);
    }

    update_state_ = QStringLiteral("checking");
    update_message_ = QStringLiteral("Checking GitHub Releases...");
    emit updateChanged();

    const QUrl url(QString::fromUtf8(kLatestReleaseApiUrl.data(), static_cast<qsizetype>(kLatestReleaseApiUrl.size())));
    QNetworkRequest req(url);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setTransferTimeout(8000);
    req.setRawHeader("Accept", "application/vnd.github+json");
    req.setRawHeader("User-Agent", ("asus-smart-gesture/" + std::string(kAppVersion)).c_str());

    QNetworkReply* reply = net_->get(req);
    active_update_reply_ = reply;

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (active_update_reply_ == reply) {
            active_update_reply_ = nullptr;
        }

        const int http_status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray body = reply->read(kMaxReleasePayloadBytes + 1);
        const auto net_err = reply->error();
        const QString err_text = reply->errorString();
        reply->deleteLater();

        if (http_status == 404) {
            update_state_ = QStringLiteral("up_to_date");
            update_message_ = QStringLiteral("No published GitHub releases yet (running v%1)").arg(appVersion());
            latest_version_.clear();
            latest_release_url_ = QString::fromUtf8(kReleasesUrl.data(), static_cast<qsizetype>(kReleasesUrl.size()));
            emit updateChanged();
            set_status_banner(update_message_);
            return;
        }

        if (http_status == 403 || http_status == 429) {
            update_state_ = QStringLiteral("error");
            update_message_ = QStringLiteral("GitHub API rate limit reached; try again later");
            emit updateChanged();
            set_status_banner(update_message_);
            return;
        }

        if (net_err != QNetworkReply::NoError) {
            update_state_ = QStringLiteral("error");
            update_message_ = QStringLiteral("Update check failed: %1").arg(err_text);
            emit updateChanged();
            set_status_banner(QStringLiteral("Could not reach GitHub for update check"));
            return;
        }

        const UpdateCheckResult parsed = parse_github_release_json(body, appVersion());
        if (!parsed.valid) {
            update_state_ = QStringLiteral("error");
            update_message_ = parsed.error;
            emit updateChanged();
            set_status_banner(update_message_);
            return;
        }

        latest_version_ = parsed.latest_version;
        latest_release_url_ = parsed.release_url;
        if (parsed.update_available) {
            update_state_ = QStringLiteral("available");
            update_message_ = QStringLiteral("Update available: v%1 (installed v%2)").arg(latest_version_, appVersion());
        } else {
            update_state_ = QStringLiteral("up_to_date");
            update_message_ = QStringLiteral("You are up to date (v%1)").arg(appVersion());
        }
        emit updateChanged();
        set_status_banner(update_message_);
    });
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
void SettingsBackend::setMinGestureDurationMs(int v) { v = std::clamp(v, 0, 300); if (cfg_.general.min_gesture_duration_ms != v) { cfg_.general.min_gesture_duration_ms = v; schedule_save(); } }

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
void SettingsBackend::setLeftThreshold(double v) { v = std::clamp(v, 0.015, 0.25); if (std::abs(cfg_.left.activation_threshold - v) > 1e-4) { cfg_.left.activation_threshold = v; schedule_save(); } }
void SettingsBackend::setLeftStepDistance(double v) { v = std::clamp(v, 0.015, 0.20); if (std::abs(cfg_.left.step_distance - v) > 1e-4) { cfg_.left.step_distance = v; schedule_save(); } }
void SettingsBackend::setLeftInvert(bool v) { if (cfg_.left.invert != v) { cfg_.left.invert = v; schedule_save(); } }
void SettingsBackend::setLeftActionIncrease(const QString& v) { const auto s = v.toStdString(); if (cfg_.left.action_increase != s) { cfg_.left.action_increase = s; schedule_save(); } }
void SettingsBackend::setLeftActionDecrease(const QString& v) { const auto s = v.toStdString(); if (cfg_.left.action_decrease != s) { cfg_.left.action_decrease = s; schedule_save(); } }
void SettingsBackend::setLeftActionTap(const QString& v) { const auto s = v.toStdString(); if (cfg_.left.action_tap != s) { cfg_.left.action_tap = s; schedule_save(); } }

void SettingsBackend::setRightEnabled(bool v) { if (cfg_.right.enabled != v) { cfg_.right.enabled = v; schedule_save(); } }
void SettingsBackend::setRightZoneWidth(double v) { v = std::clamp(v, 0.03, 0.30); if (std::abs(cfg_.right.zone_width - v) > 1e-4) { cfg_.right.zone_width = v; schedule_save(); } }
void SettingsBackend::setRightThreshold(double v) { v = std::clamp(v, 0.015, 0.25); if (std::abs(cfg_.right.activation_threshold - v) > 1e-4) { cfg_.right.activation_threshold = v; schedule_save(); } }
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
