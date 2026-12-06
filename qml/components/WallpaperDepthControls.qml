// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Owo.Visuals
import Owo.Controls
import KLDE.Backends

ColumnLayout {
    id: root
    readonly property var effects: Shell.wallpaperEffects.state
    readonly property string status: effects.depthStatus
    readonly property var models: Shell.matting.models.filter(model => model.id !== "rmbg-1.4-q")
    readonly property string selectedModel: {
        const id = Shell.settings.values["wallpaper.depthModel"];
        return root.models.some(model => model.id === id) ? id : "u2netp";
    }
    spacing: Tokens.space8

    Label {
        text: I18n.t("wallpaper.depth.help")
        color: Tokens.textSecondary
        font: Tokens.caption
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }
    OwoSelect {
        id: modelChoice
        objectName: "canvasModelSelect"
        Layout.fillWidth: true
        Accessible.name: I18n.t("clock.canvas.model")
        enabled: !root.effects.depthBusy
        model: root.models.map(model => model.title)
        currentIndex: Math.max(0, root.models.findIndex(model => model.id === root.selectedModel))
        onActivated: index => {
            Shell.settings.setValue("wallpaper.depthModel", root.models[index].id);
            currentIndex = Qt.binding(() => Math.max(0, root.models.findIndex(model => model.id === root.selectedModel)));
        }
    }
    Flow {
        Layout.fillWidth: true
        spacing: Tokens.space8
        OwoButton {
            objectName: "settingsDepthGenerate"
            text: I18n.t("wallpaper.depth.generate")
            enabled: !root.effects.depthBusy
            onClicked: Shell.wallpaperEffects.generateDepth(WallpaperSource.original)
        }
        OwoButton {
            objectName: "wallpaperDepthBrush"
            text: I18n.t("wallpaper.depth.brush")
            enabled: !root.effects.depthBusy
            onClicked: {
                brush.previewSource = WallpaperSource.original;
                brush.open();
            }
        }
    }
    Label {
        objectName: "wallpaperDepthStatus"
        text: {
            if (root.status.length > 0)
                return I18n.t("wallpaper.depth.status." + root.status);
            if (WallpaperSource.customForeground.length > 0)
                return I18n.t("wallpaper.depth.status.ready");
            return root.effects.hasStoredForeground ? I18n.t("wallpaper.depth.status.background-changed") : "";
        }
        visible: text.length > 0
        font: Tokens.body
        color: root.effects.depthBusy || root.status.length === 0 ? Tokens.textSecondary : Tokens.error
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }

    Dialog {
        id: brush
        objectName: "wallpaperDepthBrushDialog"
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(820, parent ? parent.width - Tokens.space32 : 820)
        height: Math.min(640, parent ? parent.height - Tokens.space32 : 640)
        title: I18n.t("wallpaper.depth.brush")
        modal: true
        padding: Tokens.space16
        property url previewSource
        readonly property rect region: Qt.rect(stroke.strokeLeft, stroke.strokeTop,
                                                stroke.strokeRight - stroke.strokeLeft, stroke.strokeBottom - stroke.strokeTop)

        onAboutToShow: stroke.reset()
        background: Rectangle {
            color: Tokens.surfaceElevated
            radius: Tokens.radiusXL
            border.color: Tokens.surfaceEdge
        }
        contentItem: ColumnLayout {
            spacing: Tokens.space8
            Label {
                text: I18n.t("wallpaper.depth.brush-hint")
                color: Tokens.textPrimary
                font: Tokens.body
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
            }
            Image {
                id: wallpaper
                Layout.fillWidth: true
                Layout.fillHeight: true
                source: brush.visible ? brush.previewSource : ""
                sourceSize: Qt.size(1440, 1440)
                fillMode: Image.PreserveAspectFit
                asynchronous: true

                Canvas {
                    id: stroke
                    objectName: "wallpaperDepthStroke"
                    anchors.centerIn: parent
                    width: wallpaper.paintedWidth
                    height: wallpaper.paintedHeight
                    property var points: []
                    property real strokeLeft: 0
                    property real strokeRight: 0
                    property real strokeTop: 0
                    property real strokeBottom: 0

                    function reset(): void {
                        points = [];
                        strokeLeft = 0;
                        strokeRight = 0;
                        strokeTop = 0;
                        strokeBottom = 0;
                        requestPaint();
                    }
                    function addPoint(x: real, y: real): void {
                        const point = Qt.point(Math.max(0, Math.min(1, x / width)),
                                               Math.max(0, Math.min(1, y / height)));
                        if (points.length === 0) {
                            strokeLeft = strokeRight = point.x;
                            strokeTop = strokeBottom = point.y;
                        } else {
                            strokeLeft = Math.min(strokeLeft, point.x);
                            strokeRight = Math.max(strokeRight, point.x);
                            strokeTop = Math.min(strokeTop, point.y);
                            strokeBottom = Math.max(strokeBottom, point.y);
                        }
                        points.push(point);
                        requestPaint();
                    }
                    onPaint: {
                        const ctx = getContext("2d");
                        ctx.clearRect(0, 0, width, height);
                        if (points.length < 2)
                            return;
                        ctx.lineWidth = 4;
                        ctx.strokeStyle = Tokens.primary;
                        ctx.lineCap = "round";
                        ctx.lineJoin = "round";
                        ctx.beginPath();
                        ctx.moveTo(points[0].x * width, points[0].y * height);
                        for (let i = 1; i < points.length; ++i)
                            ctx.lineTo(points[i].x * width, points[i].y * height);
                        ctx.stroke();
                    }
                    MouseArea {
                        anchors.fill: parent
                        enabled: wallpaper.status === Image.Ready
                        cursorShape: Qt.CrossCursor
                        onPressed: mouse => {
                            stroke.reset();
                            stroke.addPoint(mouse.x, mouse.y);
                        }
                        onPositionChanged: mouse => {
                            if (pressed)
                                stroke.addPoint(mouse.x, mouse.y);
                        }
                        onReleased: mouse => stroke.addPoint(mouse.x, mouse.y)
                        onCanceled: stroke.reset()
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                OwoButton {
                    text: I18n.t("wallpaper.depth.cancel")
                    onClicked: brush.close()
                }
                OwoButton {
                    text: I18n.t("wallpaper.depth.redraw")
                    onClicked: stroke.reset()
                }
                Item { Layout.fillWidth: true }
                OwoButton {
                    objectName: "wallpaperDepthGenerateRegion"
                    text: I18n.t("wallpaper.depth.generate-selection")
                    emphasized: true
                    enabled: !root.effects.depthBusy && brush.region.width >= 0.025 && brush.region.height >= 0.025
                    onClicked: {
                        Shell.wallpaperEffects.generateDepthInRegion(brush.previewSource, brush.region);
                        brush.close();
                    }
                }
            }
        }
    }
}
