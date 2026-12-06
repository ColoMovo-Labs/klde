// SPDX-License-Identifier: GPL-3.0-or-later
#include "MprisSource.h"
#include "mock/SystemStateModel.h"
#include "theme/MaterialPalette.h"
#include <QDBusArgument>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusVariant>
#include <QFileInfo>
#include <QImageReader>
#include <QTimer>
#include <QUrl>
#include <algorithm>
#include <utility>

namespace {
const QString &busService() {
    static const QString value = QStringLiteral("org.freedesktop.DBus");
    return value;
}
const QString &prefix() {
    static const QString value = QStringLiteral("org.mpris.MediaPlayer2.");
    return value;
}
const QString &playerPath() {
    static const QString value = QStringLiteral("/org/mpris/MediaPlayer2");
    return value;
}
const QString &playerInterface() {
    static const QString value = QStringLiteral("org.mpris.MediaPlayer2.Player");
    return value;
}
const QString &propertiesInterface() {
    static const QString value = QStringLiteral("org.freedesktop.DBus.Properties");
    return value;
}

QVariantMap asMap(const QVariant &value) {
    if (value.canConvert<QDBusArgument>())
        return qdbus_cast<QVariantMap>(value.value<QDBusArgument>());
    return value.toMap();
}

QString bounded(const QString &raw) {
    QString result;
    for (const QChar c : raw) {
        if (c.isPrint())
            result.append(c);
        if (result.size() >= 120)
            break;
    }
    return result.trimmed();
}
} // namespace

namespace klde {
MprisSource::MprisSource(SystemStateModel *state, QDBusConnection bus, QObject *parent)
    : QObject(parent), m_state(state), m_bus(std::move(bus)) {
    m_positionTimer.setInterval(1000);
    connect(&m_positionTimer, &QTimer::timeout, this, &MprisSource::queryPosition);
}

QString MprisSource::title(const QVariant &metadata) {
    return bounded(asMap(metadata).value(QStringLiteral("xesam:title")).toString());
}

QString MprisSource::artist(const QVariant &metadata) {
    const auto value = asMap(metadata).value(QStringLiteral("xesam:artist"));
    const QStringList artists = value.canConvert<QDBusArgument>()
                                    ? qdbus_cast<QStringList>(value.value<QDBusArgument>())
                                    : value.toStringList();
    return bounded(artists.join(QStringLiteral(", ")));
}

void MprisSource::start() {
    publish();
    m_state->publishLive(QStringLiteral("media.artwork"), QString());
    m_state->publishLive(QStringLiteral("media.artworkSeed"), QString());
    m_state->setLiveWriter(QStringLiteral("media.playing"), [this](const QVariant &value) {
        const auto player = m_players.value(m_current);
        return value.toBool() ? player.canPlay && call(QStringLiteral("Play"))
                              : player.canPause && call(QStringLiteral("Pause"));
    });
    m_bus.connect(busService(), QStringLiteral("/org/freedesktop/DBus"), busService(),
                  QStringLiteral("NameOwnerChanged"), this,
                  SLOT(nameOwnerChanged(QString, QString, QString)));
    // Any sender: the unique owner is matched against the known players.
    m_bus.connect(QString(), playerPath(), propertiesInterface(),
                  QStringLiteral("PropertiesChanged"), this, SLOT(propertiesChanged(QDBusMessage)));
    m_bus.connect(QString(), playerPath(), playerInterface(), QStringLiteral("Seeked"), this,
                  SLOT(seeked(QDBusMessage)));
    invoke(QDBusMessage::createMethodCall(busService(), QStringLiteral("/org/freedesktop/DBus"),
                                          busService(), QStringLiteral("ListNames")),
           [this](const QDBusMessage &reply) {
               if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty())
                   return;
               for (const auto &name : reply.arguments().constFirst().toStringList())
                   if (name.startsWith(prefix()))
                       add(name);
           });
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): D-Bus signal order.
void MprisSource::nameOwnerChanged(const QString &name, const QString &oldOwner,
                                   const QString &newOwner) {
    if (!name.startsWith(prefix()))
        return;
    if (!oldOwner.isEmpty()) {
        m_players.remove(name);
        m_owners.remove(oldOwner);
    }
    if (!newOwner.isEmpty())
        add(name);
        publish();
}

void MprisSource::add(const QString &service) {
    m_players.insert(service, Player{});
    invoke(QDBusMessage::createMethodCall(busService(), QStringLiteral("/org/freedesktop/DBus"),
                                          busService(), QStringLiteral("GetNameOwner"))
               << service,
           [this, service](const QDBusMessage &reply) {
               if (reply.type() == QDBusMessage::ReplyMessage && !reply.arguments().isEmpty())
                   m_owners.insert(reply.arguments().constFirst().toString(), service);
           });
    auto message = QDBusMessage::createMethodCall(service, playerPath(), propertiesInterface(),
                                                  QStringLiteral("GetAll"));
    message << playerInterface();
    invoke(message, [this, service](const QDBusMessage &reply) {
        if (reply.type() == QDBusMessage::ReplyMessage && !reply.arguments().isEmpty())
            update(service, asMap(reply.arguments().constFirst()));
    });
}

void MprisSource::propertiesChanged(const QDBusMessage &message) {
    const auto service = m_owners.value(message.service());
    const auto arguments = message.arguments();
    if (service.isEmpty() || arguments.size() < 2 ||
        arguments.at(0).toString() != playerInterface())
        return;
    update(service, asMap(arguments.at(1)));
}

void MprisSource::seeked(const QDBusMessage &message) {
    auto player = m_players.find(m_owners.value(message.service()));
    if (player == m_players.end() || message.signature() != "x")
        return;
    player->position = message.arguments().constFirst().toLongLong();
    ++player->positionRevision;
    publish();
}

void MprisSource::update(const QString &service, const QVariantMap &changed) {
    auto it = m_players.find(service);
    if (it == m_players.end())
        return;
    if (changed.contains(QStringLiteral("PlaybackStatus"))) {
        const auto status = changed.value(QStringLiteral("PlaybackStatus")).toString();
        if (status == QLatin1String("Playing") && it->status != status)
            it->playingSince = ++m_sequence;
        it->status = status;
    }
    if (changed.contains(QStringLiteral("Metadata"))) {
        it->metadata = changed.value(QStringLiteral("Metadata"));
        const auto metadata = asMap(it->metadata);
        const auto trackId = metadata.value(QStringLiteral("mpris:trackid")).value<QDBusObjectPath>().path();
        if (it->trackId != trackId) {
            it->position = -1;
            ++it->positionRevision;
        }
        it->trackId = trackId;
        it->length = metadata.value(QStringLiteral("mpris:length")).toLongLong();
    }
    if (changed.contains(QStringLiteral("Position"))) {
        it->position = changed.value(QStringLiteral("Position")).toLongLong();
        ++it->positionRevision;
    }
    it->canPlay = changed.value(QStringLiteral("CanPlay"), it->canPlay).toBool();
    it->canPause = changed.value(QStringLiteral("CanPause"), it->canPause).toBool();
    it->canSeek = changed.value(QStringLiteral("CanSeek"), it->canSeek).toBool();
    it->canGoPrevious = changed.value(QStringLiteral("CanGoPrevious"), it->canGoPrevious).toBool();
    it->canGoNext = changed.value(QStringLiteral("CanGoNext"), it->canGoNext).toBool();
    publish();
}

void MprisSource::publish() {
    // Most recently started player that is playing, else the most recent one.
    QString chosen;
    quint64 best = 0;
    bool playing = false;
    for (auto it = m_players.cbegin(); it != m_players.cend(); ++it) {
        const bool isPlaying = it->status == QLatin1String("Playing");
        const bool preferredTie = it->playingSince == best &&
                                  (it.key() == m_current || (chosen != m_current && it.key() < chosen));
        if (chosen.isEmpty() || (isPlaying && !playing) ||
            (isPlaying == playing && (it->playingSince > best || preferredTie))) {
            chosen = it.key();
            best = it->playingSince;
            playing = isPlaying;
        }
    }
    const auto player = m_players.value(chosen);
    const bool trackChanged = chosen != m_current || player.trackId != m_currentTrack;
    m_current = chosen;
    m_currentTrack = player.trackId;
    if (trackChanged)
        ++m_trackGeneration;
    const bool progressKnown = player.length > 0 && player.position >= 0;
    const auto progress = progressKnown
                              ? qRound(std::clamp(static_cast<double>(player.position) /
                                                    static_cast<double>(player.length), 0.0, 1.0) * 100)
                              : 0;
    m_state->publishLive(QStringLiteral("media.available"), !chosen.isEmpty());
    m_state->publishLive(QStringLiteral("media.playing"), playing);
    m_state->publishLive(QStringLiteral("media.title"), title(player.metadata));
    m_state->publishLive(QStringLiteral("media.artist"), artist(player.metadata));
    m_state->publishLive(QStringLiteral("media.progress"), progress);
    m_state->publishLive(QStringLiteral("media.progressKnown"), progressKnown);
    m_state->publishLive(QStringLiteral("media.canSeek"),
                         progressKnown && player.canSeek && !player.trackId.isEmpty() &&
                             player.trackId != QLatin1String("/org/mpris/MediaPlayer2/TrackList/NoTrack"));
    m_state->publishLive(QStringLiteral("media.canPlay"), player.canPlay);
    m_state->publishLive(QStringLiteral("media.canPause"), player.canPause);
    m_state->publishLive(QStringLiteral("media.canGoPrevious"), player.canGoPrevious);
    m_state->publishLive(QStringLiteral("media.canGoNext"), player.canGoNext);
    m_state->publishLive(QStringLiteral("media.trackToken"),
                         chosen.isEmpty() ? QString() : QString::number(m_trackGeneration));
    if (m_progressVisible) {
        const auto source = asMap(player.metadata).value(QStringLiteral("mpris:artUrl")).toString();
        if (source != m_artworkUrl) {
            m_artworkUrl = source;
            QString seed;
            const QUrl url(source);
            // Do not turn arbitrary player metadata into a network request.
            const auto path = url.toLocalFile();
            const QFileInfo file(path);
            if (source.size() <= 256 && url.isLocalFile() && url.host().isEmpty() &&
                file.isAbsolute() && file.isFile() && file.size() <= 8 * 1024 * 1024) {
                QImageReader reader(path);
                const auto size = reader.size();
                if (size.isValid() && size.width() <= 4096 && size.height() <= 4096) {
                    reader.setScaledSize(size.scaled(32, 32, Qt::KeepAspectRatio));
                    const auto image = reader.read();
                    if (!image.isNull())
                        seed = MaterialPalette::fromImage(image, QStringLiteral("tonal-spot")).seed;
                }
            }
            m_state->publishLive(QStringLiteral("media.artwork"),
                                 seed.isEmpty() ? QString() : source);
            m_state->publishLive(QStringLiteral("media.artworkSeed"), seed);
        }
    }
    if (m_progressVisible && !chosen.isEmpty() && player.length > 0) {
        if (!m_positionTimer.isActive())
            m_positionTimer.start();
        if (trackChanged)
            queryPosition();
    } else {
        m_positionTimer.stop();
    }
}

void MprisSource::setProgressVisible(bool visible) {
    m_progressVisible = visible;
    if (visible) {
        publish();
        queryPosition();
    } else {
        m_positionTimer.stop();
    }
}

void MprisSource::queryPosition() {
    const auto player = m_players.value(m_current);
    if (!m_progressVisible || m_current.isEmpty() || m_positionPending || player.length <= 0)
        return;
    m_positionPending = true;
    auto request = QDBusMessage::createMethodCall(m_current, playerPath(), propertiesInterface(),
                                                  QStringLiteral("Get"));
    request << playerInterface() << QStringLiteral("Position");
    invoke(request, [this, generation = m_trackGeneration, revision = player.positionRevision](
                        const QDBusMessage &reply) {
        m_positionPending = false;
        auto player = m_players.find(m_current);
        if (generation != m_trackGeneration || player == m_players.end() ||
            revision != player->positionRevision || reply.signature() != "v")
            return;
        player->position = reply.arguments().constFirst().value<QDBusVariant>().variant().toLongLong();
        publish();
    });
}

bool MprisSource::previous() {
    return m_players.value(m_current).canGoPrevious && call(QStringLiteral("Previous"));
}

bool MprisSource::next() {
    return m_players.value(m_current).canGoNext && call(QStringLiteral("Next"));
}

bool MprisSource::seek(const QString &trackToken, int percent) {
    if (trackToken != QString::number(m_trackGeneration) || percent < 0 || percent > 100 ||
        !m_state->value(QStringLiteral("media.canSeek")).toBool())
        return false;
    const auto player = m_players.value(m_current);
    const qint64 position = (player.length / 100) * percent + (player.length % 100) * percent / 100;
    auto request = QDBusMessage::createMethodCall(m_current, playerPath(), playerInterface(),
                                                  QStringLiteral("SetPosition"));
    request << QVariant::fromValue(QDBusObjectPath(player.trackId)) << position;
    invoke(request, [this](const QDBusMessage &) { queryPosition(); });
    return true;
}

bool MprisSource::call(const QString &method) {
    if (m_current.isEmpty())
        return false;
    invoke(QDBusMessage::createMethodCall(m_current, playerPath(), playerInterface(), method),
           [](const QDBusMessage &) {});
    return true;
}

void MprisSource::invoke(const QDBusMessage &message,
                         std::function<void(const QDBusMessage &)> handler) {
    auto pending = std::make_unique<QDBusPendingCallWatcher>(m_bus.asyncCall(message, 2000));
    auto *watcher = pending.get();
    m_pending.push_back(std::move(pending));
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            [this, handler = std::move(handler)](QDBusPendingCallWatcher *finished) {
                const auto reply = finished->reply();
                QTimer::singleShot(0, this, [this, finished] {
                    std::erase_if(m_pending, [finished](const auto &entry) {
                        return entry.get() == finished;
                    });
                });
                handler(reply);
            });
}
} // namespace klde
