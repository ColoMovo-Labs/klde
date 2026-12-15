// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Templates as T

T.TextField {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            contentWidth + leftPadding + rightPadding, 180)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             contentHeight + topPadding + bottomPadding, 36)

    leftPadding: 14
    rightPadding: 14
    topPadding: 7
    bottomPadding: 7

    color: control.enabled ? control.palette.text : Qt.alpha(control.palette.text, 0.38)
    selectionColor: Qt.alpha(control.palette.highlight, 0.32)
    selectedTextColor: control.palette.text
    placeholderTextColor: Qt.alpha(control.palette.text, 0.45)
    verticalAlignment: TextInput.AlignVCenter

    Text {
        x: control.leftPadding
        y: control.topPadding
        width: control.width - control.leftPadding - control.rightPadding
        height: control.height - control.topPadding - control.bottomPadding
        text: control.placeholderText
        font: control.font
        color: control.placeholderTextColor
        verticalAlignment: control.verticalAlignment
        visible: !control.length && !control.preeditText && (!control.activeFocus || control.horizontalAlignment !== Qt.AlignHCenter)
        elide: Text.ElideRight
    }

    background: Rectangle {
        implicitWidth: 180
        implicitHeight: 36
        radius: 12
        color: Qt.tint(control.palette.base, Qt.alpha(control.palette.highlight, 0.04))
        border.width: control.activeFocus ? 1.6 : 1
        border.color: control.activeFocus
                      ? control.palette.highlight
                      : Qt.alpha(control.palette.windowText, control.hovered ? 0.22 : 0.13)
        Behavior on border.color { ColorAnimation { duration: 130 } }
    }
}
