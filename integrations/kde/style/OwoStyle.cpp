// SPDX-License-Identifier: GPL-3.0-or-later
#include "OwoStyle.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSlider>
#include <QComboBox>
#include <QDockWidget>
#include <QEvent>
#include <QGroupBox>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QPainterPath>
#include <QScrollBar>
#include <QSpinBox>
#include <QSplitterHandle>
#include <QStatusBar>
#include <QStyleFactory>
#include <QStyleOption>
#include <QStyleOptionButton>
#include <QStyleOptionComboBox>
#include <QStyleOptionFrame>
#include <QStyleOptionGroupBox>
#include <QStyleOptionMenuItem>
#include <QStyleOptionProgressBar>
#include <QStyleOptionSlider>
#include <QStyleOptionSpinBox>
#include <QStyleOptionTab>
#include <QStyleOptionToolButton>
#include <QStyleOptionViewItem>
#include <QTabBar>
#include <QToolBar>
#include <QToolButton>
#include <QWindow>
#include <QtMath>

#if defined(OWODE_HAVE_KWINDOWSYSTEM)
#include <KWindowEffects>
#endif

namespace owode {
namespace {

qreal relativeLuminance(const QColor &c) {
    const auto lin = [](qreal v) {
        return (v <= 0.03928) ? (v / 12.92) : qPow((v + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * lin(c.redF()) + 0.7152 * lin(c.greenF()) + 0.0722 * lin(c.blueF());
}

bool isDark(const QPalette &pal) {
    return relativeLuminance(pal.color(QPalette::Window)) < 0.36;
}

QColor mix(const QColor &a, const QColor &b, qreal t) {
    const qreal clamped = qBound(0.0, t, 1.0);
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * clamped,
                            a.greenF() + (b.greenF() - a.greenF()) * clamped,
                            a.blueF() + (b.blueF() - a.blueF()) * clamped,
                            a.alphaF() + (b.alphaF() - a.alphaF()) * clamped);
}

QColor withAlpha(QColor c, qreal alpha) {
    c.setAlphaF(qBound(0.0, alpha, 1.0));
    return c;
}

QColor accentColor(const QPalette &pal) {
    const QColor hi = pal.color(QPalette::Highlight);
    return hi.isValid() ? hi : QColor(0x52, 0x82, 0xa8);
}

QColor onAccentColor(const QPalette &pal) {
    const QColor txt = pal.color(QPalette::HighlightedText);
    if (txt.isValid())
        return txt;
    return relativeLuminance(accentColor(pal)) > 0.45 ? QColor(0x12, 0x18, 0x20)
                                                      : QColor(0xf8, 0xfa, 0xfc);
}

QColor tonalContainer(const QPalette &pal, int elevation) {
    const QColor win = pal.color(QPalette::Window);
    const QColor base = pal.color(QPalette::Base);
    const QColor acc = accentColor(pal);
    const bool dark = isDark(pal);
    switch (elevation) {
    case 0:
        return mix(win, acc, dark ? 0.03 : 0.02);
    case 1:
        return mix(mix(win, base, 0.35), acc, dark ? 0.06 : 0.045);
    case 2:
        return mix(mix(win, base, 0.55), acc, dark ? 0.10 : 0.075);
    default:
        return mix(dark ? win.lighter(132) : win.darker(106), acc, dark ? 0.14 : 0.11);
    }
}

QColor outlineHairline(const QPalette &pal, qreal strength = 1.0) {
    const QColor ink = pal.color(QPalette::WindowText);
    const qreal baseAlpha = isDark(pal) ? 0.13 : 0.10;
    return withAlpha(ink, baseAlpha * strength);
}

bool compositorBlurAvailable() {
#if defined(OWODE_HAVE_KWINDOWSYSTEM)
    return KWindowEffects::isEffectAvailable(KWindowEffects::BlurBehind);
#else
    return false;
#endif
}

QRegion roundedMaskRegion(const QRect &rect, int radius) {
    if (rect.isEmpty() || radius <= 0)
        return QRegion(rect);
    QPainterPath path;
    path.addRoundedRect(QRectF(rect), radius, radius);
    return QRegion(path.toFillPolygon().toPolygon());
}

void drawChevron(QPainter *p, const QRectF &box, const QColor &color, qreal angleDeg,
                 qreal stroke = 1.75) {
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    p->translate(box.center());
    p->rotate(angleDeg);
    QPen pen(color, stroke, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p->setPen(pen);
    p->setBrush(Qt::NoBrush);
    const qreal s = qMin(box.width(), box.height()) * 0.22;
    QPainterPath chevron;
    chevron.moveTo(-s, -s * 0.55);
    chevron.lineTo(0.0, s * 0.55);
    chevron.lineTo(s, -s * 0.55);
    p->drawPath(chevron);
    p->restore();
}

bool isSidebarView(const QWidget *w) {
    if (!w)
        return false;
    const QWidget *cur = w;
    for (int depth = 0; cur && depth < 5; ++depth, cur = cur->parentWidget()) {
        if (qobject_cast<const QDockWidget *>(cur))
            return true;
        const QString name = cur->objectName().toLower();
        if (name.contains(QLatin1StringView("places")) ||
            name.contains(QLatin1StringView("sidebar")) ||
            name.contains(QLatin1StringView("nav")) ||
            name.contains(QLatin1StringView("category")) ||
            name.contains(QLatin1StringView("folders")))
            return true;
    }
    return false;
}

} // namespace

OwoStyle::OwoStyle() : QProxyStyle(QStyleFactory::create(QStringLiteral("Fusion"))) {
    setObjectName(QStringLiteral("owode"));
}

void OwoStyle::polish(QPalette &palette) {
    QProxyStyle::polish(palette);
    const QColor acc = accentColor(palette);
    const bool dark = isDark(palette);
    palette.setColor(QPalette::AlternateBase,
                     mix(palette.color(QPalette::Base), acc, dark ? 0.045 : 0.03));
    palette.setColor(QPalette::ToolTipBase, tonalContainer(palette, 2));
    palette.setColor(QPalette::ToolTipText, palette.color(QPalette::WindowText));
}

void OwoStyle::polish(QWidget *widget) {
    QProxyStyle::polish(widget);
    if (!widget)
        return;

    if (qobject_cast<QAbstractButton *>(widget) || qobject_cast<QAbstractSlider *>(widget) ||
        qobject_cast<QComboBox *>(widget) || qobject_cast<QLineEdit *>(widget) ||
        qobject_cast<QSpinBox *>(widget) || qobject_cast<QTabBar *>(widget) ||
        qobject_cast<QScrollBar *>(widget) || qobject_cast<QSplitterHandle *>(widget)) {
        widget->setAttribute(Qt::WA_Hover, true);
    }

    if (auto *view = qobject_cast<QAbstractItemView *>(widget)) {
        if (view->viewport())
            view->viewport()->setAttribute(Qt::WA_Hover, true);
        if (view->frameShape() == QFrame::StyledPanel || view->frameShape() == QFrame::Box ||
            view->frameShape() == QFrame::Panel) {
            view->setFrameShape(QFrame::NoFrame);
        }
    }

    if (auto *menu = qobject_cast<QMenu *>(widget)) {
        menu->setAttribute(Qt::WA_TranslucentBackground, true);
        menu->removeEventFilter(this);
        menu->installEventFilter(this);
    } else if (widget->isWindow() && qobject_cast<QMainWindow *>(widget)) {
        widget->removeEventFilter(this);
        widget->installEventFilter(this);
    }
}

void OwoStyle::unpolish(QWidget *widget) {
    if (widget)
        widget->removeEventFilter(this);
    QProxyStyle::unpolish(widget);
}

void OwoStyle::syncWindowBlur(QWidget *widget) const {
#if defined(OWODE_HAVE_KWINDOWSYSTEM)
    if (!widget || !compositorBlurAvailable())
        return;
    QWindow *win = widget->windowHandle();
    if (!win)
        return;
    if (qobject_cast<QMenu *>(widget)) {
        KWindowEffects::enableBlurBehind(win, true, roundedMaskRegion(widget->rect(), 14));
    } else if (qobject_cast<QMainWindow *>(widget)) {
        KWindowEffects::enableBlurBehind(win, true, QRegion());
    }
#else
    Q_UNUSED(widget)
#endif
}

bool OwoStyle::eventFilter(QObject *watched, QEvent *event) {
    if (event && (event->type() == QEvent::Show || event->type() == QEvent::Resize ||
                  event->type() == QEvent::PolishRequest)) {
        if (auto *w = qobject_cast<QWidget *>(watched))
            syncWindowBlur(w);
    }
    return QProxyStyle::eventFilter(watched, event);
}

int OwoStyle::pixelMetric(PixelMetric metric, const QStyleOption *option,
                          const QWidget *widget) const {
    switch (metric) {
    case PM_ButtonMargin:
        return 12;
    case PM_ButtonShiftHorizontal:
    case PM_ButtonShiftVertical:
        return 0;
    case PM_DefaultFrameWidth:
        if (qobject_cast<const QAbstractItemView *>(widget) ||
            qobject_cast<const QStatusBar *>(widget) ||
            qobject_cast<const QToolBar *>(widget) ||
            qobject_cast<const QMenuBar *>(widget))
            return 0;
        if (qobject_cast<const QMenu *>(widget))
            return 6;
        return 1;
    case PM_ToolBarFrameWidth:
    case PM_ToolBarHandleExtent:
        return 0;
    case PM_ToolBarItemMargin:
        return 5;
    case PM_ToolBarItemSpacing:
        return 5;
    case PM_ToolBarIconSize:
        return 20;
    case PM_SmallIconSize:
        return 16;
    case PM_ButtonIconSize:
        return 18;
    case PM_ScrollBarExtent:
        return 10;
    case PM_ScrollBarSliderMin:
        return 28;
    case PM_SliderThickness:
        return 22;
    case PM_SliderControlThickness:
        return 18;
    case PM_SliderLength:
        return 18;
    case PM_IndicatorWidth:
    case PM_IndicatorHeight:
    case PM_ExclusiveIndicatorWidth:
    case PM_ExclusiveIndicatorHeight:
        return 18;
    case PM_CheckBoxLabelSpacing:
    case PM_RadioButtonLabelSpacing:
        return 8;
    case PM_TabBarTabHSpace:
        return 22;
    case PM_TabBarTabVSpace:
        return 12;
    case PM_TabBarBaseHeight:
    case PM_TabBarBaseOverlap:
        return 0;
    case PM_MenuPanelWidth:
        return 6;
    case PM_MenuHMargin:
    case PM_MenuVMargin:
        return 4;
    case PM_SplitterWidth:
        return 5;
    case PM_LayoutHorizontalSpacing:
    case PM_LayoutVerticalSpacing:
        return 8;
    default:
        return QProxyStyle::pixelMetric(metric, option, widget);
    }
}

int OwoStyle::styleHint(StyleHint hint, const QStyleOption *option, const QWidget *widget,
                        QStyleHintReturn *returnData) const {
    switch (hint) {
    case SH_EtchDisabledText:
    case SH_DitherDisabledText:
        return 0;
    case SH_Menu_MouseTracking:
    case SH_TabBar_PreferNoArrows:
    case SH_ScrollBar_Transient:
        return 1;
    case SH_ItemView_ShowDecorationSelected:
        return 1;
    case SH_Widget_Animate:
        return 1;
    default:
        return QProxyStyle::styleHint(hint, option, widget, returnData);
    }
}

QSize OwoStyle::sizeFromContents(ContentsType type, const QStyleOption *option,
                                 const QSize &contentsSize, const QWidget *widget) const {
    QSize sz = QProxyStyle::sizeFromContents(type, option, contentsSize, widget);
    switch (type) {
    case CT_PushButton:
        sz.setWidth(sz.width() + 14);
        sz.setHeight(qMax(sz.height(), 34));
        break;
    case CT_ToolButton:
        sz.setWidth(qMax(sz.width() + 6, 32));
        sz.setHeight(qMax(sz.height() + 4, 32));
        break;
    case CT_LineEdit:
    case CT_ComboBox:
    case CT_SpinBox:
        sz.setHeight(qMax(sz.height(), 34));
        if (type == CT_ComboBox)
            sz.setWidth(sz.width() + 12);
        break;
    case CT_MenuItem:
        if (const auto *mi = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
            if (mi->menuItemType == QStyleOptionMenuItem::Separator) {
                sz.setHeight(10);
            } else {
                sz.setWidth(sz.width() + 18);
                sz.setHeight(qMax(sz.height(), 32));
            }
        }
        break;
    case CT_ItemViewItem:
        sz.setHeight(qMax(sz.height() + 4, isSidebarView(widget) ? 32 : 28));
        sz.setWidth(sz.width() + 8);
        break;
    case CT_TabBarTab:
        sz.setHeight(qMax(sz.height(), 34));
        sz.setWidth(sz.width() + 6);
        break;
    default:
        break;
    }
    return sz;
}

QRect OwoStyle::subElementRect(SubElement element, const QStyleOption *option,
                               const QWidget *widget) const {
    if (element == SE_LineEditContents && option) {
        return option->rect.adjusted(10, 2, -10, -2);
    }
    return QProxyStyle::subElementRect(element, option, widget);
}

QRect OwoStyle::subControlRect(ComplexControl control, const QStyleOptionComplex *option,
                               SubControl subControl, const QWidget *widget) const {
    if (control == CC_ScrollBar && option) {
        if (subControl == SC_ScrollBarAddLine || subControl == SC_ScrollBarSubLine)
            return QRect();
        if (subControl == SC_ScrollBarGroove)
            return option->rect;
    }
    if (control == CC_ComboBox && option) {
        const QRect r = option->rect;
        if (subControl == SC_ComboBoxArrow)
            return QRect(r.right() - 28, r.top(), 26, r.height());
        if (subControl == SC_ComboBoxEditField)
            return r.adjusted(10, 2, -30, -2);
    }
    return QProxyStyle::subControlRect(control, option, subControl, widget);
}

void OwoStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option,
                             QPainter *painter, const QWidget *widget) const {
    if (!option || !painter)
        return;

    const QPalette &pal = option->palette;
    const QColor acc = accentColor(pal);
    const bool enabled = option->state & State_Enabled;
    const bool hovered = enabled && (option->state & State_MouseOver);
    const bool sunken = enabled && (option->state & State_Sunken);
    const bool checked = option->state & State_On;
    const bool focused = enabled && (option->state & State_HasFocus);

    switch (element) {
    case PE_FrameFocusRect:
        return;

    case PE_FrameStatusBarItem:
    case PE_FrameDockWidget:
    case PE_FrameTabBarBase:
        return;

    case PE_Frame:
    case PE_FrameGroupBox:
    case PE_FrameTabWidget: {
        if (qobject_cast<const QAbstractItemView *>(widget) ||
            qobject_cast<const QToolBar *>(widget) ||
            qobject_cast<const QStatusBar *>(widget))
            return;
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        const QRectF r = QRectF(option->rect).adjusted(0.5, 0.5, -0.5, -0.5);
        const qreal radius = (element == PE_FrameGroupBox) ? 14.0 : 12.0;
        painter->setBrush(tonalContainer(pal, 1));
        painter->setPen(QPen(outlineHairline(pal, 0.85), 1.0));
        painter->drawRoundedRect(r, radius, radius);
        painter->restore();
        return;
    }

    case PE_PanelToolBar:
    case PE_PanelMenuBar: {
        painter->save();
        const QColor barBg = tonalContainer(pal, 1);
        painter->fillRect(option->rect, barBg);
        painter->setPen(QPen(outlineHairline(pal, 0.55), 1.0));
        painter->drawLine(option->rect.bottomLeft(), option->rect.bottomRight());
        painter->restore();
        return;
    }

    case PE_PanelMenu: {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        const QRectF r = QRectF(option->rect).adjusted(1.0, 1.0, -1.0, -1.0);
        QColor bg = tonalContainer(pal, 2);
        if (compositorBlurAvailable()) {
            // Adaptive high-contrast smoked glass when dark, warm frosted glass when light
            bg = isDark(pal) ? QColor(24, 28, 36, 212) : withAlpha(bg, 0.84);
        }
        painter->setBrush(bg);
        painter->setPen(QPen(outlineHairline(pal, 1.15), 1.0));
        painter->drawRoundedRect(r, 14.0, 14.0);
        painter->restore();
        return;
    }

    case PE_PanelButtonCommand: {
        const auto *btnOpt = qstyleoption_cast<const QStyleOptionButton *>(option);
        const bool isDefault = btnOpt && (btnOpt->features & QStyleOptionButton::DefaultButton);
        const bool isFlat = btnOpt && (btnOpt->features & QStyleOptionButton::Flat);
        if (isFlat && !hovered && !sunken && !checked)
            return;

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        const QRectF r = QRectF(option->rect).adjusted(1.0, 1.0, -1.0, -1.0);
        const qreal radius = qMin(r.height() * 0.5, 13.0);

        QColor fill;
        QColor border = Qt::transparent;
        if (!enabled) {
            fill = withAlpha(tonalContainer(pal, 2), 0.55);
        } else if (isDefault || checked) {
            fill = sunken ? acc.darker(112) : (hovered ? acc.lighter(108) : acc);
        } else {
            fill = tonalContainer(pal, hovered ? 3 : 2);
            if (sunken)
                fill = mix(fill, acc, 0.18);
            border = outlineHairline(pal, hovered ? 1.1 : 0.75);
        }
        if (focused && !isDefault)
            border = withAlpha(acc, 0.85);

        painter->setBrush(fill);
        painter->setPen(border == Qt::transparent ? Qt::NoPen : QPen(border, focused ? 1.5 : 1.0));
        painter->drawRoundedRect(r, radius, radius);
        painter->restore();
        return;
    }

    case PE_PanelButtonTool: {
        if (!hovered && !sunken && !checked)
            return;
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        const QRectF r = QRectF(option->rect).adjusted(1.5, 1.5, -1.5, -1.5);
        const qreal radius = qMin(r.height() * 0.5, 10.0);
        QColor fill;
        if (checked) {
            fill = withAlpha(acc, sunken ? 0.28 : (hovered ? 0.24 : 0.19));
        } else if (sunken) {
            fill = withAlpha(acc, 0.18);
        } else {
            fill = withAlpha(pal.color(QPalette::WindowText), isDark(pal) ? 0.10 : 0.07);
        }
        painter->setBrush(fill);
        painter->setPen(checked ? QPen(withAlpha(acc, 0.35), 1.0) : Qt::NoPen);
        painter->drawRoundedRect(r, radius, radius);
        painter->restore();
        return;
    }

    case PE_PanelLineEdit: {
        if (widget && qobject_cast<const QComboBox *>(widget->parentWidget()))
            return;
        if (widget && qobject_cast<const QAbstractSpinBox *>(widget->parentWidget()))
            return;
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        const QRectF r = QRectF(option->rect).adjusted(1.0, 1.0, -1.0, -1.0);
        const QColor fill = enabled ? mix(pal.color(QPalette::Base), acc, 0.035)
                                    : withAlpha(tonalContainer(pal, 1), 0.6);
        const QColor border = focused ? acc : outlineHairline(pal, hovered ? 1.4 : 0.95);
        painter->setBrush(fill);
        painter->setPen(QPen(border, focused ? 1.6 : 1.0));
        painter->drawRoundedRect(r, 11.0, 11.0);
        painter->restore();
        return;
    }

    case PE_PanelItemViewRow:
        return;

    case PE_PanelItemViewItem: {
        const auto *vopt = qstyleoption_cast<const QStyleOptionViewItem *>(option);
        const bool selected = option->state & State_Selected;
        if (!selected && !hovered) {
            if (vopt && (vopt->features & QStyleOptionViewItem::Alternate)) {
                painter->fillRect(option->rect, pal.color(QPalette::AlternateBase));
            }
            return;
        }
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);

        const auto pos = vopt ? vopt->viewItemPosition : QStyleOptionViewItem::OnlyOne;
        const qreal leftInset =
            (pos == QStyleOptionViewItem::Middle || pos == QStyleOptionViewItem::End) ? 0.0 : 4.0;
        const qreal rightInset =
            (pos == QStyleOptionViewItem::Beginning || pos == QStyleOptionViewItem::Middle) ? 0.0
                                                                                            : 4.0;
        const QRectF r = QRectF(option->rect).adjusted(leftInset, 1.5, -rightInset, -1.5);
        const qreal radius =
            (pos == QStyleOptionViewItem::Middle) ? 0.0 : 9.0;

        QColor fill = selected ? withAlpha(acc, isDark(pal) ? 0.26 : 0.17)
                               : withAlpha(pal.color(QPalette::WindowText), isDark(pal) ? 0.08 : 0.055);
        if (selected && hovered)
            fill = withAlpha(acc, isDark(pal) ? 0.32 : 0.22);

        painter->setPen(Qt::NoPen);
        painter->setBrush(fill);
        if (pos == QStyleOptionViewItem::OnlyOne || pos == QStyleOptionViewItem::Invalid) {
            painter->drawRoundedRect(r, radius, radius);
        } else {
            painter->drawRoundedRect(r, radius, radius);
        }

        if (selected && (pos == QStyleOptionViewItem::OnlyOne ||
                         pos == QStyleOptionViewItem::Invalid ||
                         pos == QStyleOptionViewItem::Beginning)) {
            const qreal pillH = qBound(10.0, r.height() * 0.48, 18.0);
            const QRectF indicator(r.left() + 2.5, r.center().y() - pillH * 0.5, 3.2, pillH);
            painter->setBrush(acc);
            painter->drawRoundedRect(indicator, 1.6, 1.6);
        }
        painter->restore();
        return;
    }

    case PE_IndicatorCheckBox: {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        const qreal s = qMin(qMin(option->rect.width(), option->rect.height()), 18);
        const QRectF box(option->rect.center().x() - s * 0.5 + 0.5,
                         option->rect.center().y() - s * 0.5 + 0.5, s - 1.0, s - 1.0);
        const bool tristate = option->state & State_NoChange;
        if (checked || tristate) {
            painter->setBrush(enabled ? (hovered ? acc.lighter(108) : acc) : withAlpha(acc, 0.45));
            painter->setPen(Qt::NoPen);
            painter->drawRoundedRect(box, 5.5, 5.5);

            QPen markPen(onAccentColor(pal), 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            painter->setPen(markPen);
            if (tristate) {
                painter->drawLine(QPointF(box.left() + 4.0, box.center().y()),
                                  QPointF(box.right() - 4.0, box.center().y()));
            } else {
                QPainterPath mark;
                mark.moveTo(box.left() + box.width() * 0.24, box.top() + box.height() * 0.52);
                mark.lineTo(box.left() + box.width() * 0.44, box.top() + box.height() * 0.72);
                mark.lineTo(box.left() + box.width() * 0.78, box.top() + box.height() * 0.30);
                painter->drawPath(mark);
            }
        } else {
            painter->setBrush(hovered ? tonalContainer(pal, 2) : Qt::transparent);
            painter->setPen(QPen(focused ? acc : withAlpha(pal.color(QPalette::WindowText), 0.38), 1.5));
            painter->drawRoundedRect(box, 5.5, 5.5);
        }
        painter->restore();
        return;
    }

    case PE_IndicatorRadioButton: {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        const qreal s = qMin(qMin(option->rect.width(), option->rect.height()), 18);
        const QRectF circle(option->rect.center().x() - s * 0.5 + 0.5,
                            option->rect.center().y() - s * 0.5 + 0.5, s - 1.0, s - 1.0);
        if (checked) {
            painter->setBrush(Qt::NoBrush);
            painter->setPen(QPen(enabled ? acc : withAlpha(acc, 0.45), 1.8));
            painter->drawEllipse(circle);
            const QRectF dot = circle.adjusted(4.2, 4.2, -4.2, -4.2);
            painter->setPen(Qt::NoPen);
            painter->setBrush(enabled ? acc : withAlpha(acc, 0.45));
            painter->drawEllipse(dot);
        } else {
            painter->setBrush(hovered ? tonalContainer(pal, 2) : Qt::transparent);
            painter->setPen(QPen(focused ? acc : withAlpha(pal.color(QPalette::WindowText), 0.38), 1.5));
            painter->drawEllipse(circle);
        }
        painter->restore();
        return;
    }

    case PE_IndicatorArrowDown:
        drawChevron(painter, option->rect, pal.color(QPalette::WindowText), 0.0);
        return;
    case PE_IndicatorArrowUp:
        drawChevron(painter, option->rect, pal.color(QPalette::WindowText), 180.0);
        return;
    case PE_IndicatorArrowRight:
        drawChevron(painter, option->rect, pal.color(QPalette::WindowText), -90.0);
        return;
    case PE_IndicatorArrowLeft:
        drawChevron(painter, option->rect, pal.color(QPalette::WindowText), 90.0);
        return;

    default:
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    }
}

void OwoStyle::drawControl(ControlElement element, const QStyleOption *option, QPainter *painter,
                           const QWidget *widget) const {
    if (!option || !painter)
        return;

    const QPalette &pal = option->palette;
    const QColor acc = accentColor(pal);

    switch (element) {
    case CE_PushButtonBevel:
        drawPrimitive(PE_PanelButtonCommand, option, painter, widget);
        return;

    case CE_PushButtonLabel: {
        if (const auto *btn = qstyleoption_cast<const QStyleOptionButton *>(option)) {
            QStyleOptionButton copy(*btn);
            const bool primary =
                (btn->features & QStyleOptionButton::DefaultButton) || (btn->state & State_On);
            if (primary && (btn->state & State_Enabled)) {
                copy.palette.setColor(QPalette::ButtonText, onAccentColor(pal));
            }
            QProxyStyle::drawControl(element, &copy, painter, widget);
            return;
        }
        break;
    }

    case CE_ItemViewItem: {
        if (const auto *vopt = qstyleoption_cast<const QStyleOptionViewItem *>(option)) {
            QStyleOptionViewItem copy(*vopt);
            copy.state &= ~State_HasFocus;
            // Tonal selection capsule keeps primary ink legible on soft Monet tints
            if (copy.state & State_Selected) {
                copy.palette.setColor(QPalette::HighlightedText, pal.color(QPalette::Text));
            }
            drawPrimitive(PE_PanelItemViewItem, &copy, painter, widget);
            QStyleOptionViewItem contentCopy(copy);
            contentCopy.state &= ~State_Selected;
            contentCopy.backgroundBrush = Qt::NoBrush;
            QProxyStyle::drawControl(element, &contentCopy, painter, widget);
            return;
        }
        break;
    }

    case CE_TabBarTabShape: {
        if (const auto *tab = qstyleoption_cast<const QStyleOptionTab *>(option)) {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            const bool selected = tab->state & State_Selected;
            const bool hovered = (tab->state & State_Enabled) && (tab->state & State_MouseOver);
            const QRectF r = QRectF(tab->rect).adjusted(2.5, 3.0, -2.5, -3.0);

            if (selected) {
                painter->setBrush(pal.color(QPalette::Base));
                painter->setPen(QPen(outlineHairline(pal, 0.9), 1.0));
                painter->drawRoundedRect(r, 9.5, 9.5);

                const qreal indW = qBound(14.0, r.width() * 0.28, 28.0);
                const QRectF pill(r.center().x() - indW * 0.5, r.bottom() - 3.2, indW, 2.8);
                painter->setPen(Qt::NoPen);
                painter->setBrush(acc);
                painter->drawRoundedRect(pill, 1.4, 1.4);
            } else if (hovered) {
                painter->setPen(Qt::NoPen);
                painter->setBrush(withAlpha(pal.color(QPalette::WindowText), isDark(pal) ? 0.08 : 0.055));
                painter->drawRoundedRect(r, 9.5, 9.5);
            }
            painter->restore();
            return;
        }
        break;
    }

    case CE_MenuItem: {
        if (const auto *mi = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            if (mi->menuItemType == QStyleOptionMenuItem::Separator) {
                const qreal y = mi->rect.center().y() + 0.5;
                painter->setPen(QPen(outlineHairline(pal, 0.85), 1.0));
                painter->drawLine(QPointF(mi->rect.left() + 12.0, y),
                                  QPointF(mi->rect.right() - 12.0, y));
                painter->restore();
                return;
            }

            const bool active = (mi->state & State_Selected) && (mi->state & State_Enabled);
            const bool enabled = mi->state & State_Enabled;
            if (active) {
                const QRectF pill = QRectF(mi->rect).adjusted(4.0, 1.5, -4.0, -1.5);
                painter->setPen(Qt::NoPen);
                painter->setBrush(withAlpha(acc, isDark(pal) ? 0.28 : 0.16));
                painter->drawRoundedRect(pill, 8.5, 8.5);
            }

            QColor textCol = pal.color(QPalette::WindowText);
            if (compositorBlurAvailable() && isDark(pal))
                textCol = QColor(0xf7, 0xf4, 0xf3);
            if (!enabled)
                textCol = withAlpha(textCol, 0.42);

            int leftX = mi->rect.left() + 12;
            if (!mi->icon.isNull()) {
                const QPixmap pix = mi->icon.pixmap(16, 16, enabled ? QIcon::Normal : QIcon::Disabled);
                painter->drawPixmap(leftX, mi->rect.center().y() - 8, pix);
                leftX += 24;
            } else if (mi->checkType != QStyleOptionMenuItem::NotCheckable) {
                if (mi->checked) {
                    QPen cp(acc, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
                    painter->setPen(cp);
                    const qreal cy = mi->rect.center().y();
                    QPainterPath chk;
                    chk.moveTo(leftX + 2, cy);
                    chk.lineTo(leftX + 6, cy + 4);
                    chk.lineTo(leftX + 13, cy - 4);
                    painter->drawPath(chk);
                }
                leftX += 22;
            }

            const QString full = mi->text;
            const int tabIdx = full.indexOf(QLatin1Char('\t'));
            const QString label = (tabIdx >= 0 ? full.left(tabIdx) : full)
                                      .remove(QLatin1Char('&'));
            const QString shortcut = tabIdx >= 0 ? full.mid(tabIdx + 1) : QString();

            painter->setFont(mi->font);
            painter->setPen(textCol);
            const QRect textRect(leftX, mi->rect.top(), mi->rect.right() - leftX - 14,
                                 mi->rect.height());
            painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, label);

            if (!shortcut.isEmpty()) {
                painter->setPen(withAlpha(textCol, 0.58));
                painter->drawText(textRect.adjusted(0, 0, -6, 0),
                                  Qt::AlignVCenter | Qt::AlignRight, shortcut);
            }
            if (mi->menuItemType == QStyleOptionMenuItem::SubMenu) {
                drawChevron(painter,
                            QRectF(mi->rect.right() - 20, mi->rect.center().y() - 7, 14, 14),
                            withAlpha(textCol, 0.7), -90.0, 1.6);
            }
            painter->restore();
            return;
        }
        break;
    }

    case CE_ProgressBar: {
        if (const auto *pb = qstyleoption_cast<const QStyleOptionProgressBar *>(option)) {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            const qreal trackH = qMin<qreal>(8.0, pb->rect.height());
            const QRectF track(pb->rect.left() + 1.0, pb->rect.center().y() - trackH * 0.5,
                               pb->rect.width() - 2.0, trackH);
            painter->setPen(Qt::NoPen);
            painter->setBrush(tonalContainer(pal, 3));
            painter->drawRoundedRect(track, trackH * 0.5, trackH * 0.5);

            if (pb->maximum > pb->minimum && pb->progress > pb->minimum) {
                const qreal ratio = qBound(0.0,
                                           qreal(pb->progress - pb->minimum) /
                                               qreal(pb->maximum - pb->minimum),
                                           1.0);
                QRectF fillRect = track;
                fillRect.setWidth(qMax(trackH, track.width() * ratio));
                painter->setBrush(acc);
                painter->drawRoundedRect(fillRect, trackH * 0.5, trackH * 0.5);
            }
            painter->restore();
            return;
        }
        break;
    }

    case CE_Splitter: {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        const bool hovered = option->state & State_MouseOver;
        const QColor lineCol = hovered ? withAlpha(acc, 0.65) : outlineHairline(pal, 0.6);
        painter->setPen(QPen(lineCol, 1.0));
        if (option->state & State_Horizontal) {
            const int x = option->rect.center().x();
            painter->drawLine(x, option->rect.top() + 6, x, option->rect.bottom() - 6);
        } else {
            const int y = option->rect.center().y();
            painter->drawLine(option->rect.left() + 6, y, option->rect.right() - 6, y);
        }
        painter->restore();
        return;
    }

    default:
        break;
    }

    QProxyStyle::drawControl(element, option, painter, widget);
}

void OwoStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *option,
                                  QPainter *painter, const QWidget *widget) const {
    if (!option || !painter)
        return;

    const QPalette &pal = option->palette;
    const QColor acc = accentColor(pal);
    const bool enabled = option->state & State_Enabled;
    const bool hovered = enabled && (option->state & State_MouseOver);
    const bool focused = enabled && (option->state & State_HasFocus);

    if (control == CC_ComboBox) {
        if (const auto *cb = qstyleoption_cast<const QStyleOptionComboBox *>(option)) {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            const QRectF r = QRectF(cb->rect).adjusted(1.0, 1.0, -1.0, -1.0);
            const bool popupOpen = cb->state & State_On;
            const QColor fill =
                enabled ? tonalContainer(pal, hovered ? 3 : 2) : withAlpha(tonalContainer(pal, 1), 0.6);
            const QColor border =
                (focused || popupOpen) ? acc : outlineHairline(pal, hovered ? 1.3 : 0.85);
            painter->setBrush(fill);
            painter->setPen(QPen(border, (focused || popupOpen) ? 1.6 : 1.0));
            painter->drawRoundedRect(r, 11.0, 11.0);

            const QRect arrowRect = subControlRect(CC_ComboBox, cb, SC_ComboBoxArrow, widget);
            drawChevron(painter, arrowRect,
                        enabled ? pal.color(QPalette::WindowText)
                                : withAlpha(pal.color(QPalette::WindowText), 0.4),
                        popupOpen ? 180.0 : 0.0);
            painter->restore();
            return;
        }
    }

    if (control == CC_Slider) {
        if (const auto *sl = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            const QRect groove = subControlRect(CC_Slider, sl, SC_SliderGroove, widget);
            const QRect handle = subControlRect(CC_Slider, sl, SC_SliderHandle, widget);
            const bool horiz = (sl->orientation == Qt::Horizontal);

            QRectF track;
            if (horiz) {
                track = QRectF(groove.left() + 2.0, groove.center().y() - 3.0,
                               groove.width() - 4.0, 6.0);
            } else {
                track = QRectF(groove.center().x() - 3.0, groove.top() + 2.0, 6.0,
                               groove.height() - 4.0);
            }
            painter->setPen(Qt::NoPen);
            painter->setBrush(tonalContainer(pal, 3));
            painter->drawRoundedRect(track, 3.0, 3.0);

            QRectF activeTrack = track;
            if (horiz) {
                activeTrack.setRight(qBound(track.left(), qreal(handle.center().x()), track.right()));
            } else {
                activeTrack.setTop(qBound(track.top(), qreal(handle.center().y()), track.bottom()));
            }
            painter->setBrush(enabled ? acc : withAlpha(acc, 0.45));
            painter->drawRoundedRect(activeTrack, 3.0, 3.0);

            const qreal d = 17.0;
            const QRectF thumb(handle.center().x() - d * 0.5, handle.center().y() - d * 0.5, d, d);
            painter->setBrush(enabled ? (hovered ? acc.lighter(108) : acc) : tonalContainer(pal, 2));
            painter->drawEllipse(thumb);
            painter->setBrush(pal.color(QPalette::Base));
            painter->drawEllipse(thumb.adjusted(4.5, 4.5, -4.5, -4.5));
            painter->restore();
            return;
        }
    }

    if (control == CC_ScrollBar) {
        if (const auto *sb = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            const QRect slider = subControlRect(CC_ScrollBar, sb, SC_ScrollBarSlider, widget);
            if (slider.isValid() && !slider.isEmpty()) {
                const bool horiz = (sb->orientation == Qt::Horizontal);
                const qreal inset = hovered ? 1.5 : 2.5;
                const QRectF pill =
                    horiz ? QRectF(slider).adjusted(2.0, inset, -2.0, -inset)
                          : QRectF(slider).adjusted(inset, 2.0, -inset, -2.0);
                const qreal radius = qMin(pill.width(), pill.height()) * 0.5;
                const bool pressed =
                    (sb->activeSubControls & SC_ScrollBarSlider) && (sb->state & State_Sunken);
                const QColor col = pressed ? acc
                                           : withAlpha(pal.color(QPalette::WindowText),
                                                       hovered ? 0.48 : 0.28);
                painter->setPen(Qt::NoPen);
                painter->setBrush(col);
                painter->drawRoundedRect(pill, radius, radius);
            }
            painter->restore();
            return;
        }
    }

    QProxyStyle::drawComplexControl(control, option, painter, widget);
}

} // namespace owode
