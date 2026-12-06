// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MaterialPalette.h"
#include <QNetworkAccessManager>
#include <QPointer>
#include <QUrl>
#include <QtQml/qqmlregistration.h>
#include <atomic>
#include <memory>
class QNetworkReply;
namespace klde {
class WallpaperTheme : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Shell.wallpaperTheme")
    Q_PROPERTY(bool enabled READ enabled NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString stage READ stage NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(QString seed READ seed NOTIFY changed)
    Q_PROPERTY(QString effectiveScheme READ effectiveScheme NOTIFY changed)
    Q_PROPERTY(QVariantMap light READ light NOTIFY changed)
    Q_PROPERTY(QVariantMap dark READ dark NOTIFY changed)
  public:
    explicit WallpaperTheme(QObject *parent = nullptr);
    ~WallpaperTheme() override;
    void configure(const QString &configDirectory, const QString &imageDirectory);
    bool enabled() const { return !m_configDirectory.isEmpty(); }
    bool busy() const { return !m_stage.isEmpty(); }
    QString stage() const { return m_stage; }
    QString error() const { return m_error; }
    QString seed() const { return m_palette.seed; }
    QString effectiveScheme() const { return m_palette.scheme; }
    QVariantMap light() const { return m_palette.light; }
    QVariantMap dark() const { return m_palette.dark; }
    void select(const QString &choice, const QUrl &custom, const QString &variant);
    bool importImage(const QUrl &source, const QString &variant);
    Q_INVOKABLE void cancel();
  signals:
    void changed();
    void imported(const QUrl &ownedImage);

  private:
    void run(const QString &source, const QString &selection, const QString &variant,
             bool importing, const QByteArray &download = {});
    void fail(const QString &error);
    QString m_configDirectory, m_imageDirectory, m_stage, m_error, m_selection;
    WallpaperPalette m_palette;
    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_download;
    std::shared_ptr<std::atomic_bool> m_cancel;
    quint64 m_generation = 0;
};
} // namespace klde
