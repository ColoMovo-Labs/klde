// SPDX-License-Identifier: GPL-3.0-or-later
#include "SettingsPortal.h"
#include <QCoreApplication>
#include <QDBusConnection>
#include <QStandardPaths>

int main(int argc, char **argv) {
    QCoreApplication application(argc, argv);
    klde::registerPortalTypes();
    klde::SettingsPortal portal(
        QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation));
    auto bus = QDBusConnection::sessionBus();
    bus.connect(QString(), QStringLiteral("/org/freedesktop/DBus/Local"),
                QStringLiteral("org.freedesktop.DBus.Local"), QStringLiteral("Disconnected"),
                &application, SLOT(quit()));
    if (!bus.registerObject(QStringLiteral("/org/freedesktop/portal/desktop"), &portal,
                            QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals |
                                QDBusConnection::ExportAllProperties) ||
        !bus.registerService(QStringLiteral("org.freedesktop.impl.portal.desktop.owode")))
        return 1;
    return application.exec();
}
