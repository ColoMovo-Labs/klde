// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import Owo.Controls
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

ShellPopup {
    id: root
    objectName: "sessionMenu"
    opaqueBackground: true
    width: Math.min(Tokens.panelWidth, parent ? parent.width - Tokens.space32 : Tokens.panelWidth)
    height: contentItem.implicitHeight + padding * 2
    onOpened: cancelLogout.forceActiveFocus(Qt.TabFocusReason)
    contentItem: ColumnLayout {
        spacing: Tokens.space16
        Label {
            objectName: "logoutDialogTitle"
            text: I18n.t("session.logout.title")
            font: Tokens.title
            color: ControlColors.readableOn(Tokens.textPrimary, Tokens.surfaceElevated)
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            Accessible.role: Accessible.Heading
        }
        Label {
            objectName: "logoutDialogDetail"
            text: I18n.t("session.logout.detail")
            font: Tokens.body
            color: ControlColors.readableOn(Tokens.textSecondary, Tokens.surfaceElevated)
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
        }
        RowLayout {
            Layout.alignment: Qt.AlignRight
            OwoButton {
                id: cancelLogout
                objectName: "cancelLogout"
                text: I18n.t("session.logout.cancel")
                onClicked: root.close()
            }
            OwoButton {
                objectName: "confirmLogout"
                text: I18n.t("session.logout.confirm")
                emphasized: true
                enabled: Shell.session.managed
                onClicked: Shell.session.logout()
            }
        }
    }
}
