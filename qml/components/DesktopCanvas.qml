// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Owo.Visuals
import Owo.Controls
import KLDE.Backends

Item {
    id: root
    objectName: "desktopCanvas"
    signal drawerRequested
    signal extensionsRequested
    signal wallpaperSettingsRequested

    readonly property bool iconsEnabled: Shell.settings.values["desktop.iconsEnabled"] !== false
    readonly property bool drawerEnabled: Shell.settings.values["desktop.drawerEnabled"] !== false
    property string selectedPath: ""
    property point menuPos: Qt.point(0, 0)
    property bool contextMenuOpen: false
    property string contextTargetPath: ""

    readonly property int cellWidth: 96
    readonly property int cellHeight: 104

    // Full desktop drop & context-menu zone on uncovered desktop area
    DropArea {
        anchors.fill: parent
        enabled: root.iconsEnabled
        onDropped: drop => {
            if (drop.hasUrls)
                Shell.desktopItems.acceptDroppedUrls(drop.urls);
        }
    }

    MouseArea {
        id: backgroundTap
        readonly property bool nativeInputSurface: root.iconsEnabled && (root.contextMenuOpen || !Shell.smokeTest)
        property real cornerRadius: 0
        anchors.fill: parent
        enabled: root.iconsEnabled
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        onClicked: mouse => {
            if (mouse.button === Qt.RightButton) {
                root.selectedPath = "";
                root.contextTargetPath = "";
                root.menuPos = Qt.point(
                    Math.max(8, Math.min(root.width - 216, mouse.x)),
                    Math.max(8, Math.min(root.height - 248, mouse.y))
                );
                root.contextMenuOpen = true;
            } else {
                root.selectedPath = "";
                root.contextMenuOpen = false;
            }
        }
    }

    // Desktop Icons Layer
    Repeater {
        model: root.iconsEnabled ? Shell.desktopItems.desktopEntries : []
        delegate: Item {
            id: tile
            required property var modelData
            required property int index
            objectName: "desktopIcon-" + modelData.fileName
            readonly property bool nativeInputSurface: true
            property real cornerRadius: Tokens.radiusM
            readonly property bool selected: root.selectedPath === modelData.path
            width: root.cellWidth
            height: root.cellHeight

            readonly property real gridX: Tokens.space16 + (modelData.gridCol || 0) * (root.cellWidth + Tokens.space8)
            readonly property real gridY: Tokens.space8 + (modelData.gridRow || 0) * (root.cellHeight + Tokens.space6)

            x: tileMouse.drag.active ? x : (modelData.hasCustomPos
                ? Math.round(modelData.normX * Math.max(1, root.width - width))
                : Math.min(Math.max(0, root.width - width), gridX))
            y: tileMouse.drag.active ? y : (modelData.hasCustomPos
                ? Math.round(modelData.normY * Math.max(1, root.height - height))
                : Math.min(Math.max(0, root.height - height), gridY))

            Rectangle {
                anchors.fill: parent
                radius: Tokens.radiusM
                color: tile.selected
                    ? Qt.alpha(Tokens.primary, Tokens.darkMode ? 0.34 : 0.24)
                    : tileMouse.containsMouse
                        ? Qt.rgba(Tokens.darkMode ? 1 : 0, Tokens.darkMode ? 1 : 0, Tokens.darkMode ? 1 : 0, Tokens.darkMode ? 0.14 : 0.08)
                        : "transparent"
                border.width: tile.selected ? 1.5 : 0
                border.color: Qt.alpha(Tokens.primary, 0.65)
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Tokens.space6
                spacing: Tokens.space4

                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: 48
                    Layout.preferredHeight: 48
                    radius: Tokens.radiusM
                    color: Qt.alpha(Tokens.surfaceElevated, Tokens.darkMode ? 0.42 : 0.72)
                    clip: true

                    Image {
                        id: thumb
                        anchors.fill: parent
                        anchors.margins: 2
                        visible: tile.modelData.isImage && status === Image.Ready
                        source: tile.modelData.isImage ? tile.modelData.fileUrl : ""
                        sourceSize.width: 96
                        sourceSize.height: 96
                        fillMode: Image.PreserveAspectCrop
                        asynchronous: true
                    }

                    Glyph {
                        anchors.centerIn: parent
                        visible: !thumb.visible
                        name: tile.modelData.glyph || "note"
                        lightInk: Tokens.darkMode
                        tintColor: tile.modelData.isDir ? Tokens.primary : Tokens.iconTint
                        width: 24
                        height: 24
                    }
                }

                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.maximumWidth: root.cellWidth - 8
                    implicitWidth: Math.min(root.cellWidth - 8, itemTitle.implicitWidth + 12)
                    implicitHeight: itemTitle.implicitHeight + 4
                    radius: 8
                    color: Qt.alpha(Tokens.surfaceElevated, Tokens.darkMode ? 0.56 : 0.76)

                    Label {
                        id: itemTitle
                        anchors.centerIn: parent
                        width: Math.min(root.cellWidth - 20, implicitWidth)
                        text: tile.modelData.displayName
                        textFormat: Text.PlainText
                        font.family: Tokens.caption.family
                        font.pixelSize: Tokens.caption.pixelSize
                        font.weight: Font.Medium
                        color: Tokens.textPrimary
                        horizontalAlignment: Text.AlignHCenter
                        maximumLineCount: 2
                        wrapMode: Text.WrapAnywhere
                        elide: Text.ElideRight
                    }
                }
            }

            MouseArea {
                id: tileMouse
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                drag.target: tile
                drag.minimumX: 0
                drag.minimumY: 0
                drag.maximumX: Math.max(0, root.width - tile.width)
                drag.maximumY: Math.max(0, root.height - tile.height)
                property point pressOrigin: Qt.point(0, 0)
                onPressed: mouse => {
                    root.contextMenuOpen = false;
                    root.selectedPath = tile.modelData.path;
                    pressOrigin = Qt.point(tile.x, tile.y);
                    if (mouse.button === Qt.RightButton) {
                        root.contextTargetPath = tile.modelData.path;
                        const pt = tile.mapToItem(root, mouse.x, mouse.y);
                        root.menuPos = Qt.point(
                            Math.max(8, Math.min(root.width - 216, pt.x)),
                            Math.max(8, Math.min(root.height - 200, pt.y))
                        );
                        root.contextMenuOpen = true;
                    }
                }
                onReleased: {
                    if (Math.abs(tile.x - pressOrigin.x) > 6 || Math.abs(tile.y - pressOrigin.y) > 6) {
                        const nx = tile.x / Math.max(1, root.width - tile.width);
                        const ny = tile.y / Math.max(1, root.height - tile.height);
                        Shell.desktopItems.setItemPosition(tile.modelData.fileName, nx, ny);
                    }
                }
                onDoubleClicked: mouse => {
                    if (mouse.button === Qt.LeftButton)
                        Shell.desktopItems.openItem(tile.modelData.path);
                }
            }
        }
    }

    // Floating Frosted Desktop File Drawer Trigger Pill
    AbstractButton {
        id: drawerTrigger
        objectName: "desktopFileDrawerButton"
        readonly property bool nativeInputSurface: true
        property real cornerRadius: height / 2
        visible: root.drawerEnabled
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.rightMargin: Tokens.space16
        anchors.bottomMargin: Tokens.space16
        leftPadding: Tokens.space16
        rightPadding: Tokens.space16
        implicitHeight: 40
        implicitWidth: leftPadding + rightPadding + drawerTriggerRow.implicitWidth
        hoverEnabled: true
        Accessible.name: I18n.t("desktop.drawer.title")
        onClicked: {
            root.contextMenuOpen = false;
            root.drawerRequested();
        }
        background: Rectangle {
            radius: Tokens.radiusPill
            color: drawerTrigger.hovered
                ? Qt.alpha(Tokens.surfaceElevated, Tokens.darkMode ? 0.76 : 0.88)
                : Qt.alpha(Tokens.surfaceElevated, Tokens.darkMode ? 0.62 : 0.78)
            border.width: 0
        }
        contentItem: Item {
            implicitWidth: drawerTriggerRow.implicitWidth
            implicitHeight: drawerTriggerRow.implicitHeight
            RowLayout {
                id: drawerTriggerRow
                anchors.centerIn: parent
                spacing: Tokens.space8
                Glyph {
                    name: "folder"
                    lightInk: Tokens.darkMode
                    tintColor: Tokens.primary
                    width: 18
                    height: 18
                    Layout.alignment: Qt.AlignVCenter
                }
                Label {
                    text: I18n.t("desktop.drawer.title")
                    font: Tokens.label
                    color: Tokens.textPrimary
                    Layout.alignment: Qt.AlignVCenter
                }
                Rectangle {
                    visible: Shell.desktopItems.desktopCount > 0
                    radius: Tokens.radiusPill
                    color: Qt.alpha(Tokens.primary, 0.18)
                    implicitWidth: Math.max(20, drawerCountLabel.implicitWidth + 10)
                    implicitHeight: 20
                    Layout.alignment: Qt.AlignVCenter
                    Label {
                        id: drawerCountLabel
                        anchors.centerIn: parent
                        text: I18n.number(Shell.desktopItems.desktopCount, 0)
                        font: Tokens.caption
                        color: Tokens.primary
                    }
                }
            }
        }
    }

    // Borderless Frosted Context Menu on Desktop
    Rectangle {
        id: contextCard
        objectName: "desktopContextMenu"
        readonly property bool nativeInputSurface: true
        property real cornerRadius: Tokens.radiusL
        visible: root.contextMenuOpen
        x: root.menuPos.x
        y: root.menuPos.y
        width: 208
        height: menuCol.implicitHeight + Tokens.space16
        radius: Tokens.radiusL
        color: Qt.alpha(Tokens.surfaceElevated, Tokens.darkMode ? 0.92 : 0.95)
        border.width: 0
        z: 30

        ColumnLayout {
            id: menuCol
            anchors.fill: parent
            anchors.margins: Tokens.space8
            spacing: 2

            Repeater {
                model: root.contextTargetPath.length > 0 ? [
                    { id: "open", icon: "apps", label: I18n.t("desktop.menu.open") },
                    { id: "trash", icon: "delete", label: I18n.t("desktop.menu.trash") }
                ] : [
                    { id: "new-folder", icon: "folder", label: I18n.t("desktop.menu.new-folder") },
                    { id: "new-note", icon: "note", label: I18n.t("desktop.menu.new-file") },
                    { id: "open-drawer", icon: "apps", label: I18n.t("desktop.drawer.open") },
                    { id: "arrange", icon: "grid", label: I18n.t("desktop.menu.arrange") },
                    { id: "open-dir", icon: "folder", label: I18n.t("desktop.menu.open-folder") },
                    { id: "extensions", icon: "tune", label: I18n.t("settings.page.extensions") }
                ]
                delegate: AbstractButton {
                    id: menuItemBtn
                    required property var modelData
                    Layout.fillWidth: true
                    implicitHeight: 34
                    leftPadding: Tokens.space12
                    rightPadding: Tokens.space12
                    hoverEnabled: true
                    onClicked: {
                        const act = modelData.id;
                        const target = root.contextTargetPath;
                        root.contextMenuOpen = false;
                        if (act === "open")
                            Shell.desktopItems.openItem(target);
                        else if (act === "trash")
                            Shell.desktopItems.trashItem(target);
                        else if (act === "new-folder")
                            Shell.desktopItems.createFolder(I18n.t("desktop.default-folder"), "desktop");
                        else if (act === "new-note")
                            Shell.desktopItems.createTextFile(I18n.t("desktop.default-file"), "desktop");
                        else if (act === "open-drawer")
                            root.drawerRequested();
                        else if (act === "arrange")
                            Shell.desktopItems.autoArrange();
                        else if (act === "open-dir")
                            Shell.desktopItems.openFolderKey("desktop");
                        else if (act === "extensions")
                            root.extensionsRequested();
                    }
                    background: Rectangle {
                        radius: Tokens.radiusM
                        color: menuItemBtn.hovered ? Qt.alpha(Tokens.primary, 0.14) : "transparent"
                    }
                    contentItem: RowLayout {
                        spacing: Tokens.space8
                        Glyph {
                            name: menuItemBtn.modelData.icon
                            lightInk: Tokens.darkMode
                            tintColor: menuItemBtn.modelData.id === "trash" ? Tokens.error : Tokens.iconTint
                            width: 16
                            height: 16
                            Layout.alignment: Qt.AlignVCenter
                        }
                        Label {
                            Layout.fillWidth: true
                            text: menuItemBtn.modelData.label
                            font: Tokens.body
                            color: menuItemBtn.modelData.id === "trash" ? Tokens.error : Tokens.textPrimary
                            elide: Text.ElideRight
                            Layout.alignment: Qt.AlignVCenter
                        }
                    }
                }
            }
        }
    }
}
