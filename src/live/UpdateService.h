// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QProcess;

namespace klde {

// Exposes system & owoDE package version telemetry and non-blocking APT checks
// / upgrades on Debian-based hosts, with deterministic mock data in Preview.
class UpdateService : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Shell.updates")
    Q_PROPERTY(QVariantMap state READ state NOTIFY changed)

  public:
    explicit UpdateService(QObject *parent = nullptr);

    void setLiveEnabled(bool live);
    bool liveEnabled() const { return m_live; }
    QVariantMap state() const;

    Q_INVOKABLE void checkNow();
    Q_INVOKABLE void checkRemote();
    Q_INVOKABLE bool installAllUpdates();
    Q_INVOKABLE bool installOwodeUpdates();

    static QVariantList parseDpkgVersions(const QByteArray &output, const QStringList &packages);
    static QVariantList parseAptUpgradable(const QByteArray &output);
    static bool isValidPackageName(const QString &name);

  signals:
    void changed();

  private:
    void handleFailedStart(QProcess *process);
    void runDpkgQuery();
    void runAptUpgradable();
    bool installPackages(const QStringList &packages);
    void populatePreviewState();

    bool m_live = false;
    bool m_checking = false;
    bool m_upgrading = false;
    QString m_owodeVersion;
    QString m_lastChecked;
    QString m_statusMessage;
    QVariantList m_components;
    QVariantList m_updates;
};

} // namespace klde
