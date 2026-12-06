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
    readonly property var caps: Shell.windowManager.capabilities
    readonly property var modes: [WindowManagerBackend.Floating, WindowManagerBackend.ClassicTiling]
    function windowCountFor(workspaceId: string): int {
        let count = 0;
        for (const win of Shell.windowManager.windows) {
            if (win.onAllWorkspaces || win.workspaceId === workspaceId || (win.workspaceIds || []).indexOf(workspaceId) >= 0)
                ++count;
        }
        return count;
    }
    spacing: Tokens.space16

    SettingsSection {
        title: I18n.t("settings.page.workspaces")
        subtitle: I18n.t(root.caps.workspaceLayouts ? "settings.workspaces.help" : "settings.workspaces.unsupported")

        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            OwoTextField {
                id: newWorkspaceName
                objectName: "workspaceNewName"
                Layout.fillWidth: true
                enabled: root.caps.workspaceManagement === true && Shell.windowManager.workspaces.length < 20
                placeholderText: I18n.t("settings.workspaces.new-name")
                maximumLength: 80
                onAccepted: {
                    if (Shell.windowManager.createWorkspace(text.trim()))
                        clear();
                }
            }
            OwoButton {
                objectName: "workspaceCreate"
                iconName: "add"
                text: I18n.t("settings.workspaces.add")
                emphasized: true
                enabled: root.caps.workspaceManagement === true && Shell.windowManager.workspaces.length < 20
                onClicked: {
                    if (Shell.windowManager.createWorkspace(newWorkspaceName.text.trim()))
                        newWorkspaceName.clear();
                }
            }
        }

        Repeater {
            model: Shell.windowManager.workspaces
            delegate: RowLayout {
                id: workspaceRow
                required property var modelData
                readonly property bool isCurrent: modelData.id === Shell.windowManager.activeWorkspace
                readonly property int winCount: root.windowCountFor(modelData.id)
                Layout.fillWidth: true
                spacing: Tokens.space8
                OwoButton {
                    objectName: "workspaceActivate-" + workspaceRow.modelData.id
                    minimumWidth: Math.round(72 * Tokens.densityScale)
                    emphasized: workspaceRow.isCurrent
                    text: workspaceRow.isCurrent ? I18n.t("settings.workspaces.current") : (workspaceRow.winCount > 0 ? I18n.t("settings.workspaces.switch") + " (" + workspaceRow.winCount + ")" : I18n.t("settings.workspaces.switch"))
                    onClicked: Shell.windowManager.activateWorkspace(workspaceRow.modelData.id)
                }
                OwoTextField {
                    id: nameField
                    objectName: "workspaceName-" + workspaceRow.modelData.id
                    text: workspaceRow.modelData.displayName || I18n.t("settings.workspaces.name").arg(workspaceRow.modelData.name)
                    readOnly: root.caps.workspaceManagement !== true
                    maximumLength: 80
                    Accessible.name: I18n.t("settings.workspaces.rename")
                    Layout.fillWidth: true
                    function commitRename(): void {
                        if (text.trim().length > 0 && text !== workspaceRow.modelData.displayName)
                            Shell.windowManager.renameWorkspace(workspaceRow.modelData.id, text.trim());
                    }
                    onAccepted: commitRename()
                    onEditingFinished: commitRename()
                }
                OwoSelect {
                    id: layoutChoice
                    Layout.preferredWidth: Math.round(140 * Tokens.densityScale)
                    enabled: root.caps.workspaceLayouts === true
                    model: [I18n.t("shell.workspace.floating"), I18n.t("shell.workspace.tiled")]
                    currentIndex: root.modes.indexOf(workspaceRow.modelData.layout)
                    Accessible.name: I18n.t("settings.workspaces.name").arg(workspaceRow.modelData.name)
                    onActivated: index => {
                        Shell.windowManager.setWorkspaceLayout(workspaceRow.modelData.id, root.modes[index]);
                        layoutChoice.currentIndex = Qt.binding(() => root.modes.indexOf(workspaceRow.modelData.layout));
                    }
                }
                ShellIconButton {
                    iconName: "minus"
                    text: I18n.t("settings.workspaces.remove")
                    enabled: root.caps.workspaceManagement === true && Shell.windowManager.workspaces.length > 1
                    onClicked: Shell.windowManager.removeWorkspace(workspaceRow.modelData.id)
                }
            }
        }
        SystemSettingsButton {
            panel: "kcm_kwinrules"
            label: I18n.t("settings.bridge.window-rules")
        }
    }
}
