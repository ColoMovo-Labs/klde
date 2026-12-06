// SPDX-License-Identifier: GPL-3.0-or-later
#include "StatusModuleRegistry.h"
#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QResource>
#include <QSet>
#include <QStringList>
#include <algorithm>
static void initializeModules() { Q_INIT_RESOURCE(klde_mock_data); }
static void releaseModules() { Q_CLEANUP_RESOURCE(klde_mock_data); }
namespace klde {
StatusModuleRegistry::StatusModuleRegistry(QObject *parent) : QObject(parent) {
    initializeModules();
    reset();
}
StatusModuleRegistry::~StatusModuleRegistry() { releaseModules(); }
QString StatusModuleRegistry::saveLayout() const {
    QJsonArray layout;
    for (const auto &item : m_modules) {
        const auto module = item.toMap();
        layout.append(QJsonObject{{"id", module.value("id").toString()},
                                  {"enabled", module.value("enabled").toBool()},
                                  {"section", module.value("section").toInt()}});
    }
    return QString::fromUtf8(QJsonDocument(layout).toJson(QJsonDocument::Compact));
}
bool StatusModuleRegistry::restoreLayout(const QString &layout) {
    if (layout.isEmpty())
        return true;
    const auto document = QJsonDocument::fromJson(layout.toUtf8());
    if (!document.isArray() || document.array().size() > 64)
        return false;

    const QSet<QString> retired = {"launcher", "overview", "weather", "date"};
    QSet<QString> known;
    for (const auto &item : m_modules)
        known.insert(item.toMap().value("id").toString());

    // Legacy files contain "group"/"section" metadata that shouldn't override
    // canonical group structure, whereas modern saves without "group" store
    // full intra-section ordering and Left/Right section assignments.
    QHash<QString, bool> visibility;
    QHash<QString, int> sections;
    QStringList order;
    bool legacyFormat = false;
    for (const auto &item : document.array()) {
        const auto saved = item.toObject();
        const auto id = saved.value("id").toString();
        if ((!known.contains(id) && !retired.contains(id)) || visibility.contains(id) ||
            !saved.value("enabled").isBool())
            return false;
        if (saved.contains("group"))
            legacyFormat = true;
        visibility.insert(id, saved.value("enabled").toBool());
        if (!legacyFormat && saved.contains("section") && saved.value("section").isDouble()) {
            const int sec = saved.value("section").toInt(-1);
            if (sec == 0 || sec == 2)
                sections.insert(id, sec);
        }
        order.append(id);
    }
    for (auto &item : m_modules) {
        auto module = item.toMap();
        const auto id = module.value("id").toString();
        const bool required = module.value("required").toBool();
        if (visibility.contains(id) && !required)
            module["enabled"] = visibility.value(id);
        if (!legacyFormat && !required && module.value("section").toInt() != 1 &&
            sections.contains(id))
            module["section"] = sections.value(id);
        item = module;
    }
    const auto rank = [&order](const auto &item) {
        const auto position = order.indexOf(item.toMap().value("id").toString());
        return position < 0 ? order.size() : position;
    };
    if (legacyFormat) {
        const auto isTelemetry = [](const auto &item) {
            return item.toMap().value("group").toString() == "telemetry";
        };
        const auto first = std::find_if(m_modules.begin(), m_modules.end(), isTelemetry);
        const auto last = std::find_if_not(first, m_modules.end(), isTelemetry);
        std::stable_sort(first, last,
                         [&](const auto &a, const auto &b) { return rank(a) < rank(b); });
    } else {
        std::stable_sort(m_modules.begin(), m_modules.end(),
                         [&](const auto &a, const auto &b) { return rank(a) < rank(b); });
    }
    emit changed();
    return true;
}
void StatusModuleRegistry::reset() {
    QFile file(QStringLiteral(":/src/status/modules.json"));
    if (file.open(QIODevice::ReadOnly))
        m_modules = QJsonDocument::fromJson(file.readAll()).toVariant().toList();
    m_enabled = true;
    m_compact = false;
    m_margin = 16;
    m_spacing = 6;
    emit changed();
}
void StatusModuleRegistry::setEnabled(bool enabled) {
    if (m_enabled != enabled) {
        m_enabled = enabled;
        emit changed();
    }
}
void StatusModuleRegistry::setCompact(bool compact) {
    if (m_compact != compact) {
        m_compact = compact;
        emit changed();
    }
}
void StatusModuleRegistry::setMargin(int margin) {
    margin = std::clamp(margin, 4, 40);
    if (m_margin != margin) {
        m_margin = margin;
        emit changed();
    }
}
void StatusModuleRegistry::setSpacing(int spacing) {
    spacing = std::clamp(spacing, 2, 16);
    if (m_spacing != spacing) {
        m_spacing = spacing;
        emit changed();
    }
}
void StatusModuleRegistry::setEditing(bool editing) {
    if (m_editing != editing) {
        m_editing = editing;
        emit editingChanged();
    }
}
bool StatusModuleRegistry::setVisible(const QString &id, bool visible) {
    for (auto &item : m_modules) {
        auto entry = item.toMap();
        if (entry.value("id").toString() == id) {
            if (!visible && entry.value("required").toBool())
                return false;
            if (entry.value("enabled").toBool() == visible)
                return true;
            entry["enabled"] = visible;
            item = entry;
            emit changed();
            return true;
        }
    }
    return false;
}
bool StatusModuleRegistry::setSection(const QString &id, int section) {
    if (section != 0 && section != 2)
        return false;
    for (qsizetype i = 0; i < m_modules.size(); ++i) {
        auto entry = m_modules.at(i).toMap();
        if (entry.value("id").toString() != id)
            continue;
        if (entry.value("required").toBool() || entry.value("section").toInt() == 1)
            return false;
        if (entry.value("section").toInt() == section)
            return true;
        entry["section"] = section;
        m_modules[i] = entry;
        emit changed();
        return true;
    }
    return false;
}
bool StatusModuleRegistry::move(const QString &id, int delta) {
    if (delta != -1 && delta != 1)
        return false;
    for (qsizetype i = 0; i < m_modules.size(); ++i) {
        const auto module = m_modules.at(i).toMap();
        if (module.value("id").toString() != id)
            continue;
        const auto group = module.value("group").toString();
        const int section = module.value("section").toInt();
        if (section == 1)
            return false;
        qsizetype target = i + delta;
        while (target >= 0 && target < m_modules.size()) {
            const auto candidate = m_modules.at(target).toMap();
            if (candidate.value("group").toString() == group &&
                candidate.value("section").toInt() == section) {
                m_modules.swapItemsAt(i, target);
                emit changed();
                return true;
            }
            target += delta;
        }
        return false;
    }
    return false;
}
bool StatusModuleRegistry::moveGroup(const QString &groupId, int delta) {
    if ((delta != -1 && delta != 1) || groupId.isEmpty() || groupId == QStringLiteral("temporal"))
        return false;
    int targetSection = -1;
    for (const auto &item : std::as_const(m_modules)) {
        const auto map = item.toMap();
        if (map.value("group").toString() == groupId && map.value("section").toInt() != 1) {
            targetSection = map.value("section").toInt();
            break;
        }
    }
    if (targetSection != 0 && targetSection != 2)
        return false;

    QStringList groupOrder;
    for (const auto &item : std::as_const(m_modules)) {
        const auto map = item.toMap();
        if (map.value("section").toInt() == targetSection && map.value("id").toString() != "time") {
            const auto g = map.value("group").toString();
            if (!groupOrder.contains(g))
                groupOrder.append(g);
        }
    }
    const qsizetype idx = groupOrder.indexOf(groupId);
    const qsizetype swapIdx = idx + delta;
    if (idx < 0 || swapIdx < 0 || swapIdx >= groupOrder.size())
        return false;
    groupOrder.swapItemsAt(idx, swapIdx);

    // Reassemble section modules strictly following the new groupOrder while
    // keeping non-section slots (center/other side) in place.
    QList<qsizetype> sectionSlots;
    QVariantList reordered;
    for (qsizetype i = 0; i < m_modules.size(); ++i) {
        const auto map = m_modules.at(i).toMap();
        if (map.value("section").toInt() == targetSection && map.value("id").toString() != "time")
            sectionSlots.append(i);
    }
    for (const auto &g : std::as_const(groupOrder)) {
        for (const auto slot : std::as_const(sectionSlots)) {
            if (m_modules.at(slot).toMap().value("group").toString() == g)
                reordered.append(m_modules.at(slot));
        }
    }
    for (qsizetype k = 0; k < sectionSlots.size(); ++k)
        m_modules[sectionSlots.at(k)] = reordered.at(k);
    emit changed();
    return true;
}
} // namespace klde
