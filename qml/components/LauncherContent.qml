// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import Owo.Visuals
import Owo.Controls
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    objectName: "launcherForm"
    width: 600
    height: 432
    property bool gridMode: true
    readonly property int gridColumns: Math.max(1, Math.floor(gridView.width / Tokens.launcherGridMinimumCell))
    signal searchKeyPressed(var event)
    signal resultFocused(int index)
    property alias searchField: searchField
    property alias gridButton: gridButton
    property alias listButton: listButton
    property alias closeButton: closeButton
    property alias gridView: gridView
    property alias listView: listView
    property var actionTarget: null
    property var applications: []
    property var appNames: ({})
    property var appDescriptions: ({})
    property string searchPlaceholder: "搜索应用 / Search applications"
    property int currentIndex: 0
    property string emptyText: "没有找到应用 / No applications found"
    property alias resultsArea: resultsArea
    ColumnLayout {
        anchors.fill: parent
        spacing: Tokens.space12
        RowLayout {
            Layout.fillWidth: true
            OwoTextField {
                id: searchField
                objectName: "launcherSearch"
                Layout.fillWidth: true
                placeholderText: root.searchPlaceholder
                Accessible.name: placeholderText
                Keys.onPressed: event => root.searchKeyPressed(event)
            }
            ShellIconButton {
                id: clearSearchButton
                objectName: "launcherClearSearch"
                visible: searchField.text.length > 0
                iconName: "minus"
                text: I18n.t("shell.launcher.clear")
                onClicked: {
                    searchField.clear();
                    searchField.textEdited();
                    searchField.forceActiveFocus();
                }
            }
            ShellIconButton {
                id: gridButton
                objectName: "launcherGridButton"
                iconName: "grid"
                text: I18n.t("shell.launcher.grid")
                selected: root.gridMode
            }
            ShellIconButton {
                id: listButton
                objectName: "launcherListButton"
                iconName: "list"
                text: I18n.t("shell.launcher.list")
                selected: !root.gridMode
            }
            ShellIconButton {
                id: closeButton
                iconName: "close"
                text: I18n.t("shell.launcher.close")
            }
        }
        Item {
            id: resultsArea
            Layout.fillWidth: true
            Layout.fillHeight: true
            GridView {
                id: gridView
                objectName: "launcherGridResults"
                anchors.fill: parent
                visible: root.gridMode
                clip: true
                model: root.applications
                currentIndex: root.currentIndex
                keyNavigationEnabled: false
                cellWidth: width / root.gridColumns
                cellHeight: Tokens.launcherGridCellHeight * Tokens.textScale
                boundsBehavior: Flickable.StopAtBounds
                highlightMoveDuration: 0
                delegate: ApplicationTile {
                    required index
                    required appId
                    required property string displayName
                    required property string description
                    required property string iconName
                    width: gridView.cellWidth - Tokens.space8
                    height: gridView.cellHeight - Tokens.space8
                    label: root.appNames[appId] || displayName
                    detail: root.appDescriptions[appId] || description
                    actionTarget: root.actionTarget
                    glyph: iconName
                    selected: index === root.currentIndex
                    onActiveFocusChanged: {
                        if (activeFocus)
                            root.resultFocused(index);
                    }
                }
                ScrollBar.vertical: ScrollBar {
                    policy: ScrollBar.AsNeeded
                }
            }
            ListView {
                id: listView
                objectName: "launcherResults"
                anchors.fill: parent
                visible: !root.gridMode
                clip: true
                model: root.applications
                currentIndex: root.currentIndex
                keyNavigationEnabled: false
                spacing: Tokens.space4
                boundsBehavior: Flickable.StopAtBounds
                highlightMoveDuration: 0
                delegate: ApplicationTile {
                    required index
                    required appId
                    required property string displayName
                    required property string description
                    required property string iconName
                    width: listView.width - Tokens.space8
                    height: Tokens.launcherRow * Tokens.textScale
                    listMode: true
                    label: root.appNames[appId] || displayName
                    detail: root.appDescriptions[appId] || description
                    actionTarget: root.actionTarget
                    glyph: iconName
                    selected: index === root.currentIndex
                    onActiveFocusChanged: {
                        if (activeFocus)
                            root.resultFocused(index);
                    }
                }
                ScrollBar.vertical: ScrollBar {
                    policy: ScrollBar.AsNeeded
                }
            }
            Text {
                anchors.centerIn: parent
                visible: gridView.count === 0
                text: root.emptyText
                font: Tokens.body
                color: Tokens.textSecondary
            }
        }
    }
}
