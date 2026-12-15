// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Templates as T

T.CheckBox {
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
        radius: 6
        color: control.checkState !== Qt.Unchecked
               ? (control.enabled ? control.palette.highlight : Qt.alpha(control.palette.highlight, 0.4))
               : "transparent"
        border.width: control.checkState !== Qt.Unchecked ? 0 : 1.5
        border.color: control.activeFocus
                      ? control.palette.highlight
                      : Qt.alpha(control.palette.windowText, 0.36)

        Canvas {
            anchors.fill: parent
            visible: control.checkState !== Qt.Unchecked
            onPaint: {
                const ctx = getContext("2d");
                ctx.reset();
                ctx.strokeStyle = control.palette.highlightedText;
                ctx.lineWidth = 2.0;
                ctx.lineCap = "round";
                ctx.lineJoin = "round";
                ctx.beginPath();
                if (control.checkState === Qt.PartiallyChecked) {
                    ctx.moveTo(4, height * 0.5);
                    ctx.lineTo(width - 4, height * 0.5);
                } else {
                    ctx.moveTo(4.2, height * 0.52);
                    ctx.lineTo(7.8, height * 0.74);
                    ctx.lineTo(13.8, height * 0.30);
                }
                ctx.stroke();
            }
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
