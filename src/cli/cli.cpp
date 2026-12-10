#include "cli/cli.h"

#include "core/config.h"
#include "core/device_discovery.h"
#include "core/evdev_reader.h"
#include "core/gesture_engine.h"
#include "core/version.h"
#include "daemon/daemon_runner.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <poll.h>
#include <signal.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace asg {

namespace {

std::atomic<bool> g_stop_requested{false};

void handle_sigint(int) {
    g_stop_requested.store(true);
}

void print_usage() {
    std::cout
        << kAppDisplayName << " v" << kAppVersion << "\n"
        << "Native Linux touchpad edge gesture utility for Omarchy and Hyprland.\n\n"
        << "Usage:\n"
        << "  asus-smart-gesture <command> [options]\n\n"
        << "Commands:\n"
        << "  daemon       Run the background gesture recognition daemon\n"
        << "               Options: --config <path>, --dry-run, --verbose\n"
        << "  devices      List discovered touchpad and backlight devices [--json]\n"
        << "  diagnose     Run hardware, permission, and environment diagnostics [--json]\n"
        << "  monitor      Real-time touch coordinate and gesture visualizer [--device <path>] [--raw]\n"
        << "  calibrate    Interactive edge-zone calibration wizard [--device <path>] [--config <path>]\n"
        << "  status       Show live status of the running daemon [--json]\n"
        << "  pause        Temporarily pause gesture recognition\n"
        << "  resume       Resume gesture recognition\n"
        << "  reload       Ask running daemon to reload configuration\n"
        << "  config       Manage configuration: path | init | validate | show | reset\n"
        << "  version      Print version information\n";
}

int cmd_devices(bool json_out) {
    const auto touchpads = discover_touchpads();
    const auto backlights = discover_backlights();

    if (json_out) {
        QJsonObject root;
        QJsonArray tp_arr;
        for (const auto& t : touchpads) {
            QJsonObject o;
            o["path"] = QString::fromStdString(t.device_path);
            o["name"] = QString::fromStdString(t.name);
            o["phys"] = QString::fromStdString(t.phys);
            o["vendor_id"] = QString("0x%1").arg(t.vendor_id, 4, 16, QChar('0'));
            o["product_id"] = QString("0x%1").arg(t.product_id, 4, 16, QChar('0'));
            o["readable"] = t.readable;
            o["access_error"] = QString::fromStdString(t.access_error);
            o["is_udev_touchpad"] = t.is_udev_touchpad;
            o["is_clickpad"] = t.is_clickpad;
            o["has_multitouch"] = t.has_multitouch;
            o["has_pressure"] = t.has_pressure;
            o["max_slots"] = t.max_slots;
            o["x_min"] = t.x_axis.min;
            o["x_max"] = t.x_axis.max;
            o["y_min"] = t.y_axis.min;
            o["y_max"] = t.y_axis.max;
            tp_arr.append(o);
        }
        root["touchpads"] = tp_arr;

        QJsonArray bl_arr;
        for (const auto& b : backlights) {
            QJsonObject o;
            o["name"] = QString::fromStdString(b.name);
            o["sysfs_path"] = QString::fromStdString(b.sysfs_path);
            o["current"] = static_cast<qint64>(b.current);
            o["max"] = static_cast<qint64>(b.max);
            o["percent"] = b.percent();
            bl_arr.append(o);
        }
        root["backlights"] = bl_arr;
        std::cout << QJsonDocument(root).toJson(QJsonDocument::Indented).toStdString();
        return 0;
    }

    std::cout << "Touchpads (" << touchpads.size() << "):\n";
    if (touchpads.empty()) {
        std::cout << "  (none detected)\n";
    }
    for (const auto& t : touchpads) {
        std::cout << "  - " << t.name << " [" << t.device_path << "]\n"
                  << "      ID: 0x" << std::hex << std::setw(4) << std::setfill('0') << t.vendor_id
                  << ":0x" << std::setw(4) << t.product_id << std::dec
                  << " | Phys: " << t.phys << "\n"
                  << "      Capabilities: "
                  << (t.has_multitouch ? "MT-B " : "ST ")
                  << (t.is_clickpad ? "Clickpad " : "Touchpad ")
                  << (t.has_pressure ? "Pressure " : "NoPressure ")
                  << "(slots=" << t.max_slots << ")\n"
                  << "      Access: " << (t.readable ? "READABLE" : ("DENIED (" + t.access_error + ")"));
        if (t.readable && t.x_axis.valid() && t.y_axis.valid()) {
            std::cout << " | X=[" << t.x_axis.min << ".." << t.x_axis.max << "]"
                      << " Y=[" << t.y_axis.min << ".." << t.y_axis.max << "]";
        }
        std::cout << "\n";
    }

    std::cout << "\nBacklights (" << backlights.size() << "):\n";
    if (backlights.empty()) {
        std::cout << "  (none detected)\n";
    }
    for (const auto& b : backlights) {
        std::cout << "  - " << b.name << ": " << b.percent() << "% (" << b.current << "/" << b.max << ")\n";
    }
    return 0;
}

int cmd_diagnose(const std::filesystem::path& cfg_path, bool json_out) {
    const auto loaded = load_config(cfg_path);
    const std::string dev_pref = loaded.ok() ? loaded.config.general.device : "auto";
    const auto diag = run_system_diagnostics(dev_pref);

    bool all_critical_ok = loaded.ok();
    for (const auto& c : diag.checks) {
        if (!c.ok && !c.advisory) all_critical_ok = false;
    }

    if (json_out) {
        QJsonObject root;
        root["ok"] = all_critical_ok;
        root["version"] = QString::fromUtf8(kAppVersion.data(), static_cast<qsizetype>(kAppVersion.size()));
        root["os"] = QString::fromStdString(diag.os_name);
        root["kernel"] = QString::fromStdString(diag.kernel_version);
        root["hardware"] = QString::fromStdString(diag.hardware_vendor + " " + diag.hardware_model);
        root["wayland"] = diag.wayland_session;
        root["hyprland"] = diag.hyprland_detected;
        root["omarchy"] = diag.omarchy_detected;
        root["config_path"] = QString::fromStdString(cfg_path.string());
        root["config_valid"] = loaded.ok();

        QJsonArray checks;
        for (const auto& c : diag.checks) {
            QJsonObject co;
            co["name"] = QString::fromStdString(c.name);
            co["ok"] = c.ok;
            co["advisory"] = c.advisory;
            co["detail"] = QString::fromStdString(c.detail);
            co["remediation"] = QString::fromStdString(c.remediation);
            checks.append(co);
        }
        root["checks"] = checks;
        std::cout << QJsonDocument(root).toJson(QJsonDocument::Indented).toStdString();
        return all_critical_ok ? 0 : 1;
    }

    std::cout << kAppDisplayName << " v" << kAppVersion << " — System Diagnostics\n"
              << "  OS:       " << diag.os_name << "\n"
              << "  Kernel:   " << diag.kernel_version << "\n"
              << "  Hardware: " << diag.hardware_vendor << " " << diag.hardware_model << "\n"
              << "  Config:   " << cfg_path.string() << " ("
              << (loaded.ok() ? (loaded.loaded_from_file ? "loaded" : "defaults") : ("INVALID: " + loaded.error))
              << ")\n\nChecks:\n";

    for (const auto& c : diag.checks) {
        const char* tag = c.ok ? "[PASS]" : (c.advisory ? "[WARN]" : "[FAIL]");
        std::cout << "  " << tag << " " << c.name << ": " << c.detail << "\n";
        if (!c.ok && !c.remediation.empty()) {
            std::cout << "         Fix: " << c.remediation << "\n";
        }
    }

    std::cout << "\nOverall: " << (all_critical_ok ? "READY" : "ACTION REQUIRED") << "\n";
    return all_critical_ok ? 0 : 1;
}

int cmd_monitor(const std::filesystem::path& cfg_path, const std::string& dev_override, bool raw_mode) {
    const auto loaded = load_config(cfg_path);
    Config cfg = loaded.ok() ? loaded.config : Config::defaults();
    const std::string pref = dev_override.empty() ? cfg.general.device : dev_override;

    const auto devices = discover_touchpads();
    const auto chosen = select_touchpad(devices, pref);
    if (!chosen.has_value()) {
        std::cerr << "Error: No touchpad detected.\n";
        return 1;
    }

    EvdevReader reader;
    std::string err;
    if (!reader.open(chosen->device_path, &err)) {
        std::cerr << "Error: " << err << "\n"
                  << "Run 'asus-smart-gesture diagnose' for permission setup instructions.\n";
        return 1;
    }

    GestureEngine engine(cfg, reader.x_axis(), reader.y_axis());
    g_stop_requested.store(false);
    signal(SIGINT, handle_sigint);
    signal(SIGTERM, handle_sigint);

    std::cout << "Monitoring " << reader.device_name() << " (" << reader.device_path() << ")\n"
              << "Axes: X=[" << reader.x_axis().min << ".." << reader.x_axis().max << "] "
              << "Y=[" << reader.y_axis().min << ".." << reader.y_axis().max << "]\n"
              << "Touch the touchpad edges to inspect live coordinates. Press Ctrl+C to exit.\n\n";

    while (!g_stop_requested.load()) {
        struct pollfd pfd{reader.fd(), POLLIN, 0};
        const int r = ::poll(&pfd, 1, 200);
        if (r <= 0) continue;

        reader.drain_events([&](const input_event& ev) {
            if (raw_mode && ev.type == EV_ABS) {
                std::cout << "RAW ABS code=" << ev.code << " value=" << ev.value << "\n";
            }
            const auto gestures = engine.process_event(ev);
            for (const auto& g : gestures) {
                std::cout << ">>> GESTURE edge=" << edge_name(g.edge)
                          << " dir=" << gesture_direction_name(g.direction)
                          << " action=" << g.action
                          << " pos=(" << std::fixed << std::setprecision(3) << g.norm_x
                          << ", " << g.norm_y << ")\n";
            }
            if (ev.type == EV_SYN && ev.code == SYN_REPORT) {
                const auto& s = engine.snapshot();
                std::cout << "\rPOS=(" << std::fixed << std::setprecision(3) << s.x << ", " << s.y
                          << ") fingers=" << s.active_fingers
                          << " edge=" << std::setw(6) << edge_name(s.edge)
                          << " state=" << std::setw(9) << gesture_state_name(s.state)
                          << "   " << std::flush;
            }
        });
    }
    std::cout << "\n";
    return 0;
}

int cmd_calibrate(const std::filesystem::path& cfg_path, const std::string& dev_override) {
    const auto loaded = load_config(cfg_path);
    Config cfg = loaded.ok() ? loaded.config : Config::defaults();
    const std::string pref = dev_override.empty() ? cfg.general.device : dev_override;

    const auto devices = discover_touchpads();
    const auto chosen = select_touchpad(devices, pref);
    if (!chosen.has_value()) {
        std::cerr << "Error: No touchpad detected.\n";
        return 1;
    }

    EvdevReader reader;
    std::string err;
    if (!reader.open(chosen->device_path, &err)) {
        std::cerr << "Error: " << err << "\n"
                  << "Run 'asus-smart-gesture diagnose' to fix touchpad permissions first.\n";
        return 1;
    }

    GestureEngine engine(cfg, reader.x_axis(), reader.y_axis());
    g_stop_requested.store(false);
    signal(SIGINT, handle_sigint);

    std::cout << "Interactive Edge Calibration — " << reader.device_name() << "\n"
              << "Follow each prompt for 4 seconds. Slide comfortably along the requested edge.\n\n";

    auto sample_edge = [&](const std::string& label, auto extractor) -> double {
        std::cout << ">> " << label << " (sampling for 4 seconds)..." << std::flush;
        double max_band = 0.0;
        int samples = 0;
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(4);
        while (!g_stop_requested.load() && std::chrono::steady_clock::now() < deadline) {
            struct pollfd pfd{reader.fd(), POLLIN, 0};
            if (::poll(&pfd, 1, 100) <= 0) continue;
            reader.drain_events([&](const input_event& ev) {
                engine.process_event(ev);
                if (ev.type == EV_SYN && ev.code == SYN_REPORT) {
                    const auto& s = engine.snapshot();
                    if (s.active_fingers == 1) {
                        const double v = extractor(s.x, s.y);
                        if (v >= 0.0 && v <= 0.35) {
                            max_band = std::max(max_band, v);
                            ++samples;
                        }
                    }
                }
            });
        }
        if (samples < 5) {
            std::cout << " no samples captured (keeping current setting).\n";
            return -1.0;
        }
        const double recommended = std::clamp(max_band + 0.02, 0.05, 0.25);
        std::cout << " captured " << samples << " points -> zone_width=" << std::fixed
                  << std::setprecision(3) << recommended << "\n";
        return recommended;
    };

    if (const double lw = sample_edge("Slide up and down along the LEFT edge", [](double x, double) { return x; }); lw > 0) {
        cfg.left.zone_width = lw;
    }
    if (!g_stop_requested.load()) {
        if (const double rw = sample_edge("Slide up and down along the RIGHT edge", [](double x, double) { return 1.0 - x; }); rw > 0) {
            cfg.right.zone_width = rw;
        }
    }
    if (!g_stop_requested.load()) {
        if (const double tw = sample_edge("Slide left and right along the TOP edge", [](double, double y) { return y; }); tw > 0) {
            cfg.top.zone_width = tw;
        }
    }

    if (g_stop_requested.load()) {
        std::cout << "\nCalibration cancelled.\n";
        return 130;
    }

    std::string save_err;
    if (!save_config_atomic(cfg, cfg_path, &save_err)) {
        std::cerr << "Failed to save calibrated config: " << save_err << "\n";
        return 1;
    }
    std::cout << "\nSaved calibrated edge zones to " << cfg_path.string() << "\n";
    return 0;
}

int cmd_config(const std::vector<std::string>& args, const std::filesystem::path& cfg_path) {
    if (args.empty()) {
        std::cerr << "Usage: asus-smart-gesture config <path|init|validate|show|reset>\n";
        return 1;
    }
    const std::string& sub = args[0];
    if (sub == "path") {
        std::cout << cfg_path.string() << "\n";
        return 0;
    }
    if (sub == "init") {
        if (std::filesystem::exists(cfg_path)) {
            std::cout << "Config already exists at " << cfg_path.string() << "\n";
            return 0;
        }
        std::string err;
        if (!save_config_atomic(Config::defaults(), cfg_path, &err)) {
            std::cerr << "Error: " << err << "\n";
            return 1;
        }
        std::cout << "Initialized default config at " << cfg_path.string() << "\n";
        return 0;
    }
    if (sub == "reset") {
        std::string err;
        if (!save_config_atomic(Config::defaults(), cfg_path, &err)) {
            std::cerr << "Error: " << err << "\n";
            return 1;
        }
        std::cout << "Reset config to defaults at " << cfg_path.string() << "\n";
        return 0;
    }
    if (sub == "validate") {
        const auto res = load_config(cfg_path);
        if (!res.ok()) {
            std::cerr << "Invalid config (" << cfg_path.string() << "): " << res.error << "\n";
            return 1;
        }
        std::cout << "Valid (" << (res.loaded_from_file ? cfg_path.string() : "built-in defaults") << ")\n";
        return 0;
    }
    if (sub == "show") {
        const auto res = load_config(cfg_path);
        if (!res.ok()) {
            std::cerr << "Error: " << res.error << "\n";
            return 1;
        }
        std::cout << serialize_config(res.config);
        return 0;
    }

    std::cerr << "Unknown config subcommand: " << sub << "\n";
    return 1;
}

}  // namespace

int run_cli(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage();
        return 0;
    }

    std::string cmd = argv[1];
    std::filesystem::path cfg_path = default_config_path();
    std::string device_override;
    bool json_out = false;
    bool dry_run = false;
    bool verbose = false;
    bool raw_mode = false;
    std::vector<std::string> positional;

    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--json") {
            json_out = true;
        } else if (arg == "--dry-run") {
            dry_run = true;
        } else if (arg == "--verbose" || arg == "-v") {
            verbose = true;
        } else if (arg == "--raw") {
            raw_mode = true;
        } else if (arg == "--config" && i + 1 < argc) {
            cfg_path = argv[++i];
        } else if (arg == "--device" && i + 1 < argc) {
            device_override = argv[++i];
        } else if (arg == "-h" || arg == "--help") {
            print_usage();
            return 0;
        } else {
            positional.push_back(std::move(arg));
        }
    }

    if (cmd == "-h" || cmd == "--help" || cmd == "help") {
        print_usage();
        return 0;
    }
    if (cmd == "-V" || cmd == "--version" || cmd == "version") {
        std::cout << kAppName << " " << kAppVersion << "\n";
        return 0;
    }
    if (cmd == "daemon") {
        return run_daemon({cfg_path, dry_run, verbose});
    }
    if (cmd == "devices") {
        return cmd_devices(json_out);
    }
    if (cmd == "diagnose") {
        return cmd_diagnose(cfg_path, json_out);
    }
    if (cmd == "monitor") {
        return cmd_monitor(cfg_path, device_override, raw_mode);
    }
    if (cmd == "calibrate") {
        return cmd_calibrate(cfg_path, device_override);
    }
    if (cmd == "config") {
        return cmd_config(positional, cfg_path);
    }
    if (cmd == "status") {
        std::string resp, err;
        if (!send_daemon_ipc_command(R"({"cmd":"status"})", &resp, &err)) {
            if (json_out) {
                std::cout << R"({"running":false,"error":")" << err << "\"}\n";
            } else {
                std::cout << "Service status: stopped (" << err << ")\n";
            }
            return 1;
        }
        if (json_out) {
            std::cout << resp << "\n";
        } else {
            const auto obj = QJsonDocument::fromJson(QByteArray::fromStdString(resp)).object();
            std::cout << "Service status: running (v" << obj["version"].toString().toStdString() << ")\n"
                      << "  Paused:  " << (obj["paused"].toBool() ? "yes" : "no") << "\n"
                      << "  Device:  " << (obj["device_connected"].toBool()
                                               ? (obj["device_name"].toString().toStdString() + " [" +
                                                  obj["device_path"].toString().toStdString() + "]")
                                               : "disconnected")
                      << "\n"
                      << "  Config:  " << obj["config_path"].toString().toStdString() << "\n"
                      << "  Last:    " << obj["last_gesture"].toString().toStdString() << "\n";
        }
        return 0;
    }
    if (cmd == "pause" || cmd == "resume" || cmd == "reload") {
        std::string resp, err;
        if (!send_daemon_ipc_command(std::string(R"({"cmd":")") + cmd + R"("})", &resp, &err)) {
            std::cerr << "Error: " << err << "\n";
            return 1;
        }
        std::cout << resp << "\n";
        return 0;
    }

    std::cerr << "Unknown command: " << cmd << "\n";
    print_usage();
    return 1;
}

}  // namespace asg
