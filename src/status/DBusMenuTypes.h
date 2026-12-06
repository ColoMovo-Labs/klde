// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QDBusArgument>
#include <QDBusVariant>
#include <QVariantMap>

namespace klde {
struct DBusMenuLayout {
    int id = 0;
    QVariantMap properties;
    QList<QDBusVariant> children;
};
inline QDBusArgument &operator<<(QDBusArgument &argument, const DBusMenuLayout &layout) {
    argument.beginStructure();
    argument << layout.id << layout.properties << layout.children;
    argument.endStructure();
    return argument;
}
inline const QDBusArgument &operator>>(const QDBusArgument &argument, DBusMenuLayout &layout) {
    argument.beginStructure();
    argument >> layout.id >> layout.properties >> layout.children;
    argument.endStructure();
    return argument;
}
} // namespace klde
Q_DECLARE_METATYPE(klde::DBusMenuLayout)
