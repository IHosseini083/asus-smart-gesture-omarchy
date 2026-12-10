#include "daemon/daemon_runner.h"

#include "actions/action_dispatcher.h"
#include "core/device_discovery.h"
#include "core/evdev_reader.h"
#include "core/gesture_engine.h"
#include "core/logger.h"
#include "core/version.h"

#include <QJsonDocument>
#include <QJsonObject>

#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/inotify.h>
#include <sys/signalfd.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <vector>

namespace asg {

namespace {

constexpr size_t kMaxIpcClients = 32;
constexpr size_t kMaxClientBufferBytes = 16 * 1024;
constexpr size_t kMaxIpcResponseBytes = 64 * 1024;

struct IpcClient {
    int fd = -1;
    bool subscribed = false;
    std::string read_buf;
};

bool peer_uid_matches_self(int client_fd) {
    struct ucred cred{};
    socklen_t len = sizeof(cred);
    if (::getsockopt(client_fd, SOL_SOCKET, SO_PEERCRED, &cred, &len) != 0) {
        return false;
    }
    return cred.uid == ::getuid();
}

int create_signal_fd() {
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGINT);
    sigaddset(&mask, SIGTERM);
    sigaddset(&mask, SIGHUP);
    sigaddset(&mask, SIGPIPE);
    sigprocmask(SIG_BLOCK, &mask, nullptr);
    return signalfd(-1, &mask, SFD_NONBLOCK | SFD_CLOEXEC);
}

int create_ipc_server(const std::filesystem::path& sock_path) {
    std::error_code ec;
    if (!sock_path.parent_path().empty()) {
        std::filesystem::create_directories(sock_path.parent_path(), ec);
    }
    ::unlink(sock_path.c_str());

    const int fd = ::socket(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    if (fd < 0) return -1;

    struct sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    const std::string p = sock_path.string();
    if (p.size() >= sizeof(addr.sun_path)) {
        ::close(fd);
        return -1;
    }
    std::strncpy(addr.sun_path, p.c_str(), sizeof(addr.sun_path) - 1);

    const mode_t old_umask = ::umask(0077);
    const int bind_rc = ::bind(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr));
    ::umask(old_umask);
    if (bind_rc != 0) {
        ::close(fd);
        return -1;
    }
    ::chmod(sock_path.c_str(), 0600);
    if (::listen(fd, 8) != 0) {
        ::close(fd);
        ::unlink(sock_path.c_str());
        return -1;
    }
    return fd;
}

bool write_line_nonblocking(int fd, const std::string& line) {
    const std::string payload = line + "\n";
    const ssize_t n = ::send(fd, payload.data(), payload.size(), MSG_NOSIGNAL | MSG_DONTWAIT);
    return n == static_cast<ssize_t>(payload.size());
}

std::string build_status_json(const Config& cfg,
                              const EvdevReader& reader,
                              double width_mm,
                              double height_mm,
                              const std::filesystem::path& cfg_path,
                              const std::string& last_gesture,
                              bool paused,
                              bool temp_dry_run) {
    QJsonObject obj;
    obj["running"] = true;
    obj["version"] = QString::fromUtf8(kAppVersion.data(), static_cast<qsizetype>(kAppVersion.size()));
    obj["paused"] = paused;
    obj["enabled"] = cfg.general.enabled;
    obj["dry_run"] = cfg.general.dry_run || temp_dry_run;
    obj["device_connected"] = reader.is_open();
    obj["device_path"] = QString::fromStdString(reader.device_path());
    obj["device_name"] = QString::fromStdString(reader.device_name());
    obj["width_mm"] = width_mm;
    obj["height_mm"] = height_mm;
    obj["config_path"] = QString::fromStdString(cfg_path.string());
    obj["last_gesture"] = QString::fromStdString(last_gesture);
    return QJsonDocument(obj).toJson(QJsonDocument::Compact).toStdString();
}

}  // namespace

bool send_daemon_ipc_command(const std::string& json_command,
                             std::string* response_out,
                             std::string* error_out) {
    const auto sock_path = default_runtime_socket_path();
    const int fd = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) {
        if (error_out) *error_out = std::strerror(errno);
        return false;
    }

    struct timeval tv{};
    tv.tv_sec = 0;
    tv.tv_usec = 400000;
    ::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    ::setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

    struct sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    const std::string p = sock_path.string();
    if (p.size() >= sizeof(addr.sun_path)) {
        ::close(fd);
        if (error_out) *error_out = "Socket path too long";
        return false;
    }
    std::strncpy(addr.sun_path, p.c_str(), sizeof(addr.sun_path) - 1);

    if (::connect(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) != 0) {
        if (error_out) *error_out = "Daemon is not running (" + std::string(std::strerror(errno)) + ")";
        ::close(fd);
        return false;
    }

    const std::string payload = json_command + "\n";
    if (::send(fd, payload.data(), payload.size(), MSG_NOSIGNAL) < 0) {
        if (error_out) *error_out = std::strerror(errno);
        ::close(fd);
        return false;
    }

    std::string resp;
    char buf[1024];
    while (resp.size() < kMaxIpcResponseBytes) {
        const ssize_t n = ::read(fd, buf, sizeof(buf));
        if (n < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if (n == 0) break;
        resp.append(buf, static_cast<size_t>(n));
        if (resp.find('\n') != std::string::npos) break;
    }

    ::close(fd);
    while (!resp.empty() && (resp.back() == '\n' || resp.back() == '\r')) {
        resp.pop_back();
    }
    if (response_out) *response_out = resp;
    return !resp.empty();
}

int run_daemon(const DaemonOptions& options) {
    const std::filesystem::path cfg_path =
        options.config_path.empty() ? default_config_path() : options.config_path;

    auto loaded = load_config(cfg_path);
    if (!loaded.ok()) {
        log_error("daemon", "Invalid configuration: " + loaded.error);
        return 1;
    }

    Config cfg = loaded.config;
    if (options.dry_run_override) cfg.general.dry_run = true;
    if (options.verbose_override) cfg.general.log_level = "debug";
    Logger::instance().set_level(parse_log_level(cfg.general.log_level));

    log_info("daemon", "Starting " + std::string(kAppDisplayName) + " v" + std::string(kAppVersion) +
                           (cfg.general.dry_run ? " (dry-run mode)" : ""));

    const int sig_fd = create_signal_fd();
    if (sig_fd < 0) {
        log_error("daemon", "Failed to create signalfd");
        return 1;
    }

    // Watch config directory for atomic-save hot-reload
    std::error_code ec;
    if (!cfg_path.parent_path().empty()) {
        std::filesystem::create_directories(cfg_path.parent_path(), ec);
    }
    const int inotify_fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    if (inotify_fd >= 0 && !cfg_path.parent_path().empty()) {
        inotify_add_watch(inotify_fd, cfg_path.parent_path().c_str(),
                          IN_CLOSE_WRITE | IN_MOVED_TO | IN_CREATE);
    }

    const auto sock_path = default_runtime_socket_path();
    const int ipc_fd = create_ipc_server(sock_path);
    if (ipc_fd < 0) {
        log_warn("daemon", "Could not create IPC socket at " + sock_path.string());
    }

    EvdevReader reader;
    GestureEngine engine(cfg, {0, 1000, 0}, {0, 1000, 0});
    ActionDispatcher dispatcher = ActionDispatcher::create_default(cfg);

    std::vector<IpcClient> clients;
    std::string last_gesture = "none";
    bool runtime_paused = cfg.general.paused;
    bool temp_dry_run = false;
    double pad_width_mm = 0.0;
    double pad_height_mm = 0.0;

    std::string last_open_error;

    auto open_touchpad = [&]() -> bool {
        const auto devices = discover_touchpads();
        const auto chosen = select_touchpad(devices, cfg.general.device);
        if (!chosen.has_value()) {
            const std::string msg = "No matching touchpad found; will retry automatically";
            if (last_open_error != msg) {
                log_warn("daemon", msg);
                last_open_error = msg;
            }
            return false;
        }
        std::string err;
        if (!reader.open(chosen->device_path, &err)) {
            const std::string msg = "Unable to open touchpad " + chosen->device_path + ": " + err +
                                    " (run 'asus-smart-gesture diagnose' for permission guidance)";
            if (last_open_error != msg) {
                log_error("daemon", msg);
                last_open_error = msg;
            }
            return false;
        }
        last_open_error.clear();
        pad_width_mm = chosen->width_mm;
        pad_height_mm = chosen->height_mm;
        engine.set_axes(reader.x_axis(), reader.y_axis());
        log_info("daemon", "Monitoring touchpad (read-only, non-grabbing): " + reader.device_name() +
                               " [" + reader.device_path() + "] X=" +
                               std::to_string(reader.x_axis().min) + ".." +
                               std::to_string(reader.x_axis().max) + " Y=" +
                               std::to_string(reader.y_axis().min) + ".." +
                               std::to_string(reader.y_axis().max));
        return true;
    };

    auto reload_config = [&]() {
        auto next = load_config(cfg_path);
        if (!next.ok()) {
            log_warn("daemon", "Ignoring invalid reloaded config: " + next.error);
            return;
        }
        const std::string prev_dev = cfg.general.device;
        const bool prev_disk_paused = cfg.general.paused;
        cfg = next.config;
        if (options.dry_run_override || temp_dry_run) cfg.general.dry_run = true;
        if (options.verbose_override) cfg.general.log_level = "debug";
        // Only override runtime pause if paused was explicitly toggled on disk
        if (cfg.general.paused != prev_disk_paused) {
            runtime_paused = cfg.general.paused;
        } else {
            cfg.general.paused = runtime_paused;
        }
        Logger::instance().set_level(parse_log_level(cfg.general.log_level));
        engine.update_config(cfg);
        dispatcher.update_config(cfg);
        if (prev_dev != cfg.general.device) {
            reader.close();
            open_touchpad();
        }
        log_info("daemon", "Configuration reloaded from " + cfg_path.string());
    };

    auto maybe_clear_temp_dry_run = [&]() {
        if (!temp_dry_run) return;
        const bool any_sub = std::any_of(clients.begin(), clients.end(),
                                         [](const IpcClient& c) { return c.subscribed; });
        if (!any_sub) {
            temp_dry_run = false;
            Config eff = cfg;
            if (options.dry_run_override) eff.general.dry_run = true;
            dispatcher.update_config(eff);
        }
    };

    auto broadcast_subscribers = [&](const std::string& line) {
        bool dropped_sub = false;
        for (auto it = clients.begin(); it != clients.end();) {
            if (it->subscribed && !write_line_nonblocking(it->fd, line)) {
                ::close(it->fd);
                it = clients.erase(it);
                dropped_sub = true;
            } else {
                ++it;
            }
        }
        if (dropped_sub) {
            maybe_clear_temp_dry_run();
        }
    };

    open_touchpad();
    auto last_reconnect_attempt = std::chrono::steady_clock::now();
    auto last_touch_broadcast = std::chrono::steady_clock::now();
    bool running = true;

    while (running) {
        if (!reader.is_open()) {
            const auto now = std::chrono::steady_clock::now();
            if (now - last_reconnect_attempt >= std::chrono::seconds(2)) {
                last_reconnect_attempt = now;
                open_touchpad();
            }
        }

        std::vector<struct pollfd> pfds;
        pfds.push_back({sig_fd, POLLIN, 0});
        if (inotify_fd >= 0) pfds.push_back({inotify_fd, POLLIN, 0});
        if (ipc_fd >= 0) pfds.push_back({ipc_fd, POLLIN, 0});
        if (reader.is_open()) pfds.push_back({reader.fd(), POLLIN, 0});
        for (const auto& c : clients) {
            pfds.push_back({c.fd, POLLIN, 0});
        }

        const int timeout_ms = reader.is_open() ? 1000 : 500;
        const int ready = ::poll(pfds.data(), pfds.size(), timeout_ms);
        if (ready < 0) {
            if (errno == EINTR) continue;
            log_error("daemon", std::string("poll error: ") + std::strerror(errno));
            break;
        }
        if (ready == 0) continue;

        for (const auto& pfd : pfds) {
            if (pfd.revents == 0) continue;

            // 1. Signals
            if (pfd.fd == sig_fd) {
                struct signalfd_siginfo si{};
                while (::read(sig_fd, &si, sizeof(si)) == static_cast<ssize_t>(sizeof(si))) {
                    if (si.ssi_signo == SIGINT || si.ssi_signo == SIGTERM) {
                        log_info("daemon", "Received shutdown signal; exiting cleanly");
                        running = false;
                    } else if (si.ssi_signo == SIGHUP) {
                        reload_config();
                    }
                }
                continue;
            }

            // 2. Config file watcher
            if (pfd.fd == inotify_fd) {
                char buf[4096];
                bool should_reload = false;
                while (true) {
                    const ssize_t len = ::read(inotify_fd, buf, sizeof(buf));
                    if (len <= 0) break;
                    ssize_t off = 0;
                    while (off < len) {
                        const auto* ev = reinterpret_cast<const struct inotify_event*>(buf + off);
                        if (ev->len > 0 && cfg_path.filename() == ev->name) {
                            should_reload = true;
                        }
                        off += static_cast<ssize_t>(sizeof(struct inotify_event) + ev->len);
                    }
                }
                if (should_reload) {
                    reload_config();
                }
                continue;
            }

            // 3. New IPC client
            if (pfd.fd == ipc_fd) {
                while (true) {
                    const int cfd = ::accept4(ipc_fd, nullptr, nullptr, SOCK_NONBLOCK | SOCK_CLOEXEC);
                    if (cfd < 0) break;
                    if (!peer_uid_matches_self(cfd) || clients.size() >= kMaxIpcClients) {
                        ::close(cfd);
                        continue;
                    }
                    clients.push_back({cfd, false, {}});
                }
                continue;
            }

            // 4. Touchpad input events
            if (reader.is_open() && pfd.fd == reader.fd()) {
                std::string err;
                const auto res = reader.drain_events(
                    [&](const input_event& ev) {
                        const auto gestures = engine.process_event(ev);
                        for (const auto& g : gestures) {
                            const auto action_res = dispatcher.dispatch(g);
                            if (action_res.executed) {
                                last_gesture = action_res.summary.empty() ? action_res.resolved_action
                                                                          : action_res.summary;
                                log_debug("gesture", std::string(edge_name(g.edge)) + ":" +
                                                         std::string(gesture_direction_name(g.direction)) +
                                                         " -> " + last_gesture);
                            }

                            if (!clients.empty()) {
                                QJsonObject obj;
                                obj["type"] = "gesture";
                                obj["edge"] = QString::fromUtf8(edge_name(g.edge).data(),
                                                                static_cast<qsizetype>(edge_name(g.edge).size()));
                                obj["direction"] = QString::fromUtf8(
                                    gesture_direction_name(g.direction).data(),
                                    static_cast<qsizetype>(gesture_direction_name(g.direction).size()));
                                obj["action"] = QString::fromStdString(action_res.resolved_action);
                                obj["summary"] = QString::fromStdString(action_res.summary);
                                obj["x"] = g.norm_x;
                                obj["y"] = g.norm_y;
                                if (action_res.value_percent.has_value()) {
                                    obj["value"] = *action_res.value_percent;
                                }
                                broadcast_subscribers(
                                    QJsonDocument(obj).toJson(QJsonDocument::Compact).toStdString());
                            }
                        }

                        if (ev.type == EV_SYN && ev.code == SYN_REPORT && !clients.empty()) {
                            const auto now = std::chrono::steady_clock::now();
                            const auto& snap = engine.snapshot();
                            if (snap.active_fingers == 0 ||
                                now - last_touch_broadcast >= std::chrono::milliseconds(16)) {
                                last_touch_broadcast = now;
                                QJsonObject obj;
                                obj["type"] = "touch";
                                obj["x"] = snap.x;
                                obj["y"] = snap.y;
                                obj["fingers"] = snap.active_fingers;
                                obj["edge"] = QString::fromUtf8(
                                    edge_name(snap.edge).data(),
                                    static_cast<qsizetype>(edge_name(snap.edge).size()));
                                obj["state"] = QString::fromUtf8(
                                    gesture_state_name(snap.state).data(),
                                    static_cast<qsizetype>(gesture_state_name(snap.state).size()));
                                broadcast_subscribers(
                                    QJsonDocument(obj).toJson(QJsonDocument::Compact).toStdString());
                            }
                        }
                    },
                    [&]() {
                        log_debug("daemon", "SYN_DROPPED received; resetting gesture state");
                        engine.reset();
                    },
                    &err);

                if (res == ReadResult::DeviceLost || res == ReadResult::Error) {
                    log_warn("daemon", "Touchpad stream closed: " + err + "; switching to reconnect wait");
                    reader.close();
                    engine.reset();
                    last_reconnect_attempt = std::chrono::steady_clock::now();
                }
                continue;
            }

            // 5. Existing IPC client messages
            for (auto it = clients.begin(); it != clients.end();) {
                if (it->fd != pfd.fd) {
                    ++it;
                    continue;
                }
                char buf[512];
                const ssize_t n = ::read(it->fd, buf, sizeof(buf));
                if (n <= 0) {
                    const bool was_sub = it->subscribed;
                    ::close(it->fd);
                    it = clients.erase(it);
                    if (was_sub) {
                        maybe_clear_temp_dry_run();
                    }
                    break;
                }
                if (it->read_buf.size() + static_cast<size_t>(n) > kMaxClientBufferBytes) {
                    const bool was_sub = it->subscribed;
                    ::close(it->fd);
                    it = clients.erase(it);
                    if (was_sub) {
                        maybe_clear_temp_dry_run();
                    }
                    break;
                }
                it->read_buf.append(buf, static_cast<size_t>(n));
                size_t nl = std::string::npos;
                while ((nl = it->read_buf.find('\n')) != std::string::npos) {
                    const std::string line = it->read_buf.substr(0, nl);
                    it->read_buf.erase(0, nl + 1);
                    const auto doc = QJsonDocument::fromJson(QByteArray::fromStdString(line));
                    const QString cmd = doc.object().value("cmd").toString();

                    if (cmd == "status") {
                        write_line_nonblocking(it->fd,
                                               build_status_json(cfg, reader, pad_width_mm, pad_height_mm,
                                                                 cfg_path, last_gesture, runtime_paused, temp_dry_run));
                    } else if (cmd == "pause") {
                        runtime_paused = true;
                        cfg.general.paused = true;
                        engine.update_config(cfg);
                        write_line_nonblocking(it->fd, R"({"ok":true,"paused":true})");
                        broadcast_subscribers(build_status_json(cfg, reader, pad_width_mm, pad_height_mm,
                                                                cfg_path, last_gesture, runtime_paused, temp_dry_run));
                    } else if (cmd == "resume") {
                        runtime_paused = false;
                        cfg.general.paused = false;
                        engine.update_config(cfg);
                        write_line_nonblocking(it->fd, R"({"ok":true,"paused":false})");
                        broadcast_subscribers(build_status_json(cfg, reader, pad_width_mm, pad_height_mm,
                                                                cfg_path, last_gesture, runtime_paused, temp_dry_run));
                    } else if (cmd == "set_dry_run") {
                        temp_dry_run = doc.object().value("value").toBool(false);
                        Config eff = cfg;
                        if (options.dry_run_override || temp_dry_run) eff.general.dry_run = true;
                        dispatcher.update_config(eff);
                        write_line_nonblocking(it->fd, temp_dry_run ? R"({"ok":true,"dry_run":true})"
                                                                    : R"({"ok":true,"dry_run":false})");
                    } else if (cmd == "reload") {
                        reload_config();
                        write_line_nonblocking(it->fd, R"({"ok":true})");
                    } else if (cmd == "subscribe") {
                        it->subscribed = true;
                        write_line_nonblocking(it->fd,
                                               build_status_json(cfg, reader, pad_width_mm, pad_height_mm,
                                                                 cfg_path, last_gesture, runtime_paused, temp_dry_run));
                    } else {
                        write_line_nonblocking(it->fd, R"({"ok":false,"error":"unknown_command"})");
                    }
                }
                ++it;
                break;
            }
        }
    }

    // Graceful cleanup of every resource
    for (auto& c : clients) ::close(c.fd);
    reader.close();
    if (ipc_fd >= 0) {
        ::close(ipc_fd);
        ::unlink(sock_path.c_str());
    }
    if (inotify_fd >= 0) ::close(inotify_fd);
    ::close(sig_fd);
    return 0;
}

}  // namespace asg
