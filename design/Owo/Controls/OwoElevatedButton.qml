// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Effects
import Owo.Visuals

OwoButton {
    id: root
    variant: "tonal"
    backgroundColor: ControlTheme.roles.surfaceContainerLow
    textColor: ControlTheme.roles.primary
    // Same Dux button interaction; Qt's public effect only supplies elevation.
    background.layer.enabled: Tokens.shadowsEnabled && GraphicsInfo.api !== GraphicsInfo.Software
    background.layer.effect: MultiEffect {
        shadowEnabled: true
        shadowColor: Tokens.shadow
        shadowOpacity: root.enabled ? (root.hovered ? 0.28 : 0.18) : 0.08
        shadowBlur: 0.35
        shadowVerticalOffset: root.pressed ? 1 : root.hovered ? 3 : 2
        blurMax: 16
    }
    border.width: GraphicsInfo.api === GraphicsInfo.Software ? 1 : 0
}
