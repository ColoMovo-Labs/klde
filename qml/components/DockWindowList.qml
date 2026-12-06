// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Owo.Controls
import Owo.Visuals
import KLDE.Backends

ShellPopup {
    id: root
    objectName: "dockWindowList"
    modal: true
    dim: false
    transformOrigin: Item.Bottom
    property string applicationId: ""
    readonly property var taskWindows: {
        const windows = Shell.windowManager.windows;
        return windows.length && applicationId.length ? Shell.windowsForApplication(applicationId) : [];
    }
    readonly property int rowHeight: Math.max(56, Math.ceil(Tokens.label.pixelSize + Tokens.caption.pixelSize + Tokens.space16))
    readonly property int visibleRows: Math.min(5, taskWindows.length)
    readonly property real chromeHeight: header.implicitHeight + padding * 2 + Tokens.space8
    width: Math.max(1, Math.min(Tokens.panelWidth, parent ? parent.width - Tokens.space32 : Tokens.panelWidth))
    height: Math.max(1, Math.min(chromeHeight + visibleRows * rowHeight +
        Math.max(0, visibleRows - 1) * Tokens.space4,
        parent ? parent.height - Tokens.ribbonBandHeight - Tokens.dockHeight - Tokens.space64 : Tokens.previewHeight))
    padding: Tokens.space16
    onOpened: {
        tasks.currentIndex = Math.max(0, taskWindows.findIndex(task => task.active));
        tasks.forceActiveFocus();
    }
    onClosed: taskMenu.close()
    onTaskWindowsChanged: {
        if (opened && !taskWindows.length)
            close();
        else if (opened && tasks.currentIndex >= taskWindows.length)
            tasks.currentIndex = taskWindows.length - 1;
    }

    function activate(task: var): void {
        if (task && (Shell.windowManager.activateWindow(task.id) || Shell.windowManager.capabilities.mock))
            close();
    }

    contentItem: ColumnLayout {
        spacing: Tokens.space8
        RowLayout {
            id: header
            Layout.fillWidth: true
            Label {
                Layout.fillWidth: true
                text: Shell.applications.nameFor(root.applicationId)
                textFormat: Text.PlainText
                font: Tokens.title
                color: Tokens.textPrimary
                elide: Text.ElideRight
            }
            ShellIconButton {
                iconName: "close"
                text: I18n.t("shell.dock.dismiss")
                onClicked: root.close()
            }
        }
        ListView {
            id: tasks
            objectName: "dockWindowTasks"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: Tokens.space4
            boundsBehavior: Flickable.StopAtBounds
            model: root.taskWindows
            keyNavigationEnabled: true
            ScrollBar.vertical: ScrollBar {}
            Keys.onReturnPressed: root.activate(root.taskWindows[currentIndex])
            Keys.onEnterPressed: root.activate(root.taskWindows[currentIndex])
            Keys.onSpacePressed: root.activate(root.taskWindows[currentIndex])
            delegate: RowLayout {
                id: row
                required property var modelData
                required property int index
                readonly property string title: modelData.title || root.applicationId
                width: Math.max(1, ListView.view.width - Tokens.space8)
                height: root.rowHeight
                spacing: Tokens.space4
                HoverHandler { id: rowHover }
                OwoButton {
                    id: activation
                    objectName: "dockWindowChoice-" + row.modelData.id
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    useCustomContent: true
                    variant: row.index === tasks.currentIndex || rowHover.hovered ? "tonal" : "text"
                    Accessible.name: row.title + (row.modelData.minimized ? ", " + I18n.t("shell.overview.minimized") : "")
                    onClicked: root.activate(row.modelData)
                    TapHandler {
                        acceptedButtons: Qt.RightButton
                        onTapped: eventPoint => {
                            tasks.currentIndex = row.index;
                            taskMenu.windowId = row.modelData.id;
                            taskMenu.popup(activation, eventPoint.position.x, eventPoint.position.y);
                        }
                    }
                    Keys.onPressed: event => {
                        if (event.key === Qt.Key_Menu ||
                            (event.key === Qt.Key_F10 && (event.modifiers & Qt.ShiftModifier))) {
                            taskMenu.windowId = row.modelData.id;
                            taskMenu.popup(row, 0, row.height);
                            event.accepted = true;
                        }
                    }
                    contentItem: ColumnLayout {
                        spacing: 0
                        Label {
                            Layout.fillWidth: true
                            text: row.title
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            font: Tokens.label
                            color: Tokens.textPrimary
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: row.modelData.minimized
                            text: I18n.t("shell.overview.minimized")
                            elide: Text.ElideRight
                            font: Tokens.caption
                            color: Tokens.textSecondary
                        }
                    }
                }
                ShellIconButton {
                    objectName: "dockWindowClose-" + row.modelData.id
                    visible: row.modelData.closeable
                    enabled: rowHover.hovered || activation.activeFocus || activeFocus
                    opacity: enabled ? 1 : 0
                    iconName: "close"
                    text: I18n.t("shell.dock.close-window").arg(row.title)
                    onClicked: Shell.windowManager.closeWindow(row.modelData.id)
                }
            }
        }
    }

    OwoMenu {
        id: taskMenu
        objectName: "dockWindowMenu"
        parent: root.parent
        popupType: Popup.Item
        width: Math.max(1, Math.min(288, parent ? parent.width - Tokens.space32 : 288))
        property string windowId: ""
        readonly property var task: root.taskWindows.find(candidate => candidate.id === windowId)
        OwoMenuItem {
            objectName: "dockWindowActivateCommand"
            text: I18n.t("shell.dock.activate-window")
            enabled: !!taskMenu.task
            onTriggered: root.activate(taskMenu.task)
        }
        OwoMenuItem {
            text: I18n.t("shell.dock.close-window").arg(taskMenu.task ? taskMenu.task.title : "")
            enabled: !!taskMenu.task && taskMenu.task.closeable
            onTriggered: Shell.windowManager.closeWindow(taskMenu.windowId)
        }
    }
}
