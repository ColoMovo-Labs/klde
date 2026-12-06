// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

UtilityWindow {
    id: root
    objectName: "owodeImageViewer"
    property url initialFile
    property url imageFile
    property real zoom: 1
    property bool fit: true
    property int rotationSteps: 0
    readonly property bool sideways: Math.abs(rotationSteps) % 2 === 1
    readonly property real nativeWidth: Math.max(1, picture.sourceSize.width)
    readonly property real nativeHeight: Math.max(1, picture.sourceSize.height)
    readonly property real viewWidth: sideways ? nativeHeight : nativeWidth
    readonly property real viewHeight: sideways ? nativeWidth : nativeHeight
    readonly property real ratio: fit ? Math.min(viewport.width / viewWidth, viewport.height / viewHeight, 1) : zoom
    readonly property bool loaded: picture.status === Image.Ready
    title: (imageFile.toString().length ? Utilities.fileName(imageFile) + " · " : "")
           + (chinese ? "owoDE 图片查看器" : "owoDE Image Viewer")

    function openFile(url: url): void {
        imageFile = url;
        rotationSteps = 0;
        fit = true;
        viewport.contentX = 0;
        viewport.contentY = 0;
    }
    function adjustZoom(factor: real): void {
        if (!loaded)
            return;
        zoom = Math.max(0.05, Math.min(ratio * factor, 5));
        fit = false;
    }
    Component.onCompleted: {
        if (initialFile.toString().length)
            openFile(initialFile);
    }
    Shortcut { sequence: StandardKey.Open; onActivated: openDialog.open() }
    Shortcut { sequence: StandardKey.ZoomIn; onActivated: root.adjustZoom(1.25) }
    Shortcut { sequence: StandardKey.ZoomOut; onActivated: root.adjustZoom(0.8) }
    Shortcut { sequence: "Ctrl+0"; enabled: root.loaded; onActivated: root.fit = true }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12
        RowLayout {
            Layout.fillWidth: true
            Button { text: root.chinese ? "打开…" : "Open…"; onClicked: openDialog.open() }
            Item { Layout.fillWidth: true }
            Button {
                text: "−"
                enabled: root.loaded
                Accessible.name: root.chinese ? "缩小" : "Zoom out"
                onClicked: root.adjustZoom(0.8)
            }
            Button {
                text: "+"
                enabled: root.loaded
                Accessible.name: root.chinese ? "放大" : "Zoom in"
                onClicked: root.adjustZoom(1.25)
            }
            Button {
                text: root.chinese ? "适合窗口" : "Fit"
                enabled: root.loaded
                highlighted: root.fit && root.loaded
                onClicked: root.fit = true
            }
            Button {
                text: root.chinese ? "旋转" : "Rotate"
                enabled: root.loaded
                onClicked: root.rotationSteps = (root.rotationSteps + 1) % 4
            }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 16
            color: root.windowColors.surface
            Flickable {
                id: viewport
                anchors.fill: parent
                anchors.margins: 12
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                contentWidth: Math.max(width, root.viewWidth * root.ratio)
                contentHeight: Math.max(height, root.viewHeight * root.ratio)
                ScrollBar.vertical: ScrollBar {}
                ScrollBar.horizontal: ScrollBar {}
                Item {
                    width: viewport.contentWidth
                    height: viewport.contentHeight
                    Image {
                        id: picture
                        objectName: "viewedImage"
                        anchors.centerIn: parent
                        width: root.nativeWidth * root.ratio
                        height: root.nativeHeight * root.ratio
                        source: root.imageFile
                        asynchronous: true
                        autoTransform: true
                        rotation: root.rotationSteps * 90
                        Accessible.role: Accessible.Graphic
                        Accessible.name: Utilities.fileName(root.imageFile)
                    }
                }
            }
            Label {
                anchors.centerIn: parent
                visible: !root.loaded
                text: picture.status === Image.Error ? (root.chinese ? "无法打开这张图片。" : "Unable to open this image.")
                      : picture.status === Image.Loading ? (root.chinese ? "正在加载…" : "Loading…")
                      : (root.chinese ? "打开一张图片开始查看" : "Open an image to start")
                color: root.windowColors.textSecondary
            }
        }
        Label {
            visible: root.loaded
            text: Math.round(root.ratio * 100) + "%  ·  " + root.nativeWidth + " × " + root.nativeHeight
            color: root.windowColors.textSecondary
        }
    }

    FileDialog {
        id: openDialog
        title: root.chinese ? "打开图片" : "Open image"
        nameFilters: [root.chinese ? "图片 (*.png *.jpg *.jpeg *.webp *.bmp *.gif *.avif *.svg)" : "Images (*.png *.jpg *.jpeg *.webp *.bmp *.gif *.avif *.svg)", root.chinese ? "所有文件 (*)" : "All files (*)"]
        onAccepted: root.openFile(selectedFile)
    }
}
