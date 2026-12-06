// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "WallpaperDepth.h"
#include "mock/SystemStateModel.h"
#include <QDateTime>
#include <QFileSystemWatcher>
#include <QObject>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>
#include <functional>

namespace klde {
class TimeBackend : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Shell.time")
    Q_PROPERTY(QVariantMap reading READ reading NOTIFY changed)
  public:
    using QObject::QObject;
    virtual QVariantMap reading() const = 0;
  signals:
    void changed();
};
class MockTimeBackend final : public TimeBackend {
    Q_OBJECT
  public:
    explicit MockTimeBackend(SystemStateModel *state);
    QVariantMap reading() const override;

  private:
    SystemStateModel *m_state;
};
class SystemTimeBackend final : public TimeBackend {
    Q_OBJECT
  public:
    using Clock = std::function<QDateTime()>;
    explicit SystemTimeBackend(QObject *parent = nullptr);
    SystemTimeBackend(Clock clock, QObject *parent = nullptr);
    QVariantMap reading() const override { return m_reading; }
    static QVariantMap readingAt(const QDateTime &date);
  public slots:
    void refresh();
    void prepareForSleep(bool sleeping);

  private slots:
    void timeSettingsChanged(const QString &interface, const QVariantMap &values,
                             const QStringList &invalidated);

  private:
    Clock m_clock;
    QVariantMap m_reading;
    QTimer m_minute;
    QFileSystemWatcher m_zone;
};
class TelemetryBackend : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Shell.telemetry")
    Q_PROPERTY(QVariantList cells READ cells NOTIFY changed)
  public:
    using QObject::QObject;
    virtual QVariantList cells() const = 0;
  signals:
    void changed();
};
class MockTelemetryBackend final : public TelemetryBackend {
    Q_OBJECT
  public:
    explicit MockTelemetryBackend(SystemStateModel *state);
    QVariantList cells() const override;

  private:
    SystemStateModel *m_state;
};
class WallpaperEffectsBackend : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Shell.wallpaperEffects")
    Q_PROPERTY(QVariantMap state READ state NOTIFY changed)
  public:
    using QObject::QObject;
    virtual QVariantMap state() const = 0;
    Q_INVOKABLE virtual bool regeneratePreview() = 0;
    Q_INVOKABLE virtual void clearPreview() = 0;
    Q_INVOKABLE virtual void importDepthLayer(bool foreground, const QUrl &file) = 0;
    Q_INVOKABLE virtual void clearDepthLayer(bool foreground) = 0;
    Q_INVOKABLE virtual void generateDepth(const QUrl &wallpaper) = 0;
    Q_INVOKABLE virtual void generateDepthInRegion(const QUrl &wallpaper, const QRectF &region) = 0;
    Q_INVOKABLE virtual bool foregroundObscuresClock(const QSizeF &viewport,
                                                     const QRectF &clock) const = 0;
  signals:
    void changed();
};
class WallpaperEffectsController final : public WallpaperEffectsBackend {
    Q_OBJECT
  public:
    WallpaperEffectsController(SystemStateModel *state, ShellSettings *settings);
    QVariantMap state() const override;
    bool regeneratePreview() override;
    void clearPreview() override;
    void importDepthLayer(bool foreground, const QUrl &file) override;
    void clearDepthLayer(bool foreground) override;
    void generateDepth(const QUrl &wallpaper) override;
    void generateDepthInRegion(const QUrl &wallpaper, const QRectF &region) override;
    bool foregroundObscuresClock(const QSizeF &viewport, const QRectF &clock) const override;

  private:
    SystemStateModel *m_state;
    WallpaperDepth m_depth;
};
class WaydroidBackend : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Shell.waydroid")
    Q_PROPERTY(QVariantMap state READ state NOTIFY changed)
  public:
    using QObject::QObject;
    virtual QVariantMap state() const = 0;
    Q_INVOKABLE virtual bool setRunning(bool running) = 0;
    Q_INVOKABLE virtual void refresh() {}
    Q_INVOKABLE virtual bool setMultiWindow(bool enabled) {
        Q_UNUSED(enabled)
        return false;
    }
    Q_INVOKABLE virtual bool setIndexApps(bool enabled) {
        Q_UNUSED(enabled)
        return false;
    }
    Q_INVOKABLE virtual bool showFullUi() { return false; }
    Q_INVOKABLE virtual bool launchApp(const QString &packageId) {
        Q_UNUSED(packageId)
        return false;
    }
    Q_INVOKABLE virtual bool installApk(const QUrl &source) {
        Q_UNUSED(source)
        return false;
    }
    Q_INVOKABLE virtual bool removeApp(const QString &packageId) {
        Q_UNUSED(packageId)
        return false;
    }
    Q_INVOKABLE virtual bool startContainer() { return false; }
    Q_INVOKABLE virtual bool initialize(const QString &systemType = QStringLiteral("VANILLA")) {
        Q_UNUSED(systemType)
        return false;
    }
  signals:
    void changed();
    void indexAppsChanged(bool enabled);
};
class MockWaydroidBackend final : public WaydroidBackend {
    Q_OBJECT
  public:
    explicit MockWaydroidBackend(SystemStateModel *state);
    QVariantMap state() const override;
    bool setRunning(bool running) override;
    bool setMultiWindow(bool enabled) override;
    bool setIndexApps(bool enabled) override;

  private:
    SystemStateModel *m_state;
    bool m_multiWindow = false;
};
} // namespace klde
