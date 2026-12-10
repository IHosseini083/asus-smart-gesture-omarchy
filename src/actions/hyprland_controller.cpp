#include "actions/hyprland_controller.h"

#include "core/logger.h"

#include <QJsonDocument>
#include <QJsonObject>

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <cstdlib>
#include <cstring>

namespace asg {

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
        const ssize_t n = ::write(fd, command.data() + sent, command.size() - sent);
        if (n <= 0) {
            ::close(fd);
            return std::nullopt;
        }
        sent += static_cast<size_t>(n);
    }

    std::string response;
    char buf[1024];
    while (true) {
        const ssize_t n = ::read(fd, buf, sizeof(buf));
        if (n <= 0) break;
        response.append(buf, static_cast<size_t>(n));
    }

    ::close(fd);
    return response;
}

bool HyprlandController::dispatch(const std::string& dispatcher, const std::string& args) {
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

int HyprlandController::window_rounding() {
    const auto resp = send_command("j/getoption decoration:rounding");
    if (!resp.has_value() || resp->empty()) return 0;

    const auto doc = QJsonDocument::fromJson(QByteArray::fromStdString(*resp));
    if (!doc.isObject()) return 0;
    return doc.object().value(QStringLiteral("int")).toInt(0);
}

}  // namespace asg
