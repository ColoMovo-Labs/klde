// SPDX-License-Identifier: GPL-3.0-or-later
#include "TodoStore.h"
#include <QFile>
#include <QJsonDocument>
#include <QLockFile>
#include <QSaveFile>
#include <QUuid>
#include <algorithm>

namespace {
constexpr qsizetype maxEntries = 200;
constexpr qint64 maxFileBytes = 1024 * 1024;
}

namespace klde {
void TodoStore::open(const QString &filePath) {
    m_filePath = filePath;
    m_writable = read(m_entries);
    emit changed();
}

bool TodoStore::read(QVariantList &entries) const {
    if (m_filePath.isEmpty())
        return true;
    QFile file(m_filePath);
    if (!file.exists()) {
        entries.clear();
        return true;
    }
    if (!file.open(QIODevice::ReadOnly) || file.size() > maxFileBytes)
        return false;
    const auto document = QJsonDocument::fromJson(file.read(maxFileBytes + 1));
    if (!document.isArray())
        return false;
    const auto values = document.toVariant().toList();
    if (values.size() > maxEntries)
        return false;
    for (const auto &value : values) {
        const auto item = value.toMap();
        const auto title = item.value("title").toString();
        if (QUuid(item.value("id").toString()).isNull() || title.isEmpty() || title.size() > 160 ||
            item.value("source").toString().size() > 80 ||
            item.value("done").metaType().id() != QMetaType::Bool)
            return false;
    }
    entries = values;
    return true;
}

bool TodoStore::fail() {
    emit saveFailed();
    return false;
}

bool TodoStore::edit(const std::function<bool(QVariantList &)> &change) {
    if (!m_writable)
        return fail();
    auto next = m_entries;
    if (m_filePath.isEmpty()) {
        if (!change(next))
            return false;
    } else {
        QLockFile lock(m_filePath + QStringLiteral(".lock"));
        if (!lock.tryLock() || !read(next))
            return fail();
        const auto original = next;
        if (!change(next))
            return false;
        if (next != original) {
            const auto data = QJsonDocument::fromVariant(next).toJson(QJsonDocument::Compact);
            QSaveFile file(m_filePath);
            if (!file.open(QIODevice::WriteOnly) ||
                !file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner) ||
                file.write(data) != data.size() || !file.commit())
                return fail();
        }
    }
    if (next != m_entries) {
        m_entries = next;
        emit changed();
    }
    return true;
}

bool TodoStore::add(const QString &title, const QString &source) {
    const auto text = title.trimmed().left(160);
    const auto origin = source.trimmed().left(80);
    if (text.isEmpty())
        return false;
    return edit([&](QVariantList &entries) {
        if (!origin.isEmpty() && std::any_of(entries.cbegin(), entries.cend(), [&](const QVariant &entry) {
                const auto item = entry.toMap();
                return !item.value("done").toBool() && item.value("title").toString() == text &&
                       item.value("source").toString() == origin;
            }))
            return true;
        if (entries.size() >= maxEntries)
            return fail();
        entries.prepend(QVariantMap{{"id", QUuid::createUuid().toString(QUuid::WithoutBraces)},
                                    {"title", text}, {"source", origin}, {"done", false}});
        return true;
    });
}

bool TodoStore::setDone(const QString &id, bool done) {
    return edit([&](QVariantList &entries) {
        for (auto &entry : entries) {
            auto item = entry.toMap();
            if (item.value("id").toString() == id) {
                item["done"] = done;
                entry = item;
                return true;
            }
        }
        return false;
    });
}

bool TodoStore::remove(const QString &id) {
    return edit([&](QVariantList &entries) {
        return entries.removeIf([&](const QVariant &entry) {
            return entry.toMap().value("id").toString() == id;
        }) > 0;
    });
}
} // namespace klde
