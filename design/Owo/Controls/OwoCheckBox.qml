// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.Material as MaterialControls
import Owo.Visuals
import Owo.Vendor.Dux.Widgets as Dux

MaterialControls.CheckBox {
    id: control
    readonly property bool themeReady: ControlTheme.ready
    font: Tokens.body
    spacing: 10
    hoverEnabled: true
    implicitHeight: Math.ceil(Math.max(40 * Tokens.densityScale, implicitContentHeight + 12))
    Accessible.role: Accessible.CheckBox
    Accessible.name: text
    Accessible.checkable: true
    Accessible.checked: checked
    Accessible.focusable: enabled
    Accessible.focused: activeFocus
    MaterialControls.Material.theme: Tokens.darkMode ? MaterialControls.Material.Dark : MaterialControls.Material.Light
    MaterialControls.Material.accent: ControlTheme.roles.primary
    MaterialControls.Material.foreground: ControlTheme.roles.onSurface

    indicator: Item {
        implicitWidth: 24
        implicitHeight: 24
        x: control.leftPadding
        y: Math.round((control.height - height) / 2)

        Rectangle {
            anchors.centerIn: parent
            width: 20
            height: 20
            radius: 6
            color: control.checked ? ControlTheme.roles.primary : "transparent"
            border.width: control.checked ? 0 : 2
            border.color: !control.enabled ? ControlTheme.roles.outlineVariant
                : control.hovered || control.activeFocus ? ControlTheme.roles.primary
                : ControlTheme.roles.outline

            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                color: control.checked ? ControlTheme.roles.onPrimary : ControlTheme.roles.primary
                opacity: !control.enabled ? 0 : control.down ? 0.14 : control.hovered ? 0.08 : 0
                visible: opacity > 0
            }

            Image {
                anchors.centerIn: parent
                width: 14
                height: 14
                visible: control.checked
                sourceSize.width: 14
                sourceSize.height: 14
                readonly property bool lightGlyph: (ControlTheme.roles.onPrimary.r * 0.299 + ControlTheme.roles.onPrimary.g * 0.587 + ControlTheme.roles.onPrimary.b * 0.114) > 0.55
                source: Assets.root + "icons/check" + (lightGlyph ? "-light" : "") + ".svg"
                Accessible.ignored: true
            }

            Behavior on color {
                enabled: !Tokens.reducedMotion
                ColorAnimation { duration: 120 }
            }
        }

        Dux.FocusRing {
            visible: control.visualFocus
        }
    }
}
