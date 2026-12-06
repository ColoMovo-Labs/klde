// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.Material as MaterialControls
import Owo.Visuals
import Owo.Vendor.Dux.Widgets as Dux

MaterialControls.TextArea {
    id: control
    readonly property bool themeReady: ControlTheme.ready
    font: Tokens.body
    leftPadding: 16
    rightPadding: 16
    topPadding: 12
    bottomPadding: 12
    selectByMouse: true
    hoverEnabled: true
    wrapMode: TextEdit.Wrap
    color: enabled ? ControlTheme.roles.onSurface : Tokens.textDisabled
    placeholderTextColor: enabled ? ControlTheme.roles.onSurfaceVariant : Tokens.textDisabled
    selectedTextColor: ControlTheme.roles.onPrimary
    selectionColor: ControlTheme.roles.primary
    Accessible.role: Accessible.EditableText
    Accessible.focusable: enabled
    Accessible.readOnly: readOnly
    MaterialControls.Material.containerStyle: MaterialControls.Material.Filled
    MaterialControls.Material.theme: Tokens.darkMode ? MaterialControls.Material.Dark : MaterialControls.Material.Light
    MaterialControls.Material.accent: ControlTheme.roles.primary
    MaterialControls.Material.foreground: ControlTheme.roles.onSurface
    MaterialControls.Material.background: ControlTheme.roles.surfaceContainerHigh
    background: Dux.StyledRect {
        implicitWidth: 160
        implicitHeight: Math.ceil(96 * Tokens.densityScale)
        radius: Tokens.radiusM
        color: ControlTheme.roles.surfaceContainerHigh
        border.width: control.activeFocus ? 2 : 1
        border.color: !control.enabled ? ControlTheme.roles.outlineVariant : control.activeFocus ? ControlTheme.roles.primary : ControlTheme.roles.outline
        Dux.FocusRing {
            visible: control.activeFocus
        }
    }
}
