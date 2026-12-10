#include "actions/hyprland_controller.h"

#include "core/logger.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <set>

namespace asg {

namespace {
constexpr size_t kMaxHyprResponseBytes = 1024 * 1024;

bool has_control_chars(const std::string& s) {
    return std::any_of(s.begin(), s.end(), [](unsigned char c) {
        return c == '\r' || c == '\n' || c == '\0';
    });
}
}  // namespace

std::optional<std::string> HyprlandController::socket_path() const {
    const char* sig = std::getenv("HYPRLAND_INSTANCE_SIGNATURE");
    const char* runtime = std::getenv("XDG_RUNTIME_DIR");
    if (!sig || !*sig || !runtime || !*runtime) return std::nullopt;
    return std::string(runtime) + "/hypr/" + sig + "/.socket.sock";
}

bool HyprlandController::is_available() const {
    return socket_path().has_value();
}

std::optional<std::string> HyprlandController::send_command(const std::string& command) const {
    const auto path = socket_path();
    if (!path.has_value()) return std::nullopt;

    const int fd = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) return std::nullopt;

    struct timeval tv{};
    tv.tv_sec = 0;
    tv.tv_usec = 350000;  // 350ms bound so gesture loop never blocks
    ::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    ::setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

    struct sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    if (path->size() >= sizeof(addr.sun_path)) {
        ::close(fd);
        return std::nullopt;
    }
    std::strncpy(addr.sun_path, path->c_str(), sizeof(addr.sun_path) - 1);

    if (::connect(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) != 0) {
        ::close(fd);
        return std::nullopt;
    }

    size_t sent = 0;
    while (sent < command.size()) {
        const ssize_t n = ::send(fd, command.data() + sent, command.size() - sent, MSG_NOSIGNAL);
        if (n < 0) {
            if (errno == EINTR) continue;
            ::close(fd);
            return std::nullopt;
        }
        if (n == 0) {
            ::close(fd);
            return std::nullopt;
        }
        sent += static_cast<size_t>(n);
    }

    std::string response;
    char buf[1024];
    while (response.size() < kMaxHyprResponseBytes) {
        const ssize_t n = ::read(fd, buf, sizeof(buf));
        if (n < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if (n == 0) break;
        response.append(buf, static_cast<size_t>(n));
    }

    ::close(fd);
    return response;
}

bool HyprlandController::dispatch(const std::string& dispatcher, const std::string& args) {
    if (dispatcher.empty() || has_control_chars(dispatcher) || has_control_chars(args) ||
        dispatcher.find(' ') != std::string::npos || dispatcher.find('\t') != std::string::npos) {
        log_warn("hyprland", "Rejected invalid Hyprland dispatcher or control characters in arguments");
        return false;
    }
    const std::string cmd = args.empty() ? ("dispatch " + dispatcher)
                                         : ("dispatch " + dispatcher + " " + args);
    const auto resp = send_command(cmd);
    if (!resp.has_value()) {
        log_debug("hyprland", "Socket command failed: " + cmd);
        return false;
    }
    return resp->find("ok") == 0;
}

std::optional<std::string> HyprlandController::active_window_class() {
    const auto resp = send_command("j/activewindow");
    if (!resp.has_value() || resp->empty()) return std::nullopt;

    const auto doc = QJsonDocument::fromJson(QByteArray::fromStdString(*resp));
    if (!doc.isObject()) return std::nullopt;
    const QString cls = doc.object().value(QStringLiteral("class")).toString();
    if (cls.isEmpty()) return std::nullopt;
    return cls.toStdString();
}

std::vector<std::string> HyprlandController::open_window_classes() {
    const auto resp = send_command("j/clients");
    if (!resp.has_value() || resp->empty()) return {};

    const auto doc = QJsonDocument::fromJson(QByteArray::fromStdString(*resp));
    if (!doc.isArray()) return {};

    std::set<std::string> unique_classes;
    for (const auto& item : doc.array()) {
        if (!item.isObject()) continue;
        const QString cls = item.toObject().value(QStringLiteral("class")).toString().trimmed();
        if (cls.isEmpty() || cls == QStringLiteral("asus-smart-gesture")) continue;
        unique_classes.insert(cls.toStdString());
    }
    return {unique_classes.begin(), unique_classes.end()};
}

int HyprlandController::window_rounding() {
    const auto resp = send_command("j/getoption decoration:rounding");
    if (!resp.has_value() || resp->empty()) return 0;

    const auto doc = QJsonDocument::fromJson(QByteArray::fromStdString(*resp));
    if (!doc.isObject()) return 0;
    return doc.object().value(QStringLiteral("int")).toInt(0);
}

}  // namespace asg
