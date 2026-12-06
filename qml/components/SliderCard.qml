// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Owo.Visuals
import Owo.Controls

ColumnLayout {
    id: root
    required property string label
    required property string iconName
    property int value: 0
    property string unit: "%"
    property int maximumValue: 100
    property int minimumValue: 0
    readonly property bool themeReady: control.themeReady
    signal valueRequested(int requestedValue)
    Layout.fillWidth: true
    spacing: Tokens.space4

    RowLayout {
        Layout.fillWidth: true
        spacing: Tokens.space8
        Glyph {
            name: root.iconName
            tintColor: root.enabled ? Tokens.primary : Tokens.textDisabled
            Layout.preferredWidth: Tokens.iconS
            Layout.preferredHeight: Tokens.iconS
            opacity: root.enabled ? 1 : Tokens.mutedOpacity
            Accessible.ignored: true
        }
        Label {
            Layout.fillWidth: true
            text: root.label
            font: Tokens.label
            color: root.enabled ? Tokens.textPrimary : Tokens.textDisabled
            elide: Text.ElideRight
            Accessible.ignored: true
        }
        Label {
            text: I18n.number(root.value, 0) + root.unit
            font: Tokens.label
            color: root.enabled ? Tokens.textSecondary : Tokens.textDisabled
            Accessible.ignored: true
        }
    }

    OwoSlider {
        id: control
        Layout.fillWidth: true
        from: root.minimumValue
        to: root.maximumValue
        stepSize: 1
        value: root.value
        Accessible.name: root.label
        onMoved: root.valueRequested(Math.round(value))
        HoverHint {
            control: control
            hovering: control.hovered
            pressed: control.pressed
            text: root.label
        }
    }
}
