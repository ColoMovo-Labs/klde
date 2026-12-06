// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import Owo.Visuals
import Owo.Controls
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

ColumnLayout {
    id: root
    spacing: 20

    SettingsSection {
        title: I18n.t("shell.shortcut.title")
        subtitle: I18n.t("shell.shortcut.help")

        Label {
            visible: Shell.session.managed
            text: I18n.t("shell.shortcut.workspace-global")
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            font: Tokens.caption
            color: Tokens.textSecondary
        }
        OwoButton {
            visible: Shell.session.managed && Shell.systemSettings.entries.some(
                entry => entry.id === "kcm_keys" && entry.available)
            text: I18n.t("shell.shortcut.open-global")
            emphasized: true
            onClicked: Shell.systemSettings.open("kcm_keys")
        }
        Repeater {
            model: Shell.shortcuts.actions
            delegate: RowLayout {
                id: shortcutRow
                required property var modelData
                visible: modelData.scope === "application"
                Layout.fillWidth: true
                spacing: Tokens.space12
                Label {
                    text: I18n.s(shortcutRow.modelData.label)
                    font: Tokens.body
                    color: Tokens.textPrimary
                    Layout.fillWidth: true
                }
                OwoTextField {
                    Layout.preferredWidth: Tokens.panelWidth / 2
                    text: shortcutRow.modelData.sequence
                    Accessible.name: I18n.t("shell.shortcut.field").arg(I18n.s(shortcutRow.modelData.label))
                    onEditingFinished: Shell.shortcuts.rebind(shortcutRow.modelData.id, text)
                }
            }
        }
        Label {
            text: I18n.s(Shell.shortcuts.lastError)
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: Tokens.error
            visible: text.length > 0
        }
        OwoButton {
            text: I18n.t("shell.shortcut.reset")
            onClicked: Shell.shortcuts.resetDefaults()
        }
    }
}
