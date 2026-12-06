// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.Material as MaterialControls
import Owo.Visuals
import Owo.Vendor.Dux.Widgets as Dux

// Qt retains the model, delegate, popup, keyboard and accessibility behavior.
// Dux supplies only the two rounded container surfaces and keyboard focus ring:
// Qt 6.8's Material ComboBox does not apply roundedScale to these containers.
MaterialControls.ComboBox {
    id: control
    readonly property bool themeReady: ControlTheme.ready
    Accessible.role: Accessible.ComboBox
    Accessible.focusable: enabled
    font: Tokens.body
    implicitHeight: Math.ceil(Math.max(48 * Tokens.densityScale, Tokens.body.pixelSize + 32))
    hoverEnabled: true
    MaterialControls.Material.theme: Tokens.darkMode ? MaterialControls.Material.Dark : MaterialControls.Material.Light
    MaterialControls.Material.accent: ControlTheme.roles.primary
    MaterialControls.Material.primary: ControlTheme.roles.primary
    MaterialControls.Material.foreground: ControlTheme.roles.onSurface
    MaterialControls.Material.background: ControlTheme.roles.surfaceContainerHigh
    background: Dux.StyledRect {
        implicitWidth: 140
        radius: Tokens.radiusM
        color: ControlTheme.roles.surfaceContainerHigh
        border.width: control.activeFocus ? 2 : 1
        border.color: control.activeFocus ? ControlTheme.roles.primary : ControlTheme.roles.outline
        Dux.FocusRing {
            visible: control.visualFocus
        }
    }
    popup.background: Dux.StyledRect {
        radius: Tokens.radiusM
        color: ControlTheme.roles.surfaceContainerHigh
        border.width: 1
        border.color: ControlTheme.roles.outlineVariant
    }
    popup.enter: Transition {
        enabled: !Tokens.reducedMotion
        NumberAnimation {
            property: "opacity"
            from: 0
            to: 1
            duration: Tokens.springEffectsFast.duration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Tokens.springEffectsFast.curve
        }
    }
    popup.exit: Transition {
        enabled: !Tokens.reducedMotion
        NumberAnimation {
            property: "opacity"
            from: 1
            to: 0
            duration: Tokens.springEffectsFast.duration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Tokens.springEffectsFast.curve
        }
    }
}
