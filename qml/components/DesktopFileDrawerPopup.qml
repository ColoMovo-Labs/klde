// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Owo.Visuals
import Owo.Controls
import KLDE.Backends

ShellPopup {
    id: root
    objectName: "desktopFileDrawer"

    property real heightLimit: parent ? Math.max(360, parent.height - y - Tokens.space32) : 560
    readonly property var folderTabs: [
        { key: "desktop", icon: "grid", label: I18n.t("desktop.drawer.tab.desktop") },
        { key: "downloads", icon: "save", label: I18n.t("desktop.drawer.tab.downloads") },
        { key: "documents", icon: "note", label: I18n.t("desktop.drawer.tab.documents") },
        { key: "pictures", icon: "palette", label: I18n.t("desktop.drawer.tab.pictures") }
    ]

    readonly property color glassTile: Tokens.glassDark ? Qt.rgba(1, 1, 1, 0.10) : Qt.alpha(Tokens.glassSurfaceElevated, 0.44)
    readonly property color glassPill: Tokens.glassDark ? Qt.rgba(1, 1, 1, 0.16) : Qt.alpha(Tokens.glassSurfaceElevated, 0.58)
    readonly property color glassHover: Tokens.glassDark ? Qt.rgba(1, 1, 1, 0.24) : Qt.alpha(Tokens.glassSurfaceElevated, 0.72)

    padding: Tokens.space16
    width: Math.min(416, parent ? parent.width - Tokens.space32 : 416)
    height: Math.min(Math.max(400, drawerCol.implicitHeight + topPadding + bottomPadding), heightLimit)

    onOpened: {
        Shell.desktopItems.refresh();
        filterField.forceActiveFocus();
    }

    contentItem: ColumnLayout {
        id: drawerCol
        spacing: Tokens.space12

        // Header Row
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1
                Label {
                    text: I18n.t("desktop.drawer.title")
                    font: Tokens.title
                    color: Tokens.glassTextPrimary
                }
                Label {
                    text: Shell.desktopItems.currentDrawerPath
                    font: Tokens.caption
                    color: Tokens.glassTextSecondary
                    elide: Text.ElideMiddle
                    Layout.fillWidth: true
                }
            }

            ShellIconButton {
                iconName: "add"
                text: I18n.t("desktop.menu.new-folder")
                onClicked: Shell.desktopItems.createFolder(I18n.t("desktop.default-folder"), Shell.desktopItems.drawerFolder)
            }
            ShellIconButton {
                iconName: "folder"
                text: I18n.t("desktop.menu.open-folder")
                onClicked: {
                    Shell.desktopItems.openFolderKey(Shell.desktopItems.drawerFolder);
                    root.close();
                }
            }
            ShellIconButton {
                iconName: "close"
                text: I18n.t("lab.close")
                onClicked: root.close()
            }
        }

        // 4 Folder Tabs (Desktop / Downloads / Documents / Pictures)
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space6

            Repeater {
                model: root.folderTabs
                delegate: AbstractButton {
                    id: tabBtn
                    required property var modelData
                    readonly property bool active: Shell.desktopItems.drawerFolder === modelData.key
                    Layout.fillWidth: true
                    implicitHeight: 34
                    leftPadding: Tokens.space8
                    rightPadding: Tokens.space8
                    hoverEnabled: true
                    onClicked: Shell.desktopItems.drawerFolder = modelData.key
                    background: Rectangle {
                        radius: Tokens.radiusPill
                        color: tabBtn.active ? Tokens.glassPrimary : (tabBtn.hovered ? root.glassHover : root.glassPill)
                    }
                    contentItem: Label {
                        text: tabBtn.modelData.label
                        font: Tokens.label
                        color: tabBtn.active ? Tokens.glassTextOnPrimary : Tokens.glassTextPrimary
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                    }
                }
            }
        }

        // Instant Search Filter Pill
        TextField {
            id: filterField
            objectName: "desktopDrawerFilter"
            Layout.fillWidth: true
            implicitHeight: 36
            leftPadding: Tokens.space12
            rightPadding: Tokens.space12
            font: Tokens.body
            color: Tokens.glassTextPrimary
            placeholderTextColor: Tokens.glassTextSecondary
            placeholderText: I18n.t("desktop.drawer.search")
            text: Shell.desktopItems.drawerFilter
            onTextEdited: Shell.desktopItems.drawerFilter = text
            background: Rectangle {
                radius: Tokens.radiusPill
                color: filterField.activeFocus ? root.glassHover : root.glassPill
                border.width: filterField.activeFocus ? 1.5 : 0
                border.color: Tokens.glassPrimary
            }
        }

        // Empty State
        Rectangle {
            visible: Shell.desktopItems.drawerEntries.length === 0
            Layout.fillWidth: true
            Layout.preferredHeight: 132
            radius: Tokens.radiusL
            color: root.glassTile

            ColumnLayout {
                anchors.centerIn: parent
                spacing: Tokens.space6
                Glyph {
                    Layout.alignment: Qt.AlignHCenter
                    name: "folder"
                    lightInk: Tokens.glassDark
                    tintColor: Tokens.glassTextSecondary
                    width: 24
                    height: 24
                }
                Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: I18n.t("desktop.drawer.empty")
                    font: Tokens.body
                    color: Tokens.glassTextSecondary
                }
            }
        }

        // Scrollable File List
        ScrollView {
            visible: Shell.desktopItems.drawerEntries.length > 0
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: Math.min(340, listCol.implicitHeight)
            contentWidth: availableWidth
            clip: true

            ColumnLayout {
                id: listCol
                width: parent.width
                spacing: Tokens.space6

                Repeater {
                    model: Shell.desktopItems.drawerEntries
                    delegate: Rectangle {
                        id: rowCard
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: 52
                        radius: Tokens.radiusM
                        color: rowHover.hovered ? root.glassHover : root.glassTile

                        HoverHandler {
                            id: rowHover
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                Shell.desktopItems.openItem(rowCard.modelData.path);
                                root.close();
                            }
                        }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: Tokens.space12
                            anchors.rightMargin: Tokens.space8
                            spacing: Tokens.space12

                            Rectangle {
                                Layout.preferredWidth: 36
                                Layout.preferredHeight: 36
                                radius: Tokens.radiusS
                                color: root.glassPill
                                clip: true

                                Image {
                                    id: miniThumb
                                    anchors.fill: parent
                                    visible: rowCard.modelData.isImage && status === Image.Ready
                                    source: rowCard.modelData.isImage ? rowCard.modelData.fileUrl : ""
                                    sourceSize.width: 72
                                    sourceSize.height: 72
                                    fillMode: Image.PreserveAspectCrop
                                    asynchronous: true
                                }
                                Glyph {
                                    anchors.centerIn: parent
                                    visible: !miniThumb.visible
                                    name: rowCard.modelData.glyph || "note"
                                    lightInk: Tokens.glassDark
                                    tintColor: rowCard.modelData.isDir ? Tokens.glassPrimary : Tokens.glassIconTint
                                    width: 18
                                    height: 18
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1
                                Label {
                                    Layout.fillWidth: true
                                    text: rowCard.modelData.displayName
                                    textFormat: Text.PlainText
                                    font: Tokens.label
                                    color: Tokens.glassTextPrimary
                                    elide: Text.ElideRight
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: rowCard.modelData.isDir
                                        ? I18n.t("desktop.drawer.folder-tag") + " · " + rowCard.modelData.modifiedText
                                        : rowCard.modelData.sizeText + " · " + rowCard.modelData.modifiedText
                                    font: Tokens.caption
                                    color: Tokens.glassTextSecondary
                                    elide: Text.ElideRight
                                }
                            }

                            ShellIconButton {
                                visible: rowHover.hovered
                                iconName: "delete"
                                text: I18n.t("desktop.menu.trash")
                                onClicked: Shell.desktopItems.trashItem(rowCard.modelData.path)
                            }
                        }
                    }
                }
            }
        }
    }
}
