#include "core/config.h"
#include "test_util.h"

#include <cmath>
#include <filesystem>
#include <iostream>
#include <sys/stat.h>
#include <unistd.h>

using namespace asg;

namespace {

void test_defaults_are_valid() {
    const Config cfg = Config::defaults();
    const auto errors = validate_config(cfg);
    ASG_CHECK(errors.empty());
    ASG_CHECK(cfg.left.enabled);
    ASG_CHECK(cfg.right.enabled);
    ASG_CHECK(cfg.top.enabled);
    ASG_CHECK(!cfg.bottom.enabled);
    ASG_CHECK(cfg.left.action_increase == "volume_up");
    ASG_CHECK(cfg.right.action_increase == "brightness_up");
    ASG_CHECK(cfg.top.action_increase == "media_next");
}

void test_round_trip_atomic_save_and_load() {
    Config cfg = Config::defaults();
    cfg.general.device = "ASCE1203:00 04F3:330C Touchpad";
    cfg.general.log_level = "debug";
    cfg.volume.step_percent = 5;
    cfg.brightness.step_percent = 7;
    cfg.brightness.include_external_ddc = true;
    cfg.left.zone_width = 0.12;
    cfg.right.invert = true;
    cfg.osd.backend = "wayland";
    cfg.osd.position = "top-right";
    cfg.osd.scale = 1.25;
    cfg.app_rules.push_back({"spotify", Edge::Top, "media_next", "media_previous", "media_play_pause"});

    const auto tmp_dir = std::filesystem::temp_directory_path() /
                         ("asg-test-cfg-" + std::to_string(getpid()));
    const auto cfg_path = tmp_dir / "config.toml";

    std::string err;
    const bool saved = save_config_atomic(cfg, cfg_path, &err);
    ASG_CHECK(saved);
    ASG_CHECK(err.empty());

    struct stat st{};
    ASG_CHECK(::stat(cfg_path.c_str(), &st) == 0);
    ASG_CHECK((st.st_mode & 0777) == 0600);

    const auto loaded = load_config(cfg_path);
    ASG_CHECK(loaded.ok());
    ASG_CHECK(loaded.loaded_from_file);
    ASG_CHECK(loaded.config.general.device == cfg.general.device);
    ASG_CHECK(loaded.config.general.log_level == "debug");
    ASG_CHECK(loaded.config.volume.step_percent == 5);
    ASG_CHECK(loaded.config.brightness.step_percent == 7);
    ASG_CHECK(loaded.config.brightness.include_external_ddc);
    ASG_CHECK(std::abs(loaded.config.left.zone_width - 0.12) < 1e-4);
    ASG_CHECK(loaded.config.right.invert);
    ASG_CHECK(loaded.config.osd.backend == "wayland");
    ASG_CHECK(loaded.config.osd.position == "top-right");
    ASG_CHECK(std::abs(loaded.config.osd.scale - 1.25) < 1e-4);
    ASG_CHECK(loaded.config.app_rules.size() == 1);
    ASG_CHECK(loaded.config.app_rules[0].match_class == "spotify");

    std::error_code ec;
    std::filesystem::remove_all(tmp_dir, ec);
}

void test_invalid_configs_rejected() {
    const auto bad_syntax = parse_config_string("[general\nenabled = true");
    ASG_CHECK(!bad_syntax.ok());

    Config bad = Config::defaults();
    bad.left.zone_width = 0.50;
    bad.right.zone_width = 0.50;
    ASG_CHECK(!validate_config(bad).empty());

    Config bad_step = Config::defaults();
    bad_step.volume.step_percent = 99;
    ASG_CHECK(!validate_config(bad_step).empty());

    Config bad_ctrl = Config::defaults();
    bad_ctrl.left.action_increase = "hypr:exec\nreboot";
    ASG_CHECK(!validate_config(bad_ctrl).empty());

    Config bad_rule = Config::defaults();
    bad_rule.app_rules.push_back({"firefox", Edge::None, "none", "none", "none"});
    ASG_CHECK(!validate_config(bad_rule).empty());
}

}  // namespace

int main() {
    test_defaults_are_valid();
    test_round_trip_atomic_save_and_load();
    test_invalid_configs_rejected();
    std::cout << "All config tests passed.\n";
    return 0;
}
