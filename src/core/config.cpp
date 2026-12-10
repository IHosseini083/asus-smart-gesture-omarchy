#include "core/config.h"

#include "core/version.h"

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <toml++/toml.hpp>

namespace asg {

namespace {

constexpr uintmax_t kMaxConfigFileBytes = 1024 * 1024;

bool has_forbidden_control_char(std::string_view s) {
    return std::any_of(s.begin(), s.end(), [](unsigned char c) {
        return c == '\r' || c == '\n' || c == '\0';
    });
}

std::string to_lower(std::string_view s) {
    std::string out(s);
    std::transform(out.begin(), out.end(), out.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

void read_edge(const toml::table* tbl, EdgeConfig& edge) {
    if (!tbl) return;
    if (auto v = (*tbl)["enabled"].value<bool>()) edge.enabled = *v;
    if (auto v = (*tbl)["zone_width"].value<double>()) edge.zone_width = *v;
    if (auto v = (*tbl)["activation_threshold"].value<double>()) edge.activation_threshold = *v;
    if (auto v = (*tbl)["step_distance"].value<double>()) edge.step_distance = *v;
    if (auto v = (*tbl)["invert"].value<bool>()) edge.invert = *v;
    if (auto v = (*tbl)["action_increase"].value<std::string>()) edge.action_increase = *v;
    if (auto v = (*tbl)["action_decrease"].value<std::string>()) edge.action_decrease = *v;
    if (auto v = (*tbl)["action_tap"].value<std::string>()) edge.action_tap = *v;
}

std::string escape_toml_string(std::string_view value) {
    std::string out;
    out.reserve(value.size() + 2);
    out.push_back('"');
    for (char c : value) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '"':  out += "\\\""; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:   out.push_back(c); break;
        }
    }
    out.push_back('"');
    return out;
}

std::string fmt_double(double v) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(3) << v;
    std::string s = oss.str();
    // Trim trailing zeros while keeping at least one decimal digit
    while (s.size() > 3 && s.back() == '0' && s[s.size() - 2] != '.') {
        s.pop_back();
    }
    return s;
}

}  // namespace

std::string_view edge_name(Edge edge) {
    switch (edge) {
        case Edge::None:   return "none";
        case Edge::Left:   return "left";
        case Edge::Right:  return "right";
        case Edge::Top:    return "top";
        case Edge::Bottom: return "bottom";
    }
    return "none";
}

std::optional<Edge> parse_edge(std::string_view name) {
    const std::string lower = to_lower(name);
    if (lower == "left") return Edge::Left;
    if (lower == "right") return Edge::Right;
    if (lower == "top") return Edge::Top;
    if (lower == "bottom") return Edge::Bottom;
    if (lower == "none") return Edge::None;
    return std::nullopt;
}

Config Config::defaults() {
    Config cfg;
    cfg.schema_version = kConfigSchemaVersion;

    cfg.left.enabled = true;
    cfg.left.zone_width = 0.09;
    cfg.left.activation_threshold = 0.04;
    cfg.left.step_distance = 0.045;
    cfg.left.invert = false;
    cfg.left.action_increase = "volume_up";
    cfg.left.action_decrease = "volume_down";
    cfg.left.action_tap = "none";

    cfg.right.enabled = true;
    cfg.right.zone_width = 0.09;
    cfg.right.activation_threshold = 0.04;
    cfg.right.step_distance = 0.045;
    cfg.right.invert = false;
    cfg.right.action_increase = "brightness_up";
    cfg.right.action_decrease = "brightness_down";
    cfg.right.action_tap = "none";

    cfg.top.enabled = true;
    cfg.top.zone_width = 0.11;
    cfg.top.activation_threshold = 0.10;
    cfg.top.step_distance = 0.18;
    cfg.top.invert = false;
    cfg.top.action_increase = "media_next";
    cfg.top.action_decrease = "media_previous";
    cfg.top.action_tap = "media_play_pause";

    cfg.bottom.enabled = false;
    cfg.bottom.zone_width = 0.09;
    cfg.bottom.activation_threshold = 0.10;
    cfg.bottom.step_distance = 0.18;
    cfg.bottom.invert = false;
    cfg.bottom.action_increase = "workspace_next";
    cfg.bottom.action_decrease = "workspace_prev";
    cfg.bottom.action_tap = "none";

    return cfg;
}

EdgeConfig Config::default_edge(Edge e) {
    const Config def = Config::defaults();
    return def.edge(e);
}

Config Config::preset(std::string_view name) {
    Config cfg = Config::defaults();
    const std::string lower = to_lower(name);
    if (lower == "comfort" || lower == "wide") {
        // Wider, forgiving border zones for relaxed one-handed slides
        cfg.left.zone_width = 0.12;
        cfg.right.zone_width = 0.12;
        cfg.top.zone_width = 0.14;
        cfg.bottom.zone_width = 0.12;
        cfg.left.step_distance = 0.05;
        cfg.right.step_distance = 0.05;
        cfg.volume.step_percent = 4;
        cfg.brightness.step_percent = 5;
        cfg.general.smoothing_alpha = 0.30;
    } else if (lower == "precision" || lower == "fine") {
        // Narrow outer strips with fine 2% increments and snappy response
        cfg.left.zone_width = 0.07;
        cfg.right.zone_width = 0.07;
        cfg.top.zone_width = 0.09;
        cfg.bottom.zone_width = 0.07;
        cfg.left.step_distance = 0.035;
        cfg.right.step_distance = 0.035;
        cfg.volume.step_percent = 2;
        cfg.brightness.step_percent = 2;
        cfg.general.smoothing_alpha = 0.45;
    }
    return cfg;
}

const EdgeConfig& Config::edge(Edge e) const {
    switch (e) {
        case Edge::Left:   return left;
        case Edge::Right:  return right;
        case Edge::Top:    return top;
        case Edge::Bottom: return bottom;
        case Edge::None:   return left;
    }
    return left;
}

EdgeConfig& Config::edge(Edge e) {
    switch (e) {
        case Edge::Left:   return left;
        case Edge::Right:  return right;
        case Edge::Top:    return top;
        case Edge::Bottom: return bottom;
        case Edge::None:   return left;
    }
    return left;
}

std::filesystem::path default_config_dir() {
    if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg && *xdg) {
        return std::filesystem::path(xdg) / std::string(kAppName);
    }
    if (const char* home = std::getenv("HOME"); home && *home) {
        return std::filesystem::path(home) / ".config" / std::string(kAppName);
    }
    return std::filesystem::path("/tmp") / std::string(kAppName);
}

std::filesystem::path default_config_path() {
    return default_config_dir() / "config.toml";
}

std::filesystem::path default_runtime_socket_path() {
    if (const char* runtime = std::getenv("XDG_RUNTIME_DIR"); runtime && *runtime) {
        return std::filesystem::path(runtime) / "asus-smart-gesture.sock";
    }
    return std::filesystem::path("/tmp") / ("asus-smart-gesture-" + std::to_string(getuid()) + ".sock");
}

std::vector<std::string> validate_config(const Config& cfg) {
    std::vector<std::string> errors;

    if (cfg.schema_version < 1 || cfg.schema_version > kConfigSchemaVersion) {
        errors.push_back("Unsupported schema_version: " + std::to_string(cfg.schema_version));
    }

    auto check_range = [&](const std::string& field, double val, double lo, double hi) {
        if (!std::isfinite(val) || val < lo || val > hi) {
            std::ostringstream oss;
            oss << field << " (" << val << ") must be between " << lo << " and " << hi;
            errors.push_back(oss.str());
        }
    };

    check_range("general.corner_deadzone", cfg.general.corner_deadzone, 0.0, 0.30);
    check_range("general.smoothing_alpha", cfg.general.smoothing_alpha, 0.05, 1.0);
    check_range("general.palm_reject_edge_jump", cfg.general.palm_reject_edge_jump, 0.05, 0.80);

    if (cfg.general.min_gesture_duration_ms < 0 || cfg.general.min_gesture_duration_ms > 500) {
        errors.push_back("general.min_gesture_duration_ms must be between 0 and 500");
    }
    if (cfg.general.tap_max_duration_ms < 50 || cfg.general.tap_max_duration_ms > 600) {
        errors.push_back("general.tap_max_duration_ms must be between 50 and 600");
    }

    const std::string lvl = to_lower(cfg.general.log_level);
    if (lvl != "error" && lvl != "warn" && lvl != "warning" && lvl != "info" && lvl != "debug" && lvl != "trace") {
        errors.push_back("general.log_level must be one of: error, warn, info, debug, trace");
    }

    if (cfg.volume.step_percent < 1 || cfg.volume.step_percent > 25) {
        errors.push_back("volume.step_percent must be between 1 and 25");
    }
    if (cfg.volume.max_percent < 50 || cfg.volume.max_percent > 150) {
        errors.push_back("volume.max_percent must be between 50 and 150");
    }

    if (cfg.brightness.step_percent < 1 || cfg.brightness.step_percent > 25) {
        errors.push_back("brightness.step_percent must be between 1 and 25");
    }
    if (cfg.brightness.min_percent < 0 || cfg.brightness.min_percent > 20) {
        errors.push_back("brightness.min_percent must be between 0 and 20");
    }

    if (cfg.media.cooldown_ms < 100 || cfg.media.cooldown_ms > 2000) {
        errors.push_back("media.cooldown_ms must be between 100 and 2000");
    }

    const std::string osd_backend = to_lower(cfg.osd.backend);
    if (osd_backend != "auto" && osd_backend != "omarchy" && osd_backend != "wayland" && osd_backend != "none") {
        errors.push_back("osd.backend must be one of: auto, omarchy, wayland, none");
    }
    const std::string osd_pos = to_lower(cfg.osd.position);
    if (osd_pos != "top-center" && osd_pos != "bottom-center" && osd_pos != "top-right" && osd_pos != "bottom-right") {
        errors.push_back("osd.position must be one of: top-center, bottom-center, top-right, bottom-right");
    }
    check_range("osd.scale", cfg.osd.scale, 0.75, 2.0);
    if (cfg.osd.duration_ms < 300 || cfg.osd.duration_ms > 5000) {
        errors.push_back("osd.duration_ms must be between 300 and 5000");
    }

    auto check_edge = [&](std::string_view name, const EdgeConfig& ec) {
        const std::string p = "edges." + std::string(name) + ".";
        check_range(p + "zone_width", ec.zone_width, 0.03, 0.35);
        check_range(p + "activation_threshold", ec.activation_threshold, 0.01, 0.40);
        check_range(p + "step_distance", ec.step_distance, 0.01, 0.40);
        if (has_forbidden_control_char(ec.action_increase) ||
            has_forbidden_control_char(ec.action_decrease) ||
            has_forbidden_control_char(ec.action_tap)) {
            errors.push_back(p + "action strings must not contain newlines or control characters");
        }
    };

    check_edge("left", cfg.left);
    check_edge("right", cfg.right);
    check_edge("top", cfg.top);
    check_edge("bottom", cfg.bottom);

    if (has_forbidden_control_char(cfg.general.device)) {
        errors.push_back("general.device must not contain newlines or control characters");
    }

    for (size_t i = 0; i < cfg.app_rules.size(); ++i) {
        const auto& r = cfg.app_rules[i];
        if (r.match_class.empty() || has_forbidden_control_char(r.match_class)) {
            errors.push_back("app_rules[" + std::to_string(i) + "].match_class is invalid");
        }
        if (r.edge == Edge::None) {
            errors.push_back("app_rules[" + std::to_string(i) + "].edge must be left, right, top, or bottom");
        }
        if (has_forbidden_control_char(r.action_increase) ||
            has_forbidden_control_char(r.action_decrease) ||
            has_forbidden_control_char(r.action_tap)) {
            errors.push_back("app_rules[" + std::to_string(i) + "] actions must not contain control characters");
        }
    }

    if (cfg.left.zone_width + cfg.right.zone_width > 0.70) {
        errors.push_back("edges.left.zone_width + edges.right.zone_width must not exceed 0.70");
    }
    if (cfg.top.zone_width + cfg.bottom.zone_width > 0.70) {
        errors.push_back("edges.top.zone_width + edges.bottom.zone_width must not exceed 0.70");
    }

    return errors;
}

ConfigLoadResult parse_config_string(std::string_view toml_text) {
    ConfigLoadResult result;
    result.config = Config::defaults();

    toml::table tbl;
    try {
        tbl = toml::parse(toml_text);
    } catch (const toml::parse_error& err) {
        std::ostringstream oss;
        oss << "TOML parse error at line " << err.source().begin.line << ": " << err.description();
        result.error = oss.str();
        return result;
    }

    if (auto v = tbl["schema_version"].value<int64_t>()) {
        result.config.schema_version = static_cast<int>(*v);
    }

    if (const auto* g = tbl["general"].as_table()) {
        if (auto v = (*g)["enabled"].value<bool>()) result.config.general.enabled = *v;
        if (auto v = (*g)["device"].value<std::string>()) result.config.general.device = *v;
        if (auto v = (*g)["log_level"].value<std::string>()) result.config.general.log_level = *v;
        if (auto v = (*g)["dry_run"].value<bool>()) result.config.general.dry_run = *v;
        if (auto v = (*g)["paused"].value<bool>()) result.config.general.paused = *v;
        if (auto v = (*g)["cancel_on_multitouch"].value<bool>()) result.config.general.cancel_on_multitouch = *v;
        if (auto v = (*g)["cancel_on_click"].value<bool>()) result.config.general.cancel_on_click = *v;
        if (auto v = (*g)["corner_deadzone"].value<double>()) result.config.general.corner_deadzone = *v;
        if (auto v = (*g)["smoothing_alpha"].value<double>()) result.config.general.smoothing_alpha = *v;
        if (auto v = (*g)["min_gesture_duration_ms"].value<int64_t>()) {
            result.config.general.min_gesture_duration_ms = static_cast<int>(*v);
        }
        if (auto v = (*g)["tap_max_duration_ms"].value<int64_t>()) {
            result.config.general.tap_max_duration_ms = static_cast<int>(*v);
        }
        if (auto v = (*g)["palm_reject_edge_jump"].value<double>()) {
            result.config.general.palm_reject_edge_jump = *v;
        }
    }

    if (const auto* vol = tbl["volume"].as_table()) {
        if (auto v = (*vol)["backend"].value<std::string>()) result.config.volume.backend = *v;
        if (auto v = (*vol)["step_percent"].value<int64_t>()) {
            result.config.volume.step_percent = static_cast<int>(*v);
        }
        if (auto v = (*vol)["max_percent"].value<int64_t>()) {
            result.config.volume.max_percent = static_cast<int>(*v);
        }
    }

    if (const auto* br = tbl["brightness"].as_table()) {
        if (auto v = (*br)["backend"].value<std::string>()) result.config.brightness.backend = *v;
        if (auto v = (*br)["device"].value<std::string>()) result.config.brightness.device = *v;
        if (auto v = (*br)["step_percent"].value<int64_t>()) {
            result.config.brightness.step_percent = static_cast<int>(*v);
        }
        if (auto v = (*br)["min_percent"].value<int64_t>()) {
            result.config.brightness.min_percent = static_cast<int>(*v);
        }
        if (auto v = (*br)["include_external_ddc"].value<bool>()) {
            result.config.brightness.include_external_ddc = *v;
        }
    }

    if (const auto* media = tbl["media"].as_table()) {
        if (auto v = (*media)["backend"].value<std::string>()) result.config.media.backend = *v;
        if (auto v = (*media)["preferred_player"].value<std::string>()) {
            result.config.media.preferred_player = *v;
        }
        if (auto v = (*media)["cooldown_ms"].value<int64_t>()) {
            result.config.media.cooldown_ms = static_cast<int>(*v);
        }
    }

    if (const auto* osd = tbl["osd"].as_table()) {
        if (auto v = (*osd)["enabled"].value<bool>()) result.config.osd.enabled = *v;
        if (auto v = (*osd)["backend"].value<std::string>()) result.config.osd.backend = *v;
        if (auto v = (*osd)["position"].value<std::string>()) result.config.osd.position = *v;
        if (auto v = (*osd)["scale"].value<double>()) result.config.osd.scale = *v;
        if (auto v = (*osd)["duration_ms"].value<int64_t>()) {
            result.config.osd.duration_ms = static_cast<int>(*v);
        }
    }

    if (const auto* edges = tbl["edges"].as_table()) {
        read_edge((*edges)["left"].as_table(), result.config.left);
        read_edge((*edges)["right"].as_table(), result.config.right);
        read_edge((*edges)["top"].as_table(), result.config.top);
        read_edge((*edges)["bottom"].as_table(), result.config.bottom);
    }

    if (const auto* rules = tbl["app_rules"].as_array()) {
        for (const auto& node : *rules) {
            const auto* rt = node.as_table();
            if (!rt) continue;
            AppRule rule;
            if (auto v = (*rt)["match_class"].value<std::string>()) rule.match_class = *v;
            if (auto v = (*rt)["edge"].value<std::string>()) {
                if (auto e = parse_edge(*v)) {
                    rule.edge = *e;
                } else {
                    result.warnings.push_back("Ignoring app_rule with unknown edge: " + *v);
                    continue;
                }
            }
            if (auto v = (*rt)["action_increase"].value<std::string>()) rule.action_increase = *v;
            if (auto v = (*rt)["action_decrease"].value<std::string>()) rule.action_decrease = *v;
            if (auto v = (*rt)["action_tap"].value<std::string>()) rule.action_tap = *v;
            if (!rule.match_class.empty()) {
                result.config.app_rules.push_back(std::move(rule));
            }
        }
    }

    const auto validation_errors = validate_config(result.config);
    if (!validation_errors.empty()) {
        std::ostringstream oss;
        for (size_t i = 0; i < validation_errors.size(); ++i) {
            if (i > 0) oss << "; ";
            oss << validation_errors[i];
        }
        result.error = oss.str();
    }

    return result;
}

ConfigLoadResult load_config(const std::filesystem::path& path) {
    ConfigLoadResult result;
    result.config = Config::defaults();

    std::error_code ec;
    if (!std::filesystem::exists(path, ec)) {
        result.loaded_from_file = false;
        return result;
    }

    if (!std::filesystem::is_regular_file(path, ec)) {
        result.error = "Config path is not a regular file: " + path.string();
        return result;
    }

    const uintmax_t file_size = std::filesystem::file_size(path, ec);
    if (!ec && file_size > kMaxConfigFileBytes) {
        result.error = "Config file exceeds 1 MiB safety limit: " + path.string();
        return result;
    }

    std::ifstream ifs(path);
    if (!ifs.is_open()) {
        result.error = "Unable to open config file: " + path.string();
        return result;
    }

    std::ostringstream buffer;
    buffer << ifs.rdbuf();
    result = parse_config_string(buffer.str());
    if (result.ok()) {
        result.loaded_from_file = true;
    }
    return result;
}

std::string serialize_config(const Config& cfg) {
    auto write_edge = [](std::ostringstream& out, std::string_view name, const EdgeConfig& ec) {
        out << "\n[edges." << name << "]\n"
            << "enabled = " << (ec.enabled ? "true" : "false") << "\n"
            << "zone_width = " << fmt_double(ec.zone_width) << "\n"
            << "activation_threshold = " << fmt_double(ec.activation_threshold) << "\n"
            << "step_distance = " << fmt_double(ec.step_distance) << "\n"
            << "invert = " << (ec.invert ? "true" : "false") << "\n"
            << "action_increase = " << escape_toml_string(ec.action_increase) << "\n"
            << "action_decrease = " << escape_toml_string(ec.action_decrease) << "\n"
            << "action_tap = " << escape_toml_string(ec.action_tap) << "\n";
    };

    std::ostringstream out;
    out << "# ASUS Smart Gesture configuration\n"
        << "# Changes are hot-reloaded automatically by the running service.\n\n"
        << "schema_version = " << cfg.schema_version << "\n\n"
        << "[general]\n"
        << "enabled = " << (cfg.general.enabled ? "true" : "false") << "\n"
        << "device = " << escape_toml_string(cfg.general.device) << "\n"
        << "log_level = " << escape_toml_string(cfg.general.log_level) << "\n"
        << "dry_run = " << (cfg.general.dry_run ? "true" : "false") << "\n"
        << "paused = " << (cfg.general.paused ? "true" : "false") << "\n"
        << "cancel_on_multitouch = " << (cfg.general.cancel_on_multitouch ? "true" : "false") << "\n"
        << "cancel_on_click = " << (cfg.general.cancel_on_click ? "true" : "false") << "\n"
        << "corner_deadzone = " << fmt_double(cfg.general.corner_deadzone) << "\n"
        << "smoothing_alpha = " << fmt_double(cfg.general.smoothing_alpha) << "\n"
        << "min_gesture_duration_ms = " << cfg.general.min_gesture_duration_ms << "\n"
        << "tap_max_duration_ms = " << cfg.general.tap_max_duration_ms << "\n"
        << "palm_reject_edge_jump = " << fmt_double(cfg.general.palm_reject_edge_jump) << "\n\n"
        << "[volume]\n"
        << "backend = " << escape_toml_string(cfg.volume.backend) << "\n"
        << "step_percent = " << cfg.volume.step_percent << "\n"
        << "max_percent = " << cfg.volume.max_percent << "\n\n"
        << "[brightness]\n"
        << "backend = " << escape_toml_string(cfg.brightness.backend) << "\n"
        << "device = " << escape_toml_string(cfg.brightness.device) << "\n"
        << "step_percent = " << cfg.brightness.step_percent << "\n"
        << "min_percent = " << cfg.brightness.min_percent << "\n"
        << "include_external_ddc = " << (cfg.brightness.include_external_ddc ? "true" : "false") << "\n\n"
        << "[media]\n"
        << "backend = " << escape_toml_string(cfg.media.backend) << "\n"
        << "preferred_player = " << escape_toml_string(cfg.media.preferred_player) << "\n"
        << "cooldown_ms = " << cfg.media.cooldown_ms << "\n\n"
        << "[osd]\n"
        << "enabled = " << (cfg.osd.enabled ? "true" : "false") << "\n"
        << "backend = " << escape_toml_string(cfg.osd.backend) << "\n"
        << "position = " << escape_toml_string(cfg.osd.position) << "\n"
        << "scale = " << fmt_double(cfg.osd.scale) << "\n"
        << "duration_ms = " << cfg.osd.duration_ms << "\n";

    write_edge(out, "left", cfg.left);
    write_edge(out, "right", cfg.right);
    write_edge(out, "top", cfg.top);
    write_edge(out, "bottom", cfg.bottom);

    for (const auto& rule : cfg.app_rules) {
        out << "\n[[app_rules]]\n"
            << "match_class = " << escape_toml_string(rule.match_class) << "\n"
            << "edge = " << escape_toml_string(edge_name(rule.edge)) << "\n"
            << "action_increase = " << escape_toml_string(rule.action_increase) << "\n"
            << "action_decrease = " << escape_toml_string(rule.action_decrease) << "\n"
            << "action_tap = " << escape_toml_string(rule.action_tap) << "\n";
    }

    return out.str();
}

bool save_config_atomic(const Config& cfg, const std::filesystem::path& path, std::string* error_out) {
    const auto errors = validate_config(cfg);
    if (!errors.empty()) {
        if (error_out) {
            *error_out = errors.front();
        }
        return false;
    }

    std::error_code ec;
    const auto parent = path.parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent, ec);
        if (ec) {
            if (error_out) *error_out = "Failed to create config directory: " + ec.message();
            return false;
        }
    }

    const std::string data = serialize_config(cfg);
    std::string tmp_template = (parent / (path.filename().string() + ".tmp.XXXXXX")).string();
    std::vector<char> buf(tmp_template.begin(), tmp_template.end());
    buf.push_back('\0');

    const int fd = mkstemp(buf.data());
    if (fd < 0) {
        if (error_out) *error_out = std::string("mkstemp failed: ") + std::strerror(errno);
        return false;
    }

    const std::filesystem::path tmp_path(buf.data());
    bool write_ok = true;
    size_t written = 0;
    while (written < data.size()) {
        const ssize_t n = ::write(fd, data.data() + written, data.size() - written);
        if (n < 0) {
            if (errno == EINTR) continue;
            write_ok = false;
            if (error_out) *error_out = std::string("write failed: ") + std::strerror(errno);
            break;
        }
        written += static_cast<size_t>(n);
    }

    if (write_ok && ::fsync(fd) != 0) {
        write_ok = false;
        if (error_out) *error_out = std::string("fsync failed: ") + std::strerror(errno);
    }

    // Restrict config file to owner read/write (0600) since app_rules may hold custom commands
    ::fchmod(fd, 0600);
    ::close(fd);

    if (!write_ok) {
        std::filesystem::remove(tmp_path, ec);
        return false;
    }

    std::filesystem::rename(tmp_path, path, ec);
    if (ec) {
        std::filesystem::remove(tmp_path, ec);
        if (error_out) *error_out = "atomic rename failed: " + ec.message();
        return false;
    }

    return true;
}

}  // namespace asg
