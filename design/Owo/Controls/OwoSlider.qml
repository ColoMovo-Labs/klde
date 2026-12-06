// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.Material as MaterialControls
import Owo.Visuals
import Owo.Vendor.Dux.Widgets as Dux

// Real Qt Slider handles drag, touch, keyboard, RTL, range and accessibility.
// Expressive segmented tracks and the vertical handle are visual delegates.
MaterialControls.Slider {
    id: control
    readonly property bool themeReady: ControlTheme.ready
    property real trackHeight: 16
    // Qt 6.8's generic QML Slider accessibility role reads these property names.
    readonly property real minimumValue: Math.min(from, to)
    readonly property real maximumValue: Math.max(from, to)
    readonly property real handleWidth: pressed ? 2 : 4
    implicitWidth: 200
    implicitHeight: Math.max(48, trackHeight + 16)
    leftPadding: 6
    rightPadding: 6
    topPadding: 8
    bottomPadding: 8
    wheelEnabled: false
    Accessible.role: Accessible.Slider
    Accessible.focusable: enabled
    MaterialControls.Material.theme: Tokens.darkMode ? MaterialControls.Material.Dark : MaterialControls.Material.Light
    MaterialControls.Material.accent: ControlTheme.roles.primary
    background: Item {
        x: control.leftPadding
        y: control.topPadding + (control.availableHeight - height) / 2
        width: control.availableWidth
        height: control.trackHeight
        readonly property real center: control.visualPosition * (width - control.handleWidth) + control.handleWidth / 2
        Dux.StyledRect {
            x: 0
            width: Math.max(0, parent.center - 6)
            height: parent.height
            topLeftRadius: control.mirrored ? 2 : height / 2
            bottomLeftRadius: topLeftRadius
            topRightRadius: control.mirrored ? height / 2 : 2
            bottomRightRadius: topRightRadius
            color: !control.enabled ? Tokens.textDisabled : control.mirrored ? ControlTheme.roles.secondaryContainer : ControlTheme.roles.primary
        }
        Dux.StyledRect {
            x: parent.center + 6
            width: Math.max(0, parent.width - x)
            height: parent.height
            topLeftRadius: control.mirrored ? height / 2 : 2
            bottomLeftRadius: topLeftRadius
            topRightRadius: control.mirrored ? 2 : height / 2
            bottomRightRadius: topRightRadius
            color: !control.enabled ? ControlTheme.roles.outlineVariant : control.mirrored ? ControlTheme.roles.primary : ControlTheme.roles.secondaryContainer
        }
    }
    handle: Dux.StyledRect {
        x: control.leftPadding + control.visualPosition * (control.availableWidth - width)
        y: control.topPadding + (control.availableHeight - height) / 2
        width: control.handleWidth
        height: control.trackHeight + 16
        radius: width / 2
        color: control.enabled ? ControlTheme.roles.primary : Tokens.textDisabled
        Dux.FocusRing {
            visible: control.visualFocus
        }
    }
}
