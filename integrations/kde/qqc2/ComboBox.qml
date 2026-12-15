// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Templates as T
import QtQuick.Window

T.ComboBox {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding, 140)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding, 36)

    leftPadding: 14
    rightPadding: 34
    topPadding: 6
    bottomPadding: 6

    delegate: ItemDelegate {
        width: ListView.view ? ListView.view.width : control.width
        text: control.textRole
              ? (Array.isArray(control.model) ? modelData[control.textRole] : model[control.textRole])
              : modelData
        highlighted: control.highlightedIndex === index
    }

    indicator: Canvas {
        x: control.mirrored ? control.padding : control.width - width - 10
        y: (control.height - height) * 0.5
        width: 14
        height: 14
        onPaint: {
            const ctx = getContext("2d");
            ctx.reset();
            ctx.strokeStyle = control.palette.windowText;
            ctx.lineWidth = 1.75;
            ctx.lineCap = "round";
            ctx.lineJoin = "round";
            ctx.beginPath();
            ctx.moveTo(3, 5);
            ctx.lineTo(7, 9);
            ctx.lineTo(11, 5);
            ctx.stroke();
        }
    }

    contentItem: Text {
        text: control.displayText
        font: control.font
        color: control.enabled ? control.palette.windowText : Qt.alpha(control.palette.windowText, 0.38)
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        implicitWidth: 140
        implicitHeight: 36
        radius: 12
        color: Qt.tint(control.palette.button,
                       Qt.alpha(control.palette.highlight, control.hovered ? 0.12 : 0.06))
        border.width: control.visualFocus || control.popup.visible ? 1.6 : 1
        border.color: control.visualFocus || control.popup.visible
                      ? control.palette.highlight
                      : Qt.alpha(control.palette.windowText, 0.12)
    }

    popup: T.Popup {
        y: control.height + 4
        width: control.width
        height: Math.min(contentItem.implicitHeight + topPadding + bottomPadding, 260)
        padding: 6

        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: control.delegateModel
            currentIndex: control.highlightedIndex
            boundsBehavior: Flickable.StopAtBounds
        }

        background: Rectangle {
            radius: 14
            color: Qt.tint(control.palette.base, Qt.alpha(control.palette.highlight, 0.05))
            border.width: 1
            border.color: Qt.alpha(control.palette.windowText, 0.14)
        }
    }
}
