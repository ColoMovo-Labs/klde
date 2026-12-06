// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import Owo.Visuals
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

LabPanel {
    id: root
    objectName: "statusDashboard"
    heading: I18n.t("lab.dashboard.title")
    signal action(string moduleId)
    signal customizeRequested
    Flow {
        Layout.fillWidth: true
        spacing: Tokens.rowGap
        Repeater {
            model: Shell.ribbon.modules
            delegate: StatusModule {
                required property var modelData
                module: modelData
                detailed: true
                visible: module.enabled && module.id !== "workspaces" && (module.id !== "battery" || Shell.state.snapshot.capabilities.battery) && (module.id !== "temperature" || Shell.state.snapshot.capabilities.sensors) && (module.id !== "tray" || Shell.tray.items.length > 0)
                onInvoked: moduleId => {
                    root.close();
                    Qt.callLater(() => root.action(moduleId));
                }
            }
        }
    }
    ScrollView {
        id: workspaceScroll
        visible: Shell.windowManager.workspaces.length > 0
        Layout.fillWidth: true
        Layout.preferredHeight: workspaceList.height + Tokens.space8
        contentWidth: workspaceList.width
        contentHeight: workspaceList.height
        ScrollBar.vertical.policy: ScrollBar.AlwaysOff
        WorkspaceIndicator {
            id: workspaceList
            onWorkspaceFocused: (itemX, itemWidth) => {
                const viewport = workspaceScroll.contentItem;
                if (itemX < viewport.contentX)
                    viewport.contentX = itemX;
                else if (itemX + itemWidth > viewport.contentX + viewport.width)
                    viewport.contentX = itemX + itemWidth - viewport.width;
            }
        }
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: Tokens.space8
        ActionButton {
            text: I18n.t("lab.ribbon.edit-direct")
            Layout.fillWidth: true
            onClicked: {
                Shell.ribbon.editing = true;
                root.close();
            }
        }
        ActionButton {
            text: I18n.t("lab.ribbon.customize")
            Layout.fillWidth: true
            onClicked: root.customizeRequested()
        }
    }
}
