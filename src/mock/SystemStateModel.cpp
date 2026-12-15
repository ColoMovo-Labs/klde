// SPDX-License-Identifier: GPL-3.0-or-later
#include "SystemStateModel.h"
#include "../i18n/LocaleVoiceModel.h"
#include "../theme/WallpaperTheme.h"
#include <QDateTime>
#include <QFile>
#include <QJSValue>
#include <QJsonDocument>
#include <QResource>
#include <cmath>
#include <utility>

static void initializeMockData() { Q_INIT_RESOURCE(klde_mock_data); }
static void releaseMockData() { Q_CLEANUP_RESOURCE(klde_mock_data); }
namespace {
QVariantMap catalog() {
    QFile file(QStringLiteral(":/src/mock/scenarios.json"));
    return file.open(QIODevice::ReadOnly)
               ? QJsonDocument::fromJson(file.readAll()).toVariant().toMap()
               : QVariantMap{};
}
} // namespace
namespace klde {
SystemStateModel::SystemStateModel(QObject *parent) : QObject(parent) {
    initializeMockData();
    m_baseline = catalog().value("baseline").toMap();
    m_snapshot = m_baseline;
}
SystemStateModel::~SystemStateModel() { releaseMockData(); }
QVariant SystemStateModel::lookup(const QVariantMap &map, const QString &path) {
    QVariant current = map;
    for (const auto &part : path.split('.'))
        current = current.toMap().value(part);
    return current;
}
void SystemStateModel::assign(QVariantMap &map, const QString &path, const QVariant &value) {
    const auto dot = path.indexOf('.');
    if (dot < 0) {
        map.insert(path, value);
        return;
    }
    const auto key = path.left(dot);
    auto child = map.value(key).toMap();
    assign(child, path.mid(dot + 1), value);
    map.insert(key, child);
}
QVariant SystemStateModel::value(const QString &path) const { return lookup(m_snapshot, path); }
QVariantMap SystemStateModel::alerts() const {
    const int battery = value("battery.percent").toInt();
    const int temperature = value("cpu.temperature").toInt();
    return {{"battery", !value("capabilities.battery").toBool()               ? 0
                        : battery <= 5 && !value("battery.charging").toBool() ? 2
                        : battery < 20                                        ? 1
                                                                              : 0},
            {"temperature", !value("capabilities.sensors").toBool() ? 0
                            : temperature >= 92                     ? 2
                            : temperature >= 78                     ? 1
                                                                    : 0},
            {"cpu", value("cpu.usage").toInt() >= 85 ? 1 : 0},
            {"network",
             (value("network.enabled").toBool() || value("network.connected").toBool()) &&
                     (!value("network.internet").toBool() || value("network.strength").toInt() < 30)
                 ? 1
                 : 0},
            {"input", value("input.available").toBool() ? 0 : 1}};
}
bool SystemStateModel::valid(const QString &path, const QVariant &value) const {
    const auto original = lookup(m_baseline, path);
    if (!original.isValid())
        return false;
    const QMap<QString, QStringList> choices{
        {"temporal.phase",
         {"auto", "clear-morning", "cloudy-day", "sunset", "rainy-evening", "starry-night",
          "moonlit-night"}},
        {"wallpaperEffects.mode", {"normal", "depth", "soft-blur"}},
        {"wallpaperEffects.cacheState", {"empty", "ready", "failed"}},
        {"wallpaperEffects.quality", {"power-saver", "standard", "refined"}},
        {"wallpaperEffects.cachedWallpaper", {"snow", "abstract", "quiet", "kemono"}},
        {"locale", {"zh_CN", "en"}},
        {"powerScene", {"performance", "balanced", "power-saver"}},
        {"powerProfile", {"performance", "balanced", "power-saver"}},
        {"input.currentId", {"pinyin", "keyboard-us"}},
        {"weather.condition",
         {"clear", "partly-cloudy", "cloudy", "rain", "thunderstorm", "snow", "fog", "extreme-heat",
          "extreme-cold"}},
        {"activeApp",
         {"desktop", "files", "web", "terminal", "notes", "music", "settings", "android-sketch"}},
        {"policy.cpu", {"performance", "balanced", "efficient"}},
        {"policy.gpu", {"integrated", "hybrid", "discrete"}},
        {"policy.brightness", {"manual", "adaptive", "dim"}},
        {"audio.output", {"speakers", "headphones", "bluetooth"}}};
    if (choices.contains(path))
        return value.metaType().id() == QMetaType::QString &&
               choices.value(path).contains(value.toString());
    if (path == "voice") {
        if (value.metaType().id() != QMetaType::QString)
            return false;
        const auto v = value.toString();
        return v == "standard" || v == "cute" || LocaleVoiceModel::installedVoiceIds().contains(v);
    }
    if (path == "appearance.wallpaper") {
        if (value.metaType().id() != QMetaType::QString)
            return false;
        const auto w = value.toString();
        return QStringList{"snow", "abstract", "quiet", "kemono", "custom"}.contains(w) ||
               WallpaperTheme::installedThemeIds().contains(w);
    }
    if (path == "time")
        return value.metaType().id() == QMetaType::QString &&
               QDateTime::fromString(value.toString(), Qt::ISODate).isValid();
    if (path == "workspaces.layouts") {
        if (value.metaType().id() != QMetaType::QVariantList || value.toList().size() != 5)
            return false;
        for (const auto &layout : value.toList()) {
            const auto type = layout.metaType().id();
            const auto number = layout.toDouble();
            if ((type != QMetaType::Int && type != QMetaType::Double &&
                 type != QMetaType::LongLong) ||
                !std::isfinite(number) || std::floor(number) != number || number < 0 || number > 3)
                return false;
        }
        return true;
    }
    if (original.metaType().id() == QMetaType::Bool)
        return value.metaType().id() == QMetaType::Bool;
    if (original.canConvert<double>() && original.metaType().id() != QMetaType::QString) {
        const bool numeric = value.metaType().id() == QMetaType::Int ||
                             value.metaType().id() == QMetaType::Double ||
                             value.metaType().id() == QMetaType::LongLong;
        const double number = value.toDouble();
        const int maximum =
            path == "wallpaperEffects.blurStrength" || path == "wallpaperEffects.lockBlurStrength"
                ? 3
            : path == "cpu.temperature" || path == "gpu.temperature" ? 120
            : path == "policy.refreshRate"                           ? 240
            : path == "notifications.count"                          ? 100
            : path == "workspaces.active"                            ? 5
                                                                     : 100;
        const int minimum = path == "weather.temperature" ? -60
                            : path == "workspaces.active" ? 1
                                                          : 0;
        return numeric && std::isfinite(number) && std::floor(number) == number &&
               number >= minimum && number <= maximum;
    }
    // Free text (SSIDs, media titles) is bounded; live sources truncate first.
    return value.metaType().id() == QMetaType::QString && value.toString().size() <= 256;
}
bool SystemStateModel::requestValue(const QString &path, const QVariant &input) {
    // QML arrays arrive inside QJSValue when an invokable accepts QVariant.
    // Convert the value, then apply the same strict schema as native callers.
    const QVariant newValue = input.metaType() == QMetaType::fromType<QJSValue>()
                                  ? input.value<QJSValue>().toVariant()
                                  : input;
    if (!valid(path, newValue))
        return false;
    if (m_live.contains(path)) {
        const auto writer = m_writers.value(path);
        return writer && writer(newValue);
    }
    const QMap<QString, QString> needs{
        {"battery.percent", "battery"},       {"cpu.temperature", "sensors"},
        {"audio.microphone", "microphone"},   {"audio.microphoneMuted", "microphone"},
        {"bluetooth.enabled", "bluetooth"},
        {"brightness", "brightness"},         {"policy.frequency", "cpuPolicy"},
        {"policy.cpu", "cpuPolicy"},          {"policy.gpu", "gpuPolicy"},
        {"policy.refreshRate", "refreshRate"}};
    if (needs.contains(path) && !value("capabilities." + needs.value(path)).toBool())
        return false;
    if (path == "waydroid.running" && newValue.toBool() && !value("waydroid.available").toBool())
        return false;
    if (path == "policy.gpu" && newValue != "integrated" &&
        !value("capabilities.discreteGpu").toBool())
        return false;
    if (value(path) == newValue)
        return true;
    assign(m_snapshot, path, newValue);
    if (path == "appearance.focus" && newValue.toBool())
        assign(m_snapshot, "appearance.ambient", true);
    if (path == "appearance.ambient" && !newValue.toBool())
        assign(m_snapshot, "appearance.focus", false);
    if (path == "waydroid.available" && !newValue.toBool())
        assign(m_snapshot, "waydroid.running", false);
    if (path == "policy.gpu")
        assign(m_snapshot, "policy.discreteEnabled", newValue != "integrated");
    if (path == "network.enabled") {
        assign(m_snapshot, "network.connected", newValue.toBool());
        assign(m_snapshot, "network.internet", newValue.toBool());
    }
    if (path == "bluetooth.enabled" && !newValue.toBool())
        assign(m_snapshot, "bluetooth.connectedDevices", 0);
    emit changed();
    emit valueEdited(path);
    return true;
}
bool SystemStateModel::replacePreview(const QVariantMap &snapshot) {
    // Scenario files are trusted resources; validate every leaf before publication.
    const auto visit = [this](const auto &self, const QVariantMap &map,
                              const QString &prefix) -> bool {
        for (auto it = map.cbegin(); it != map.cend(); ++it) {
            const auto path = prefix.isEmpty() ? it.key() : prefix + '.' + it.key();
            if (it.value().metaType().id() == QMetaType::QVariantMap) {
                if (it.value().toMap().keys() != lookup(m_baseline, path).toMap().keys() ||
                    !self(self, it.value().toMap(), path))
                    return false;
            } else if (!valid(path, it.value()))
                return false;
        }
        return true;
    };
    if (snapshot.keys() != m_baseline.keys() || !visit(visit, snapshot, {}))
        return false;
    m_snapshot = snapshot;
    for (auto it = m_live.cbegin(); it != m_live.cend(); ++it)
        assign(m_snapshot, it.key(), it.value());
    emit changed();
    return true;
}
void SystemStateModel::setLiveWriter(const QString &path, const LiveWriter &writer) {
    m_writers.insert(path, writer);
}
bool SystemStateModel::publishLive(const QString &path, const QVariant &value) {
    // Native engine identifiers are not limited to the two Visual Lab fixtures.
    // User/mock edits still go through the stricter catalog validation above.
    const bool inputId = path == "input.currentId" && value.metaType().id() == QMetaType::QString &&
                         value.toString().size() <= 256 && !value.toString().contains(QChar::Null);
    if (!inputId && !valid(path, value))
        return false;
    const bool pinned = m_live.contains(path);
    if (pinned && m_live.value(path) == value)
        return true;
    m_live.insert(path, value);
    assign(m_snapshot, path, value);
    emit changed();
    return true;
}
bool SystemStateModel::advanceMinutes(int minutes) {
    if (minutes < 1 || minutes > 60)
        return false;
    return requestValue(QStringLiteral("time"),
                        QDateTime::fromString(value("time").toString(), Qt::ISODate)
                            .addSecs(qint64{60} * minutes)
                            .toString(Qt::ISODate));
}
MockScenarioManager::MockScenarioManager(SystemStateModel *state, QObject *parent)
    : QObject(parent), m_state(state), m_scenarios(catalog().value("scenarios").toList()) {
    apply(QStringLiteral("laptop-balanced"));
}
bool MockScenarioManager::apply(const QString &id) {
    for (const auto &entry : m_scenarios) {
        const auto scenario = entry.toMap();
        if (scenario.value("id").toString() != id)
            continue;
        auto next = m_state->baseline();
        const auto overrides = scenario.value("overrides").toMap();
        for (auto it = overrides.cbegin(); it != overrides.cend(); ++it) {
            if (!m_state->valid(it.key(), it.value()))
                return false;
            SystemStateModel::assign(next, it.key(), it.value());
        }
        if (!m_state->replacePreview(next))
            return false;
        m_active = id;
        emit applied();
        return true;
    }
    return false;
}
} // namespace klde
