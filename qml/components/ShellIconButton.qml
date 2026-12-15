// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import Owo.Controls

// Shell glyphs and icon-only geometry on the validated Dux button behavior.
OwoButton {
    id: control
    useCustomContent: true
    property bool selected: false
    property bool toggle: false
    checkable: toggle
    checked: selected
    emphasized: selected
    implicitWidth: Tokens.controlHeight
    implicitHeight: Tokens.controlHeight
    minimumWidth: Tokens.controlHeight
    horizontalPadding: 0
    enableScaleAnimation: true
    Accessible.role: toggle ? Accessible.CheckBox : Accessible.Button
    Accessible.checkable: toggle
    Accessible.checked: selected
    contentItem: Item {
        Glyph {
            anchors.centerIn: parent
            name: control.iconName
            width: Tokens.iconM
            height: width
            lightInk: control.selected ? !Tokens.glassDark : Tokens.glassDark
            tintColor: control.selected ? Tokens.glassTextOnPrimary : control.hovered ? Tokens.glassPrimary : Tokens.glassIconTint
            opacity: control.enabled ? 1 : Tokens.mutedOpacity
        }
    }
    HoverHint {
        control: control
        hovering: control.hovered
        pressed: control.down
        text: control.text
    }
}
