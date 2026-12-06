// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.Material as MaterialControls
import Owo.Visuals
import Owo.Vendor.Dux.Widgets as Dux

// Qt owns editing, input methods, selection, clipboard, validators and actions.
// Only semantic color, geometry and the container skin are adapted here.
MaterialControls.TextField {
    id: control
    readonly property bool themeReady: ControlTheme.ready
    font: Tokens.body
    implicitHeight: Math.ceil(Math.max(52 * Tokens.densityScale, font.pixelSize * 2 + 20))
    leftPadding: 16
    rightPadding: 16
    topPadding: placeholderText.length > 0 && (activeFocus || length > 0) ? font.pixelSize + 8 : 12
    bottomPadding: 12
    selectByMouse: true
    hoverEnabled: true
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
        implicitWidth: 120
        implicitHeight: control.implicitHeight
        radius: Tokens.radiusM
        color: ControlTheme.roles.surfaceContainerHigh
        border.width: control.activeFocus ? 2 : 1
        border.color: !control.enabled ? ControlTheme.roles.outlineVariant : control.activeFocus ? ControlTheme.roles.primary : ControlTheme.roles.outline
    }
}
