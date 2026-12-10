#include "actions/media_controller.h"

#include "core/logger.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QVariantMap>

#include <algorithm>
#include <vector>

namespace asg {

namespace {

std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

QVariant get_dbus_property(const QString& service, const QString& iface_name, const QString& prop) {
    QDBusMessage msg = QDBusMessage::createMethodCall(
        service,
        QStringLiteral("/org/mpris/MediaPlayer2"),
        QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("Get"));
    msg << iface_name << prop;
    QDBusMessage reply = QDBusConnection::sessionBus().call(msg, QDBus::Block, 300);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
        return {};
    }
    return reply.arguments().first().value<QDBusVariant>().variant();
}

}  // namespace

std::optional<std::string> MprisMediaController::select_player_service(const std::string& preferred_player) {
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected() || !bus.interface()) return std::nullopt;

    QDBusReply<QStringList> names_reply = bus.interface()->registeredServiceNames();
    if (!names_reply.isValid()) return std::nullopt;

    std::vector<std::string> players;
    for (const QString& name : names_reply.value()) {
        if (name.startsWith(QStringLiteral("org.mpris.MediaPlayer2."))) {
            players.push_back(name.toStdString());
        }
    }
    if (players.empty()) return std::nullopt;

    // 1. Honor explicit user preference if present
    if (!preferred_player.empty()) {
        const std::string needle = to_lower(preferred_player);
        for (const auto& svc : players) {
            if (to_lower(svc).find(needle) != std::string::npos) {
                return svc;
            }
        }
    }

    // 2. Prefer actively Playing player
    std::string paused_candidate;
    for (const auto& svc : players) {
        const QString status =
            get_dbus_property(QString::fromStdString(svc),
                              QStringLiteral("org.mpris.MediaPlayer2.Player"),
                              QStringLiteral("PlaybackStatus"))
                .toString();
        if (status == QStringLiteral("Playing")) {
            return svc;
        }
        if (status == QStringLiteral("Paused") && paused_candidate.empty()) {
            paused_candidate = svc;
        }
    }

    if (!paused_candidate.empty()) return paused_candidate;
    return players.front();
}

MediaFeedback MprisMediaController::read_metadata(const std::string& service) {
    MediaFeedback fb;
    const QString qsvc = QString::fromStdString(service);

    const QString identity =
        get_dbus_property(qsvc, QStringLiteral("org.mpris.MediaPlayer2"), QStringLiteral("Identity"))
            .toString();
    fb.player_name = identity.isEmpty() ? service : identity.toStdString();

    fb.status = get_dbus_property(qsvc,
                                  QStringLiteral("org.mpris.MediaPlayer2.Player"),
                                  QStringLiteral("PlaybackStatus"))
                    .toString()
                    .toStdString();

    const QVariant meta_var = get_dbus_property(qsvc,
                                                QStringLiteral("org.mpris.MediaPlayer2.Player"),
                                                QStringLiteral("Metadata"));
    QVariantMap meta;
    if (meta_var.canConvert<QVariantMap>()) {
        meta = meta_var.toMap();
    } else if (meta_var.canConvert<QDBusArgument>()) {
        const auto arg = meta_var.value<QDBusArgument>();
        arg >> meta;
    }

    fb.title = meta.value(QStringLiteral("xesam:title")).toString().toStdString();
    const QStringList artists = meta.value(QStringLiteral("xesam:artist")).toStringList();
    if (!artists.isEmpty()) {
        fb.artist = artists.first().toStdString();
    }
    return fb;
}

std::optional<MediaFeedback> MprisMediaController::invoke_player_method(const std::string& method,
                                                                        const std::string& preferred_player) {
    const auto svc = select_player_service(preferred_player);
    if (!svc.has_value()) {
        log_debug("media", "No active MPRIS media player found on session D-Bus");
        return std::nullopt;
    }

    QDBusMessage msg = QDBusMessage::createMethodCall(
        QString::fromStdString(*svc),
        QStringLiteral("/org/mpris/MediaPlayer2"),
        QStringLiteral("org.mpris.MediaPlayer2.Player"),
        QString::fromStdString(method));

    QDBusMessage reply = QDBusConnection::sessionBus().call(msg, QDBus::Block, 500);
    if (reply.type() == QDBusMessage::ErrorMessage) {
        log_warn("media", "MPRIS " + method + " failed on " + *svc + ": " +
                              reply.errorMessage().toStdString());
        return std::nullopt;
    }

    return read_metadata(*svc);
}

std::optional<MediaFeedback> MprisMediaController::next(const std::string& preferred_player) {
    return invoke_player_method("Next", preferred_player);
}

std::optional<MediaFeedback> MprisMediaController::previous(const std::string& preferred_player) {
    return invoke_player_method("Previous", preferred_player);
}

std::optional<MediaFeedback> MprisMediaController::play_pause(const std::string& preferred_player) {
    return invoke_player_method("PlayPause", preferred_player);
}

}  // namespace asg
