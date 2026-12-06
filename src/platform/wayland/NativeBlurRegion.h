// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QObject>
#include <QPointer>
#include <QQuickItem>
#include <QRegion>
#include <QWindow>
#include <QtQml/qqmlregistration.h>

namespace klde {
// One rounded material region. All regions on a window are coalesced into one
// public KWindowEffects request; foreground paint is never a refresh source.
class NativeBlurRegion : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickItem *target READ target WRITE setTarget NOTIFY targetChanged)
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(qreal radius READ radius WRITE setRadius NOTIFY radiusChanged)
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(bool checked READ checked NOTIFY availableChanged)
  public:
    explicit NativeBlurRegion(QObject *parent = nullptr);
    ~NativeBlurRegion() override;
    QQuickItem *target() const { return m_target; }
    void setTarget(QQuickItem *target);
    bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled);
    qreal radius() const { return m_radius; }
    void setRadius(qreal radius);
    bool available() const { return m_available; }
    bool checked() const { return m_checked; }
    QWindow *renderWindow() const { return m_window; }
    void refreshSupport();
    QRegion region() const;
  signals:
    void targetChanged();
    void enabledChanged();
    void radiusChanged();
    void availableChanged();
  protected:
    bool eventFilter(QObject *object, QEvent *event) override;
  private:
    void watchTarget();
    QPointer<QQuickItem> m_target;
    QPointer<QWindow> m_window;
    QList<QMetaObject::Connection> m_connections;
    bool m_enabled = true, m_available = false, m_checked = false;
    qreal m_radius = 0;
};
} // namespace klde
