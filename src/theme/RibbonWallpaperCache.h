// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QObject>
#include <QPointer>
#include <QSize>
#include <QUrl>
#include <QVariantMap>
#include <QWindow>
#include <QtQml/qqmlregistration.h>

namespace klde {
// An event-driven cache of an owned wallpaper strip. No window/screen capture.
class RibbonWallpaperCache : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QVariantMap parameters READ parameters WRITE setParameters NOTIFY parametersChanged)
    Q_PROPERTY(QUrl imageSource READ imageSource NOTIFY changed)
    Q_PROPERTY(bool ready READ ready NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QSize textureSize READ textureSize NOTIFY changed)
    Q_PROPERTY(QVariantMap statistics READ statistics NOTIFY changed)
    Q_PROPERTY(
        QWindow *renderWindow READ renderWindow WRITE setRenderWindow NOTIFY windowMetricsChanged)
    Q_PROPERTY(qreal windowDpr READ windowDpr NOTIFY windowMetricsChanged)
  public:
    explicit RibbonWallpaperCache(QObject *parent = nullptr);
    QVariantMap parameters() const { return m_parameters; }
    void setParameters(const QVariantMap &parameters);
    QUrl imageSource() const { return m_source; }
    bool ready() const { return !m_source.isEmpty(); }
    bool busy() const { return m_busy; }
    QSize textureSize() const { return m_size; }
    QVariantMap statistics() const;
    QWindow *renderWindow() const { return m_window; }
    void setRenderWindow(QWindow *window);
    qreal windowDpr() const { return m_window ? m_window->devicePixelRatio() : 1.0; }
  signals:
    void parametersChanged();
    void changed();
    void windowMetricsChanged();

  protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

  private:
    void rebuild();
    void logDiagnostics() const;
    QVariantMap m_parameters, m_statistics;
    QPointer<QWindow> m_window;
    QStringList m_reasons;
    QUrl m_source;
    QSize m_size;
    quint64 m_generation = 0;
    int m_requests = 0, m_builds = 0, m_hits = 0, m_discarded = 0;
    bool m_queued = false, m_busy = false;
};
} // namespace klde
