#include "actions/audio_controller.h"

#include "core/logger.h"

#include <QProcess>

#include <algorithm>
#include <cmath>
#include <regex>

namespace asg {

namespace {

bool run_command_capture(const QString& program, const QStringList& args, QString* stdout_out = nullptr) {
    QProcess proc;
    proc.start(program, args);
    if (!proc.waitForFinished(1500)) {
        proc.kill();
        proc.waitForFinished(200);
        return false;
    }
    if (stdout_out) {
        *stdout_out = QString::fromUtf8(proc.readAllStandardOutput());
    }
    return proc.exitStatus() == QProcess::NormalExit && proc.exitCode() == 0;
}

std::optional<AudioState> parse_wpctl_output(const std::string& text) {
    // Format: "Volume: 0.55" or "Volume: 0.55 [MUTED]"
    static const std::regex re(R"(Volume:\s*([0-9]+(?:\.[0-9]+)?))");
    std::smatch m;
    if (!std::regex_search(text, m, re)) {
        return std::nullopt;
    }
    try {
        const double raw = std::stod(m[1].str());
        AudioState st;
        st.volume_percent = std::max(0, static_cast<int>(std::lround(raw * 100.0)));
        st.muted = text.find("MUTED") != std::string::npos;
        return st;
    } catch (...) {
        return std::nullopt;
    }
}

}  // namespace

WirePlumberAudioController::WirePlumberAudioController(std::string backend)
    : backend_(std::move(backend)) {}

std::optional<AudioState> WirePlumberAudioController::read_state() {
    QString out;
    if (!run_command_capture("wpctl", {"get-volume", "@DEFAULT_AUDIO_SINK@"}, &out)) {
        return std::nullopt;
    }
    return parse_wpctl_output(out.toStdString());
}

std::optional<AudioState> WirePlumberAudioController::adjust_volume(int delta_percent, int max_percent) {
    const int clamped_max = std::clamp(max_percent, 50, 150);
    const auto current = read_state();
    if (!current.has_value()) {
        log_warn("audio", "Unable to read PipeWire/WirePlumber default sink volume via wpctl");
        return std::nullopt;
    }

    const int target = std::clamp(current->volume_percent + delta_percent, 0, clamped_max);
    const QString limit = QString::number(static_cast<double>(clamped_max) / 100.0, 'f', 2);
    const QString value = QString("%1%").arg(target);

    if (!run_command_capture("wpctl", {"set-volume", "-l", limit, "@DEFAULT_AUDIO_SINK@", value})) {
        log_warn("audio", "wpctl set-volume failed");
        return std::nullopt;
    }

    // Unmute automatically when raising volume from muted state
    if (delta_percent > 0 && current->muted) {
        run_command_capture("wpctl", {"set-mute", "@DEFAULT_AUDIO_SINK@", "0"});
    }

    if (auto updated = read_state()) {
        return updated;
    }
    return AudioState{target, target == 0};
}

std::optional<AudioState> WirePlumberAudioController::toggle_mute() {
    if (!run_command_capture("wpctl", {"set-mute", "@DEFAULT_AUDIO_SINK@", "toggle"})) {
        log_warn("audio", "wpctl set-mute toggle failed");
        return std::nullopt;
    }
    return read_state();
}

}  // namespace asg
