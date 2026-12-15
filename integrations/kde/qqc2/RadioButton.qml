// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Templates as T

T.RadioButton {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding,
                             implicitIndicatorHeight + topPadding + bottomPadding, 30)

    padding: 4
    spacing: 8

    indicator: Rectangle {
        implicitWidth: 18
        implicitHeight: 18
        x: control.text ? (control.mirrored ? control.width - width - control.rightPadding : control.leftPadding)
                        : control.leftPadding + (control.availableWidth - width) * 0.5
        y: control.topPadding + (control.availableHeight - height) * 0.5
        radius: 9
        color: "transparent"
        border.width: control.checked ? 1.8 : 1.5
        border.color: control.checked || control.activeFocus
                      ? control.palette.highlight
                      : Qt.alpha(control.palette.windowText, 0.36)

        Rectangle {
            width: 9
            height: 9
            radius: 4.5
            anchors.centerIn: parent
            visible: control.checked
            color: control.enabled ? control.palette.highlight : Qt.alpha(control.palette.highlight, 0.4)
        }
    }

    contentItem: Text {
        leftPadding: control.indicator && !control.mirrored ? control.indicator.width + control.spacing : 0
        rightPadding: control.indicator && control.mirrored ? control.indicator.width + control.spacing : 0
        text: control.text
        font: control.font
        color: control.enabled ? control.palette.windowText : Qt.alpha(control.palette.windowText, 0.38)
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
