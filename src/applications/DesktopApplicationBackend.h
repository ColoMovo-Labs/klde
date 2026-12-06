// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "models/ApplicationEntry.h"
#include <QImage>
#include <QObject>
#include <QPointer>
#include <QQuickImageProvider>
#include <QtQml/qqmlregistration.h>
#include <memory>

namespace klde {
// Desktop metadata and launch requests stay outside the presentation model.
class DesktopApplicationBackend : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Shell.desktopApplications")
    Q_PROPERTY(bool available READ available CONSTANT)
    Q_PROPERTY(bool ready READ ready NOTIFY catalogChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool showAndroidApps READ showAndroidApps WRITE setShowAndroidApps NOTIFY
                   showAndroidAppsChanged)
  public:
    explicit DesktopApplicationBackend(QObject *parent = nullptr);
    ~DesktopApplicationBackend() override;
    static bool available();
    bool ready() const;
    bool busy() const;
    bool showAndroidApps() const;
    void setShowAndroidApps(bool show);
    QList<ApplicationEntry> entries() const;
    void start();
    void setLocale(const QString &locale);
    Q_INVOKABLE void refresh();
    bool launch(const QString &id);
    QString applicationForWindow(const QString &desktopFile, const QString &resourceClass,
                                 const QString &resourceName) const;
    void setPinned(const QString &id, bool pinned);
    QImage icon(const QString &id, const QSize &size) const;
    QString windowGroupId(const QVariantMap &window) const;
    QList<ApplicationEntry> runtimeApplications(const QVariantList &windows) const;
    Q_INVOKABLE QVariantMap presentationForWindow(const QVariantMap &window) const;
  signals:
    void catalogChanged();
    void busyChanged();
    void showAndroidAppsChanged();
    void launchFinished(const QString &id, bool success, const QString &message);

  private:
    class Private;
    std::unique_ptr<Private> d;
    bool m_showAndroidApps = true;
};

class ApplicationIconProvider final : public QQuickImageProvider {
  public:
    explicit ApplicationIconProvider(DesktopApplicationBackend *backend);
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;

  private:
    QPointer<DesktopApplicationBackend> m_backend;
};
} // namespace klde
