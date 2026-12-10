#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace asg {

enum class Edge {
    None = 0,
    Left,
    Right,
    Top,
    Bottom,
};

std::string_view edge_name(Edge edge);
std::optional<Edge> parse_edge(std::string_view name);

struct EdgeConfig {
    bool enabled = true;
    double zone_width = 0.09;            // Normalized [0.03..0.35]
    double activation_threshold = 0.04;  // Normalized [0.01..0.40]
    double step_distance = 0.045;        // Normalized [0.01..0.40]
    bool invert = false;
    std::string action_increase;
    std::string action_decrease;
    std::string action_tap = "none";
};

struct GeneralConfig {
    bool enabled = true;
    std::string device = "auto";
    std::string log_level = "info";
    bool dry_run = false;
    bool paused = false;
    bool cancel_on_multitouch = true;
    bool cancel_on_click = true;
    double corner_deadzone = 0.08;       // [0.00..0.30]
    double smoothing_alpha = 0.35;       // [0.05..1.00]
    int min_gesture_duration_ms = 25;    // [0..500]
    int tap_max_duration_ms = 220;       // [50..600]
    double palm_reject_edge_jump = 0.25; // [0.05..0.80]
};

struct VolumeConfig {
    std::string backend = "auto";  // auto | wpctl | omarchy
    int step_percent = 3;          // [1..25]
    int max_percent = 100;         // [50..150]
};

struct BrightnessConfig {
    std::string backend = "auto";  // auto | logind | brightnessctl
    std::string device = "auto";   // auto or sysfs backlight name
    int step_percent = 5;          // [1..25]
    int min_percent = 1;           // [0..20]
    bool include_external_ddc = false;
};

struct MediaConfig {
    std::string backend = "mpris";
    std::string preferred_player;
    int cooldown_ms = 350;  // [100..2000]
};

struct OsdConfig {
    bool enabled = true;
    std::string backend = "auto";          // auto | omarchy | wayland | none
    std::string position = "bottom-center";// top-center | bottom-center | top-right | bottom-right
    double scale = 1.0;                    // [0.75..2.0]
    int duration_ms = 1200;                // [300..5000]
};

struct AppRule {
    std::string match_class;
    Edge edge = Edge::Top;
    std::string action_increase;
    std::string action_decrease;
    std::string action_tap = "none";
};

struct Config {
    int schema_version = 1;
    GeneralConfig general;
    VolumeConfig volume;
    BrightnessConfig brightness;
    MediaConfig media;
    OsdConfig osd;
    EdgeConfig left;
    EdgeConfig right;
    EdgeConfig top;
    EdgeConfig bottom;
    std::vector<AppRule> app_rules;

    static Config defaults();
    static EdgeConfig default_edge(Edge e);
    static Config preset(std::string_view name);
    const EdgeConfig& edge(Edge e) const;
    EdgeConfig& edge(Edge e);
};

struct ConfigLoadResult {
    Config config;
    bool loaded_from_file = false;
    std::vector<std::string> warnings;
    std::string error;

    bool ok() const { return error.empty(); }
};

std::filesystem::path default_config_dir();
std::filesystem::path default_config_path();
std::filesystem::path default_runtime_socket_path();

std::vector<std::string> validate_config(const Config& cfg);
ConfigLoadResult load_config(const std::filesystem::path& path);
ConfigLoadResult parse_config_string(std::string_view toml_text);
std::string serialize_config(const Config& cfg);
bool save_config_atomic(const Config& cfg, const std::filesystem::path& path, std::string* error_out = nullptr);

}  // namespace asg
