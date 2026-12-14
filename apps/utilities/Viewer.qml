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
    property var gallery: []
    property int galleryIndex: -1
    property real zoom: 1
    property bool fit: true
    property int rotationSteps: 0
    property string copiedNotice: ""
    readonly property bool sideways: Math.abs(rotationSteps) % 2 === 1
    readonly property real nativeWidth: Math.max(1, picture.sourceSize.width)
    readonly property real nativeHeight: Math.max(1, picture.sourceSize.height)
    readonly property real viewWidth: sideways ? nativeHeight : nativeWidth
    readonly property real viewHeight: sideways ? nativeWidth : nativeHeight
    readonly property real ratio: fit ? Math.min(viewport.width / viewWidth, viewport.height / viewHeight, 1) : zoom
    readonly property bool loaded: picture.status === Image.Ready
    readonly property bool hasGalleryNav: gallery.length > 1 && galleryIndex >= 0
    title: (imageFile.toString().length ? Utilities.fileName(imageFile) + " · " : "")
           + (chinese ? "owoDE 图片查看器" : "owoDE Image Viewer")

    function openFile(url: url): void {
        imageFile = url;
        rotationSteps = 0;
        fit = true;
        viewport.contentX = 0;
        viewport.contentY = 0;
        const list = Utilities.siblingImages(url);
        gallery = list;
        let idx = -1;
        const target = url.toString();
        for (let i = 0; i < list.length; ++i) {
            if (list[i].toString() === target) {
                idx = i;
                break;
            }
        }
        galleryIndex = idx;
    }
    function stepGallery(delta: int): void {
        if (!hasGalleryNav)
            return;
        const next = ((galleryIndex + delta) % gallery.length + gallery.length) % gallery.length;
        galleryIndex = next;
        imageFile = gallery[next];
        rotationSteps = 0;
        fit = true;
        viewport.contentX = 0;
        viewport.contentY = 0;
    }
    function adjustZoom(factor: real): void {
        if (!loaded)
            return;
        zoom = Math.max(0.05, Math.min(ratio * factor, 6));
        fit = false;
    }
    function toggleActualSize(): void {
        if (!loaded)
            return;
        if (fit) {
            zoom = 1;
            fit = false;
        } else {
            fit = true;
        }
    }
    Timer {
        id: copyReset
        interval: 1500
        onTriggered: root.copiedNotice = ""
    }
    Component.onCompleted: {
        if (initialFile.toString().length)
            openFile(initialFile);
    }
    Shortcut { sequence: StandardKey.Open; onActivated: openDialog.open() }
    Shortcut { sequence: StandardKey.ZoomIn; onActivated: root.adjustZoom(1.25) }
    Shortcut { sequence: StandardKey.ZoomOut; onActivated: root.adjustZoom(0.8) }
    Shortcut { sequence: "Ctrl+0"; enabled: root.loaded; onActivated: root.fit = true }
    Shortcut { sequence: "0"; enabled: root.loaded; onActivated: root.fit = true }
    Shortcut { sequence: "1"; enabled: root.loaded; onActivated: root.toggleActualSize() }
    Shortcut { sequence: "R"; enabled: root.loaded; onActivated: root.rotationSteps = (root.rotationSteps + 1) % 4 }
    Shortcut { sequence: "Shift+R"; enabled: root.loaded; onActivated: root.rotationSteps = (root.rotationSteps + 3) % 4 }
    Shortcut { sequence: "Left"; enabled: root.hasGalleryNav; onActivated: root.stepGallery(-1) }
    Shortcut { sequence: "Right"; enabled: root.hasGalleryNav; onActivated: root.stepGallery(1) }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Button { text: root.chinese ? "打开…" : "Open…"; onClicked: openDialog.open() }
            Button {
                objectName: "viewerPrev"
                text: "‹"
                enabled: root.hasGalleryNav
                Accessible.name: root.chinese ? "上一张" : "Previous image"
                onClicked: root.stepGallery(-1)
            }
            Button {
                objectName: "viewerNext"
                text: "›"
                enabled: root.hasGalleryNav
                Accessible.name: root.chinese ? "下一张" : "Next image"
                onClicked: root.stepGallery(1)
            }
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
                text: "1:1"
                enabled: root.loaded
                highlighted: !root.fit && Math.abs(root.zoom - 1) < 0.01 && root.loaded
                onClicked: {
                    root.zoom = 1;
                    root.fit = false;
                }
            }
            Button {
                text: root.chinese ? "适合窗口" : "Fit"
                enabled: root.loaded
                highlighted: root.fit && root.loaded
                onClicked: root.fit = true
            }
            Button {
                text: "↺"
                enabled: root.loaded
                Accessible.name: root.chinese ? "向左旋转" : "Rotate left"
                onClicked: root.rotationSteps = (root.rotationSteps + 3) % 4
            }
            Button {
                text: "↻"
                enabled: root.loaded
                Accessible.name: root.chinese ? "向右旋转" : "Rotate right"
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
                        Behavior on rotation {
                            enabled: !root.reducedMotion
                            NumberAnimation { duration: 180; easing.type: Easing.OutCubic }
                        }
                    }
                    TapHandler {
                        onDoubleTapped: root.toggleActualSize()
                    }
                }
                WheelHandler {
                    enabled: root.loaded
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                    onWheel: event => {
                        root.adjustZoom(event.angleDelta.y > 0 ? 1.15 : 0.87);
                    }
                }
            }
            DropArea {
                anchors.fill: parent
                keys: ["text/uri-list"]
                onDropped: drop => {
                    if (drop.hasUrls && drop.urls.length > 0) {
                        root.openFile(drop.urls[0]);
                        drop.acceptProposedAction();
                    }
                }
            }
            Label {
                anchors.centerIn: parent
                visible: !root.loaded
                text: picture.status === Image.Error ? (root.chinese ? "无法打开这张图片。" : "Unable to open this image.")
                      : picture.status === Image.Loading ? (root.chinese ? "正在加载…" : "Loading…")
                      : (root.chinese ? "打开或拖入一张图片开始查看" : "Open or drop an image to start")
                color: root.windowColors.textSecondary
            }
        }
        RowLayout {
            Layout.fillWidth: true
            visible: root.loaded
            spacing: 12
            Label {
                objectName: "viewerInfo"
                text: Math.round(root.ratio * 100) + "%  ·  " + root.nativeWidth + " × " + root.nativeHeight
                      + (root.hasGalleryNav ? "  ·  " + (root.galleryIndex + 1) + " / " + root.gallery.length : "")
                color: root.windowColors.textSecondary
            }
            Item { Layout.fillWidth: true }
            ToolButton {
                text: root.copiedNotice.length ? root.copiedNotice : (root.chinese ? "复制路径" : "Copy path")
                onClicked: {
                    Utilities.copyPath(root.imageFile);
                    root.copiedNotice = root.chinese ? "已复制 ✓" : "Copied ✓";
                    copyReset.restart();
                }
            }
        }
    }

    FileDialog {
        id: openDialog
        title: root.chinese ? "打开图片" : "Open image"
        nameFilters: [root.chinese ? "图片 (*.png *.jpg *.jpeg *.webp *.bmp *.gif *.avif *.svg)" : "Images (*.png *.jpg *.jpeg *.webp *.bmp *.gif *.avif *.svg)", root.chinese ? "所有文件 (*)" : "All files (*)"]
        onAccepted: root.openFile(selectedFile)
    }
}
