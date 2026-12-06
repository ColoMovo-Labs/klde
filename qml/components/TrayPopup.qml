// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts
import Owo.Visuals
import Owo.Controls
import KLDE.Backends

ShellPopup {
    id: root
    objectName: "trayPopup"
    property var deferredAction: null
    property int focusedMenuId: -1
    function focusEntry(item: Item): void {
        item.forceActiveFocus(Qt.TabFocusReason);
        const view = menuScroll.contentItem as Flickable;
        if (!view)
            return;
        const top = item.mapToItem(menuColumn, 0, 0).y;
        const bottom = top + item.height;
        if (top < view.contentY)
            view.contentY = top;
        else if (bottom > view.contentY + view.height)
            view.contentY = Math.max(0, bottom - view.height);
    }
    function focusMenu(start: int, step: int): void {
        for (let index = start + step; index >= 0 && index < menuEntries.count; index += step) {
            const item = menuEntries.itemAt(index) as TrayMenuEntry;
            if (item && item.enabled) {
                focusEntry(item);
                return;
            }
        }
    }
    function restoreMenuFocus(): void {
        if (!opened || !Shell.tray.menuOpen || Shell.tray.menuBusy)
            return;
        for (let index = 0; index < menuEntries.count; index++) {
            const item = menuEntries.itemAt(index) as TrayMenuEntry;
            if (item && item.enabled && item.entry.id === focusedMenuId) {
                focusEntry(item);
                return;
            }
        }
        focusMenu(-1, 1);
    }
    function finish(action): void {
        deferredAction = action;
        close();
    }
    onClosed: {
        const action = deferredAction;
        deferredAction = null;
        if (action)
            Qt.callLater(action);
        else
            Shell.tray.clearMenu();
    }
    Connections {
        target: Shell.tray
        function onMenuChanged(): void {
            Qt.callLater(root.restoreMenuFocus);
        }
        function onActivationReady(id, x, y, secondary): void {
            if (root.opened)
                root.finish(() => Shell.tray.activate(id, x, y, secondary));
        }
    }
    width: Math.min(Tokens.panelWidth, parent ? parent.width - Tokens.space32 : Tokens.panelWidth)
    height: column.implicitHeight + padding * 2
    contentItem: ColumnLayout {
        id: column
        spacing: Tokens.space12
        RowLayout {
            Layout.fillWidth: true
            Label {
                text: I18n.t("tray.title")
                font: Tokens.label
                color: Tokens.textPrimary
                Layout.fillWidth: true
            }
            ShellIconButton {
                objectName: "closeTrayPopup"
                iconName: "close"
                text: I18n.t("tray.close")
                onClicked: root.close()
            }
        }
        Flow {
            visible: !Shell.tray.menuOpen
            Layout.fillWidth: true
            spacing: Tokens.space8
            Repeater {
                model: Shell.tray.items
                delegate: ShellIconButton {
                    id: itemButton
                    required property var modelData
                    iconName: modelData.icon
                    text: modelData.title
                    onClicked: {
                        const point = mapToGlobal(width / 2, height / 2);
                        const id = modelData.id;
                        if (modelData.isMenu && modelData.hasMenu)
                            Shell.tray.openMenu(id);
                        else
                            Shell.tray.requestActivation(id, itemButton.Window.window, Math.round(point.x), Math.round(point.y));
                    }
                    MouseArea {
                        anchors.fill: parent
                        acceptedButtons: Qt.RightButton | Qt.MiddleButton
                        onClicked: mouse => {
                            const point = itemButton.mapToGlobal(mouse.x, mouse.y);
                            const id = itemButton.modelData.id;
                            if (mouse.button === Qt.RightButton) {
                                if (itemButton.modelData.hasMenu)
                                    Shell.tray.openMenu(id);
                                else
                                    root.finish(() => Shell.tray.contextMenu(id, Math.round(point.x), Math.round(point.y)));
                            } else {
                                Shell.tray.requestActivation(id, itemButton.Window.window, Math.round(point.x), Math.round(point.y), true);
                            }
                        }
                    }
                }
            }
        }
        OwoButton {
            objectName: "trayMenuBack"
            visible: Shell.tray.menuOpen
            text: I18n.t("tray.back")
            enabled: !Shell.tray.menuBusy
            onClicked: {
                if (Shell.tray.menuCanGoBack)
                    Shell.tray.menuBack();
                else
                    Shell.tray.clearMenu();
            }
        }
        BusyIndicator {
            visible: Shell.tray.menuBusy
            running: visible
            Layout.alignment: Qt.AlignHCenter
        }
        ScrollView {
            id: menuScroll
            visible: Shell.tray.menuOpen && !Shell.tray.menuBusy
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(menuColumn.implicitHeight, 360)
            contentWidth: availableWidth
            clip: true
            ColumnLayout {
                id: menuColumn
                width: parent.width
                spacing: Tokens.space4
                Repeater {
                    id: menuEntries
                    model: Shell.tray.menuItems
                    delegate: TrayMenuEntry {
                        id: menuButton
                        required property var modelData
                        required property int index
                        entry: modelData
                        Layout.fillWidth: true
                        onActiveFocusChanged: if (activeFocus)
                            root.focusedMenuId = entry.id
                        Keys.onUpPressed: root.focusMenu(index, -1)
                        Keys.onDownPressed: root.focusMenu(index, 1)
                        Keys.onPressed: event => {
                            if (event.key === Qt.Key_Home) {
                                root.focusMenu(-1, 1);
                                event.accepted = true;
                            } else if (event.key === Qt.Key_End) {
                                root.focusMenu(menuEntries.count, -1);
                                event.accepted = true;
                            } else {
                                event.accepted = false;
                            }
                        }
                        Keys.onLeftPressed: {
                            if (Shell.tray.menuCanGoBack)
                                Shell.tray.menuBack();
                            else
                                Shell.tray.clearMenu();
                        }
                        onActivated: (id, submenu) => {
                            if (submenu)
                                Shell.tray.menuAction(id);
                            else
                                root.finish(() => Shell.tray.menuAction(id));
                        }
                    }
                }
            }
        }
        Label {
            visible: Shell.tray.items.length === 0
            text: I18n.t("tray.empty")
            font: Tokens.body
            color: Tokens.textSecondary
        }
    }
}
