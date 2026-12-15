// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace klde {

class LocaleVoiceModel;
class ShellSettings;
class SystemStateModel;
class WallpaperTheme;

class ExtensionManagerBackend : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by ShellServices")
    Q_PROPERTY(QVariantList themePacks READ themePacks NOTIFY extensionsChanged)
    Q_PROPERTY(QVariantList languagePacks READ languagePacks NOTIFY extensionsChanged)
    Q_PROPERTY(QVariantList featureModules READ featureModules NOTIFY extensionsChanged)
    Q_PROPERTY(QString userExtensionsRoot READ userExtensionsRoot CONSTANT)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusChanged)
    Q_PROPERTY(bool statusError READ statusError NOTIFY statusChanged)
    Q_PROPERTY(int revision READ revision NOTIFY extensionsChanged)

  public:
    explicit ExtensionManagerBackend(WallpaperTheme *wallpaperTheme, LocaleVoiceModel *language,
                                     ShellSettings *settings, SystemStateModel *state,
                                     QObject *parent = nullptr);

    QVariantList themePacks() const;
    QVariantList languagePacks() const;
    QVariantList featureModules() const;
    QString userExtensionsRoot() const;
    QString statusMessage() const { return m_statusMessage; }
    bool statusError() const { return m_statusError; }
    int revision() const { return m_revision; }

    Q_INVOKABLE void reloadAll();
    Q_INVOKABLE bool installPackFromUrl(const QUrl &url);
    Q_INVOKABLE bool removeUserPack(const QString &kind, const QString &packId);
    Q_INVOKABLE bool openUserExtensionsFolder() const;
    Q_INVOKABLE bool toggleFeatureModule(const QString &moduleId, bool enabled);
    Q_INVOKABLE bool launchSuiteApp(const QString &binaryName) const;

  signals:
    void extensionsChanged();
    void statusChanged();

  private:
    void setStatus(const QString &msg, bool isError);
    bool installFromDirectory(const QString &dirPath);

    WallpaperTheme *m_wallpaperTheme = nullptr;
    LocaleVoiceModel *m_language = nullptr;
    ShellSettings *m_settings = nullptr;
    SystemStateModel *m_state = nullptr;
    QString m_statusMessage;
    bool m_statusError = false;
    int m_revision = 0;
};

} // namespace klde
