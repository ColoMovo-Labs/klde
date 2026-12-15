// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Templates as T

T.MenuItem {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding, 34)

    leftPadding: 12
    rightPadding: 12
    topPadding: 6
    bottomPadding: 6
    spacing: 8

    contentItem: Text {
        text: control.text
        font: control.font
        color: control.enabled ? control.palette.windowText : Qt.alpha(control.palette.windowText, 0.38)
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        implicitWidth: 168
        implicitHeight: 34
        radius: 9
        visible: control.highlighted || control.hovered
        color: Qt.alpha(control.palette.highlight, 0.18)
    }
}
