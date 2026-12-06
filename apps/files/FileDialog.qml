// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls

Dialog {
    id: control
    property bool cancelEnabled: true
    property string acceptText: Files.chinese ? "确定" : "OK"
    padding: 24
    header: Label {
        text: control.title
        color: Theme.colors.textPrimary
        font.pixelSize: 20
        font.weight: Font.DemiBold
        padding: 24
        bottomPadding: 12
        wrapMode: Text.WordWrap
    }
    footer: DialogButtonBox {
        padding: 16
        spacing: 8
        alignment: Qt.AlignRight
        ActionButton {
            visible: control.cancelEnabled
            text: Files.chinese ? "取消" : "Cancel"
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
        ActionButton {
            text: control.acceptText
            emphasis: true
            DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
        }
        background: Item {}
    }
    background: Rectangle {
        color: Theme.colors.surfaceElevated
        radius: 28
        border.color: Theme.colors.outline
    }
}
