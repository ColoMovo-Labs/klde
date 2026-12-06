// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.Material as MaterialControls
import Owo.Visuals
import Owo.Vendor.Dux.Widgets as Dux

MaterialControls.Menu {
    id: control
    font: Tokens.body
    MaterialControls.Material.theme: Tokens.darkMode ? MaterialControls.Material.Dark : MaterialControls.Material.Light
    MaterialControls.Material.accent: ControlTheme.roles.primary
    MaterialControls.Material.foreground: ControlTheme.roles.onSurface
    MaterialControls.Material.background: ControlTheme.roles.surfaceContainerHigh
    background: Dux.StyledRect {
        radius: Tokens.radiusM
        color: ControlTheme.roles.surfaceContainerHigh
        border.width: 1
        border.color: ControlTheme.roles.outlineVariant
    }
    enter.enabled: !Tokens.reducedMotion
    exit.enabled: !Tokens.reducedMotion
}
