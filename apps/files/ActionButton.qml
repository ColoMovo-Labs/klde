// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: control
    property bool emphasis: false
    property string glyph: ""
    implicitHeight: 40
    implicitWidth: implicitContentWidth + 28
    padding: 12
    hoverEnabled: true
    opacity: enabled ? 1 : 0.4
    contentItem: RowLayout {
        spacing: 8
        FileSymbol {
            visible: control.glyph.length > 0
            name: control.glyph
            ink: control.emphasis ? Theme.colors.onPrimary : Theme.colors.textPrimary
            Layout.alignment: Qt.AlignVCenter
        }
        Text {
            visible: text.length > 0
            text: control.text
            font: control.font
            color: control.emphasis ? Theme.colors.onPrimary : Theme.colors.textPrimary
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            Layout.fillWidth: true
        }
    }
    background: Rectangle {
        radius: control.down ? 12 : 20
        color: control.emphasis ? Theme.colors.primary : control.hovered || control.down ? Theme.colors.primaryContainer : Theme.colors.surfaceContainer
        border.width: control.visualFocus ? 2 : 0
        border.color: Theme.colors.primary
        Behavior on radius {
            NumberAnimation {
                duration: Files.reducedMotion ? 0 : 160
                easing.type: Easing.OutCubic
            }
        }
        Behavior on color {
            ColorAnimation {
                duration: Files.reducedMotion ? 0 : 160
            }
        }
    }
    ToolTip.visible: hovered && ToolTip.text.length > 0
    ToolTip.delay: 500
}
