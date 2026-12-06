// SPDX-License-Identifier: GPL-3.0-or-later
#include "NativeBlurRegion.h"
#include <QEvent>
#include <QGuiApplication>
#include <QHash>
#include <QPainterPath>
#include <QQuickWindow>
#include <QSet>
#include <QTimer>
#include <algorithm>
#include <utility>
#if defined(OWODE_HAVE_KWINDOWSYSTEM)
#include <KWindowEffects>
#endif

namespace klde {
namespace {
QSet<NativeBlurRegion *> regions;
QHash<QWindow *, QRegion> installed;
QSet<QWindow *> watchedWindows;
bool queued = false;
void schedule() {
    if (queued || !qGuiApp)
        return;
    queued = true;
    QTimer::singleShot(0, qGuiApp, [] {
        queued = false;
        QHash<QWindow *, QRegion> next;
        QList<QPointer<NativeBlurRegion>> current;
        for (auto *entry : std::as_const(regions))
            current.append(entry);
        for (const auto &entry : std::as_const(current)) {
            if (!entry)
                continue;
            entry->refreshSupport();
            const auto area = entry->region();
            if (!area.isEmpty())
                next[entry->renderWindow()] += area;
        }
#if defined(OWODE_HAVE_KWINDOWSYSTEM)
        auto windows = QSet<QWindow *>(installed.keyBegin(), installed.keyEnd());
        for (auto it = next.cbegin(); it != next.cend(); ++it)
            windows.insert(it.key());
        for (auto *window : windows) {
            const auto area = next.value(window);
            if (installed.value(window) == area)
                continue;
            KWindowEffects::enableBlurBehind(window, !area.isEmpty(), area);
            if (area.isEmpty())
                installed.remove(window);
            else
                installed[window] = area;
            // KDE blur regions are double-buffered Wayland state.
            if (auto *quick = qobject_cast<QQuickWindow *>(window))
                quick->update();
        }
#endif
    });
}
} // namespace
NativeBlurRegion::NativeBlurRegion(QObject *parent) : QObject(parent) { regions.insert(this); }
NativeBlurRegion::~NativeBlurRegion() {
    regions.remove(this);
    if (m_window)
        m_window->removeEventFilter(this);
    schedule();
}
void NativeBlurRegion::setTarget(QQuickItem *target) {
    if (m_target == target)
        return;
    m_target = target;
    watchTarget();
    emit targetChanged();
}
void NativeBlurRegion::setEnabled(bool enabled) {
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    emit enabledChanged();
    schedule();
}
void NativeBlurRegion::setRadius(qreal radius) {
    radius = std::max(qreal(0), radius);
    if (m_radius == radius)
        return;
    m_radius = radius;
    emit radiusChanged();
    schedule();
}
void NativeBlurRegion::watchTarget() {
    for (const auto &connection : std::as_const(m_connections))
        disconnect(connection);
    m_connections.clear();
    if (m_window)
        m_window->removeEventFilter(this);
    m_window = m_target ? m_target->window() : nullptr;
    m_checked = false;
    for (auto *item = m_target.data(); item; item = item->parentItem()) {
        for (auto signal :
             {&QQuickItem::xChanged, &QQuickItem::yChanged, &QQuickItem::widthChanged,
              &QQuickItem::heightChanged, &QQuickItem::scaleChanged, &QQuickItem::rotationChanged,
              &QQuickItem::visibleChanged, &QQuickItem::opacityChanged})
            m_connections << connect(item, signal, this, [] { schedule(); });
        m_connections << connect(item, &QQuickItem::parentChanged, this, [this] { watchTarget(); });
    }
    if (m_target)
        m_connections << connect(m_target, &QQuickItem::windowChanged, this,
                                 [this] { watchTarget(); });
    if (m_window) {
        auto *window = m_window.data();
        window->installEventFilter(this);
        m_connections << connect(window, &QWindow::visibleChanged, this, [] { schedule(); });
        m_connections << connect(window, &QWindow::widthChanged, this, [] { schedule(); });
        m_connections << connect(window, &QWindow::heightChanged, this, [] { schedule(); });
        if (!watchedWindows.contains(window)) {
            watchedWindows.insert(window);
            connect(window, &QObject::destroyed, qGuiApp, [window] {
                installed.remove(window);
                watchedWindows.remove(window);
                schedule();
            });
        }
        if (auto *quick = qobject_cast<QQuickWindow *>(window))
            m_connections << connect(
                quick, &QQuickWindow::frameSwapped, this, [] { schedule(); },
                Qt::SingleShotConnection);
    }
    schedule();
}
void NativeBlurRegion::refreshSupport() {
    bool available = false;
#if defined(OWODE_HAVE_KWINDOWSYSTEM)
    available = m_window && QGuiApplication::platformName().startsWith("wayland") &&
                KWindowEffects::isEffectAvailable(KWindowEffects::BlurBehind);
#endif
    const bool checked = m_window && m_window->isExposed();
    if (available != m_available || checked != m_checked) {
        m_available = available;
        m_checked = checked;
        emit availableChanged();
    }
}
QRegion NativeBlurRegion::region() const {
    if (!m_enabled || !m_available || !m_target || !m_target->isVisible() ||
        m_target->opacity() <= 0 || !m_window || !m_window->isVisible())
        return {};
    const auto rectangle = m_target->mapRectToScene(m_target->boundingRect());
    const auto radius = std::min({m_radius, rectangle.width() / 2, rectangle.height() / 2});
    QPainterPath path;
    path.addRoundedRect(rectangle, radius, radius);
    return QRegion(path.toFillPolygon().toPolygon()) & QRect(QPoint(), m_window->size());
}
bool NativeBlurRegion::eventFilter(QObject *object, QEvent *event) {
    if (object == m_window &&
        (event->type() == QEvent::Expose || event->type() == QEvent::PlatformSurface ||
         event->type() == QEvent::DevicePixelRatioChange))
        schedule();
    return false;
}
} // namespace klde
