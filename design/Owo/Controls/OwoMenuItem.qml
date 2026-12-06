// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.Material as MaterialControls
import Owo.Visuals

MaterialControls.MenuItem {
    font: Tokens.body
    implicitHeight: Math.ceil(Math.max(48 * Tokens.densityScale, font.pixelSize + 24))
    Accessible.name: text
    Accessible.focusable: enabled
    MaterialControls.Material.theme: Tokens.darkMode ? MaterialControls.Material.Dark : MaterialControls.Material.Light
    MaterialControls.Material.accent: ControlTheme.roles.primary
    MaterialControls.Material.foreground: ControlTheme.roles.onSurface
}
