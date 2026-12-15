// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import Owo.Visuals
import Owo.Controls
import KLDE.Backends

ShellPopup {
    id: root
    objectName: "clockCanvasEditor"
    width: Math.min(1180, parent ? parent.width - Tokens.space32 : 1120)
    height: Math.min(780, parent ? parent.height - Tokens.space32 : 740)

    property bool lockPreviewMode: false
    property bool hoverParallaxEnabled: true
    property bool snapEnabled: true
    property bool gridEnabled: false
    property int activeSnapX: -1
    property int activeSnapY: -1
    property real pointerShiftX: 0
    property real pointerShiftY: 0
    property bool importFontFailed: false

    readonly property var vals: Shell.settings.values
    readonly property var xSnapTargets: [160, 333, 500, 667, 840]
    readonly property var ySnapTargets: [180, 225, 333, 500, 667, 760]
    readonly property string wallpaperChoice: Shell.state.snapshot.appearance.wallpaper
    readonly property url foregroundAsset: {
        if (WallpaperSource.customForeground.length > 0)
            return WallpaperSource.customForeground;
        if (WallpaperSource.effects.customBackground.length > 0)
            return "";
        if (String(WallpaperSource.packForeground).length > 0)
            return WallpaperSource.packForeground;
        if (Shell.settings.persistent && Shell.matting.enabled && String(Shell.matting.foregroundAsset).length > 0)
            return Shell.matting.foregroundAsset;
        if (wallpaperChoice === "snow")
            return Assets.root + "wallpapers/snow-mountains" + (Tokens.darkMode ? "-night" : "") + ".svg";
        return "";
    }
    readonly property var fontStyles: ["android", "condensed", "slender", "geometric", "rounded", "mono"].concat(vals["lockscreen.clockFontSource"] ? ["custom"] : [])
    readonly property var installedThemes: Shell.wallpaperTheme.availableThemePacks(Shell.language.locale, Shell.wallpaperTheme.packRevision + Shell.language.revision)
    readonly property var wallpaperItems: {
        const list = [
            { id: "snow", label: I18n.t("wallpaper.builtin.snow") },
            { id: "abstract", label: I18n.t("wallpaper.builtin.abstract") },
            { id: "quiet", label: I18n.t("wallpaper.builtin.quiet") },
            { id: "kemono", label: I18n.t("wallpaper.builtin.kemono") }
        ];
        for (let i = 0; i < installedThemes.length; ++i)
            list.push({ id: installedThemes[i].id, label: installedThemes[i].name });
        list.push({ id: "custom", label: I18n.t("wallpaper.custom") });
        return list;
    }
    readonly property var layoutModes: ["horizontal", "stacked", "editorial", "free"]
    readonly property var alignModes: ["left", "center", "right"]
    readonly property var colorModes: ["auto", "accent", "light", "dark", "custom"]
    readonly property var colorSwatches: ["#f5f7ff", "#17202a", Tokens.primary, Tokens.secondary, Tokens.tertiary, "#ffd59e", "#ffb4ab", "#9be7c4"]

    function clampSetting(key: string, val: real, lo: int, hi: int): void {
        Shell.settings.setValue(key, Math.max(lo, Math.min(hi, Math.round(val))));
    }

    function snapCoordinate(rawVal: real, targets: var, threshold: real, bypass: bool): var {
        if (!snapEnabled || bypass)
            return ({
                    "value": rawVal,
                    "guide": -1
                });
        let bestGuide = -1;
        let bestDist = threshold + 0.001;
        for (let i = 0; i < targets.length; ++i) {
            const dist = Math.abs(rawVal - targets[i]);
            if (dist < bestDist) {
                bestDist = dist;
                bestGuide = targets[i];
            }
        }
        return bestGuide >= 0 ? ({
                "value": bestGuide,
                "guide": bestGuide
            }) : ({
                "value": rawVal,
                "guide": -1
            });
    }

    onClosed: {
        pointerShiftX = 0;
        pointerShiftY = 0;
        activeSnapX = -1;
        activeSnapY = -1;
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: Tokens.space12

        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space12
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Label {
                    text: I18n.t("clock.canvas.title")
                    font: Tokens.headline
                    color: Tokens.textPrimary
                }
                Label {
                    text: I18n.t("clock.canvas.subtitle")
                    font: Tokens.caption
                    color: Tokens.textSecondary
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
            OwoButton {
                objectName: "clockCanvasReset"
                text: I18n.t("clock.canvas.reset")
                onClicked: Shell.settings.resetClockCanvas()
            }
            OwoButton {
                objectName: "clockCanvasClose"
                text: I18n.t("clock.canvas.close")
                emphasized: true
                onClicked: root.close()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Tokens.space16

            // Left interactive live WYSIWYG canvas stage
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 640
                spacing: Tokens.space8

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Tokens.space8
                    OwoButton {
                        objectName: "canvasModeDesktop"
                        text: I18n.t("clock.canvas.mode.desktop")
                        emphasized: !root.lockPreviewMode
                        onClicked: root.lockPreviewMode = false
                    }
                    OwoButton {
                        objectName: "canvasModeLock"
                        text: I18n.t("clock.canvas.mode.lock")
                        emphasized: root.lockPreviewMode
                        onClicked: root.lockPreviewMode = true
                    }
                    Item {
                        Layout.fillWidth: true
                    }
                    OwoButton {
                        objectName: "canvasSnapToggle"
                        text: I18n.t("clock.canvas.snap")
                        emphasized: root.snapEnabled
                        onClicked: {
                            root.snapEnabled = !root.snapEnabled;
                            if (!root.snapEnabled) {
                                root.activeSnapX = -1;
                                root.activeSnapY = -1;
                            }
                        }
                    }
                    OwoButton {
                        objectName: "canvasGridToggle"
                        text: I18n.t("clock.canvas.grid")
                        emphasized: root.gridEnabled
                        onClicked: root.gridEnabled = !root.gridEnabled
                    }
                    OwoButton {
                        objectName: "canvasParallaxToggle"
                        text: I18n.t("clock.canvas.parallax-preview")
                        emphasized: root.hoverParallaxEnabled
                        onClicked: {
                            root.hoverParallaxEnabled = !root.hoverParallaxEnabled;
                            if (!root.hoverParallaxEnabled) {
                                root.pointerShiftX = 0;
                                root.pointerShiftY = 0;
                            }
                        }
                    }
                }

                Item {
                    id: stageFrame
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    readonly property real targetRatio: Screen.width > 0 && Screen.height > 0 ? (Screen.width / Screen.height) : (16 / 10)
                    readonly property real canvasWidth: Math.min(width, height * targetRatio)
                    readonly property real canvasHeight: Math.min(height, width / targetRatio)

                    Rectangle {
                        id: canvasSurface
                        objectName: "clockCanvasStage"
                        anchors.centerIn: parent
                        width: stageFrame.canvasWidth
                        height: stageFrame.canvasHeight
                        radius: Tokens.radiusL
                        color: Tokens.surfaceContainer
                        border.width: dropArea.containsDrag ? 2 : 1
                        border.color: dropArea.containsDrag ? Tokens.primary : Tokens.outline
                        clip: true
                        focus: true

                        Keys.onPressed: event => {
                            if (liveLandscape.freeLayout)
                                return;
                            const step = (event.modifiers & Qt.ShiftModifier) ? 2 : 10;
                            const curX = root.vals["lockscreen.clockX"] !== undefined ? root.vals["lockscreen.clockX"] : 500;
                            const curY = root.vals["lockscreen.clockY"] !== undefined ? root.vals["lockscreen.clockY"] : 225;
                            const curS = root.vals["lockscreen.clockScale"] !== undefined ? root.vals["lockscreen.clockScale"] : 100;
                            if (event.key === Qt.Key_Left) {
                                root.clampSetting("lockscreen.clockX", curX - step, 100, 900);
                                event.accepted = true;
                            } else if (event.key === Qt.Key_Right) {
                                root.clampSetting("lockscreen.clockX", curX + step, 100, 900);
                                event.accepted = true;
                            } else if (event.key === Qt.Key_Up) {
                                root.clampSetting("lockscreen.clockY", curY - step, 80, 880);
                                event.accepted = true;
                            } else if (event.key === Qt.Key_Down) {
                                root.clampSetting("lockscreen.clockY", curY + step, 80, 880);
                                event.accepted = true;
                            } else if (event.key === Qt.Key_BracketLeft || event.key === Qt.Key_Minus) {
                                root.clampSetting("lockscreen.clockScale", curS - 5, 40, 220);
                                event.accepted = true;
                            } else if (event.key === Qt.Key_BracketRight || event.key === Qt.Key_Equal || event.key === Qt.Key_Plus) {
                                root.clampSetting("lockscreen.clockScale", curS + 5, 40, 220);
                                event.accepted = true;
                            }
                        }

                        LockLandscape {
                            id: liveLandscape
                            objectName: "canvasLockLandscape"
                            anchors.fill: parent
                            wallpaperSource: WallpaperSource.original
                            foregroundSource: root.foregroundAsset
                            depthEnabled: root.vals["wallpaper.depthEnabled"] === true
                            clockFontsRoot: Assets.root + "fonts/"
                            clockVisible: root.lockPreviewMode ? (root.vals["lockscreen.clockEnabled"] !== false) : (root.vals["desktop.clockEnabled"] !== false)
                            clockStyle: root.vals["lockscreen.clockStyle"]
                            clockFontSource: root.vals["lockscreen.clockFontSource"]
                            clockLayout: root.vals["lockscreen.clockLayout"] || "horizontal"
                            clockParts: root.vals["lockscreen.clockParts"] || "[]"
                            calendarDate: new Date(Shell.time.reading.dateTime)
                            editClockParts: true
                            onClockPartChanged: (index, x, y, size) => {
                                const parts = liveLandscape.savedParts.slice();
                                parts[index] = [x, y, size];
                                Shell.settings.setValue("lockscreen.clockParts", JSON.stringify(parts));
                            }
                            clockAlign: root.vals["lockscreen.clockAlign"] || "center"
                            clockX: root.vals["lockscreen.clockX"] !== undefined ? root.vals["lockscreen.clockX"] : 500
                            clockY: root.vals["lockscreen.clockY"] !== undefined ? root.vals["lockscreen.clockY"] : 225
                            clockScale: root.vals["lockscreen.clockScale"] !== undefined ? root.vals["lockscreen.clockScale"] : 100
                            clockWeightOverride: root.vals["lockscreen.clockWeight"] !== undefined ? root.vals["lockscreen.clockWeight"] : 0
                            clockTracking: root.vals["lockscreen.clockTracking"] !== undefined ? root.vals["lockscreen.clockTracking"] : 0
                            clockOpacityPercent: root.vals["lockscreen.clockOpacity"] !== undefined ? root.vals["lockscreen.clockOpacity"] : -1
                            showDate: root.vals["lockscreen.clockShowDate"] !== false
                            datePosition: root.vals["lockscreen.clockDatePosition"] || "above"
                            clockColorMode: root.vals["lockscreen.clockColorMode"] || "auto"
                            clockCustomColor: root.vals["lockscreen.clockCustomColor"] || ""
                            accentColor: Tokens.primary
                            depthStrength: root.vals["wallpaper.depthStrength"] !== undefined ? root.vals["wallpaper.depthStrength"] : 2
                            depthShiftX: root.hoverParallaxEnabled ? root.pointerShiftX : 0
                            depthShiftY: root.hoverParallaxEnabled ? root.pointerShiftY : 0
                            timeText: Shell.time.reading.timeText
                            dateText: I18n.date(Shell.time.reading.dateTime, false)
                            clockColor: Tokens.darkMode ? Tokens.primary : "#173b61"
                            dateColor: Tokens.textPrimary
                            dimColor: Tokens.background
                            dimOpacity: root.lockPreviewMode && !Tokens.darkMode ? Tokens.wallpaperDim : 0
                            transparencyEnabled: Tokens.transparencyEnabled
                            blurEnabled: Shell.scenes.current.visual.blurEnabled
                            blurQuality: Shell.scenes.current.visual.blurQuality
                        }

                        // Optional Rule-of-Thirds & safe margin composition grid overlay
                        Item {
                            id: gridOverlay
                            objectName: "canvasGridOverlay"
                            anchors.fill: parent
                            visible: root.gridEnabled
                            opacity: 0.45

                            Rectangle {
                                x: parent.width * 0.10
                                y: parent.height * 0.08
                                width: parent.width * 0.80
                                height: parent.height * 0.80
                                color: "transparent"
                                border.width: 1
                                border.color: Qt.alpha("#ffffff", 0.35)
                            }
                            Rectangle {
                                x: Math.round(parent.width * 0.333)
                                y: 0
                                width: 1
                                height: parent.height
                                color: Qt.alpha("#ffffff", 0.42)
                            }
                            Rectangle {
                                x: Math.round(parent.width * 0.667)
                                y: 0
                                width: 1
                                height: parent.height
                                color: Qt.alpha("#ffffff", 0.42)
                            }
                            Rectangle {
                                x: 0
                                y: Math.round(parent.height * 0.333)
                                width: parent.width
                                height: 1
                                color: Qt.alpha("#ffffff", 0.42)
                            }
                            Rectangle {
                                x: 0
                                y: Math.round(parent.height * 0.667)
                                width: parent.width
                                height: 1
                                color: Qt.alpha("#ffffff", 0.42)
                            }
                            Rectangle {
                                x: Math.round(parent.width * 0.5)
                                y: Math.round(parent.height * 0.5) - 10
                                width: 1
                                height: 20
                                color: Tokens.primary
                            }
                            Rectangle {
                                x: Math.round(parent.width * 0.5) - 10
                                y: Math.round(parent.height * 0.5)
                                width: 20
                                height: 1
                                color: Tokens.primary
                            }
                        }

                        // Smart magnetic snap guide lines shown during free drag
                        Rectangle {
                            id: verticalSnapGuide
                            objectName: "canvasSnapGuideX"
                            visible: root.snapEnabled && dragHandler.pressed && root.activeSnapX >= 0
                            x: Math.round(parent.width * (root.activeSnapX / 1000.0))
                            y: 0
                            width: 1.5
                            height: parent.height
                            color: Tokens.primary
                            opacity: 0.9
                        }
                        Rectangle {
                            id: horizontalSnapGuide
                            objectName: "canvasSnapGuideY"
                            visible: root.snapEnabled && dragHandler.pressed && root.activeSnapY >= 0
                            x: 0
                            y: Math.round(parent.height * (root.activeSnapY / 1000.0))
                            width: parent.width
                            height: 1.5
                            color: Tokens.primary
                            opacity: 0.9
                        }

                        // Visual selection frame & drag handle around clock
                        Rectangle {
                            id: selectionBox
                            visible: liveLandscape.clockVisible && !liveLandscape.freeLayout
                            x: Math.max(4, liveLandscape.clockHitRect.x - 10)
                            y: Math.max(4, liveLandscape.clockHitRect.y - 8)
                            width: Math.min(parent.width - x - 4, liveLandscape.clockHitRect.width + 20)
                            height: Math.min(parent.height - y - 4, liveLandscape.clockHitRect.height + 16)
                            radius: Tokens.radiusM
                            color: dragHandler.pressed ? Qt.alpha(Tokens.primary, 0.08) : "transparent"
                            border.width: dragHandler.pressed || canvasHover.hovered ? 1.5 : 0.75
                            border.color: dragHandler.pressed || canvasHover.hovered ? Qt.alpha(Tokens.primary, 0.9) : Qt.alpha(Tokens.primary, 0.28)

                            Rectangle {
                                visible: dragHandler.pressed || canvasHover.hovered
                                width: 8
                                height: 8
                                radius: 4
                                color: Tokens.primary
                                anchors.left: parent.left
                                anchors.top: parent.top
                                anchors.margins: -3
                            }
                            Rectangle {
                                visible: dragHandler.pressed || canvasHover.hovered
                                width: 8
                                height: 8
                                radius: 4
                                color: Tokens.primary
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: -3
                            }
                            Rectangle {
                                visible: dragHandler.pressed || canvasHover.hovered
                                width: 8
                                height: 8
                                radius: 4
                                color: Tokens.primary
                                anchors.left: parent.left
                                anchors.bottom: parent.bottom
                                anchors.margins: -3
                            }

                            Rectangle {
                                id: resizeKnob
                                objectName: "canvasResizeHandle"
                                visible: dragHandler.pressed || canvasHover.hovered
                                width: 16
                                height: 16
                                radius: 8
                                color: Tokens.primary
                                border.width: 2
                                border.color: Tokens.textOnPrimary
                                anchors.right: parent.right
                                anchors.bottom: parent.bottom
                                anchors.rightMargin: -6
                                anchors.bottomMargin: -6
                                MouseArea {
                                    anchors.fill: parent
                                    anchors.margins: -6
                                    cursorShape: Qt.SizeFDiagCursor
                                    property real startX: 0
                                    property real startY: 0
                                    property int startScale: 100
                                    onPressed: mouse => {
                                        const pt = mapToItem(canvasSurface, mouse.x, mouse.y);
                                        startX = pt.x;
                                        startY = pt.y;
                                        startScale = root.vals["lockscreen.clockScale"] || 100;
                                    }
                                    onPositionChanged: mouse => {
                                        if (!pressed)
                                            return;
                                        const pt = mapToItem(canvasSurface, mouse.x, mouse.y);
                                        const delta = ((pt.x - startX) + (pt.y - startY)) * 0.5;
                                        root.clampSetting("lockscreen.clockScale", startScale + delta * 0.7, 40, 220);
                                    }
                                }
                            }
                        }

                        // Mock auth capsule preview when viewing Lock screen mode
                        Rectangle {
                            visible: root.lockPreviewMode
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.bottom: parent.bottom
                            anchors.bottomMargin: Math.max(12, parent.height * 0.05)
                            width: Math.min(180, parent.width * 0.35)
                            height: 28
                            radius: 14
                            color: Qt.alpha(Tokens.surfaceContainer, 0.82)
                            border.width: 1
                            border.color: Qt.alpha(Tokens.primary, 0.5)
                            Label {
                                anchors.centerIn: parent
                                text: I18n.t("lock.password")
                                font: Tokens.caption
                                color: Tokens.textSecondary
                            }
                        }

                        // Live coordinate & snap indicator pill
                        Rectangle {
                            visible: dragHandler.pressed || canvasHover.hovered
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.margins: Tokens.space12
                            radius: height / 2
                            color: Qt.alpha(Tokens.surfaceContainer, 0.88)
                            border.width: 1
                            border.color: (root.activeSnapX >= 0 || root.activeSnapY >= 0) && dragHandler.pressed ? Tokens.primary : Tokens.outline
                            height: coordLabel.implicitHeight + 10
                            width: coordLabel.implicitWidth + 18
                            Label {
                                id: coordLabel
                                anchors.centerIn: parent
                                font: Tokens.caption
                                color: Tokens.textPrimary
                                text: {
                                    const xPct = Math.round((root.vals["lockscreen.clockX"] !== undefined ? root.vals["lockscreen.clockX"] : 500) / 10);
                                    const yPct = Math.round((root.vals["lockscreen.clockY"] !== undefined ? root.vals["lockscreen.clockY"] : 225) / 10);
                                    const sPct = root.vals["lockscreen.clockScale"] !== undefined ? root.vals["lockscreen.clockScale"] : 100;
                                    const snapped = dragHandler.pressed && (root.activeSnapX >= 0 || root.activeSnapY >= 0);
                                    return "X " + xPct + "% · Y " + yPct + "% · " + sPct + "%" + (snapped ? " · " + I18n.t("clock.canvas.snapped") : "");
                                }
                            }
                        }

                        // Interactive drag + double-click center + wheel + hover parallax area
                        MouseArea {
                            id: dragHandler
                            objectName: "canvasDragArea"
                            enabled: !liveLandscape.freeLayout
                            anchors.fill: parent
                            z: -1
                            hoverEnabled: true
                            cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                            property point pressPos: Qt.point(0, 0)
                            property int startX: 500
                            property int startY: 225
                            onPressed: mouse => {
                                canvasSurface.forceActiveFocus();
                                pressPos = Qt.point(mouse.x, mouse.y);
                                startX = root.vals["lockscreen.clockX"] !== undefined ? root.vals["lockscreen.clockX"] : 500;
                                startY = root.vals["lockscreen.clockY"] !== undefined ? root.vals["lockscreen.clockY"] : 225;
                            }
                            onPositionChanged: mouse => {
                                if (root.hoverParallaxEnabled && canvasSurface.width > 0 && canvasSurface.height > 0 && !pressed) {
                                    root.pointerShiftX = Math.max(-1, Math.min(1, (mouse.x / canvasSurface.width - 0.5) * 2));
                                    root.pointerShiftY = Math.max(-1, Math.min(1, (mouse.y / canvasSurface.height - 0.5) * 2));
                                }
                                if (!pressed || canvasSurface.width <= 0 || canvasSurface.height <= 0)
                                    return;
                                const dx = ((mouse.x - pressPos.x) / canvasSurface.width) * 1000;
                                const dy = ((mouse.y - pressPos.y) / canvasSurface.height) * 1000;
                                const bypassSnap = (mouse.modifiers & Qt.ShiftModifier) !== 0;
                                const sx = root.snapCoordinate(startX + dx, root.xSnapTargets, 15, bypassSnap);
                                const sy = root.snapCoordinate(startY + dy, root.ySnapTargets, 15, bypassSnap);
                                root.activeSnapX = sx.guide;
                                root.activeSnapY = sy.guide;
                                root.clampSetting("lockscreen.clockX", sx.value, 100, 900);
                                root.clampSetting("lockscreen.clockY", sy.value, 80, 880);
                            }
                            onReleased: {
                                root.activeSnapX = -1;
                                root.activeSnapY = -1;
                            }
                            onCanceled: {
                                root.activeSnapX = -1;
                                root.activeSnapY = -1;
                            }
                            onDoubleClicked: {
                                Shell.settings.setValue("lockscreen.clockAlign", "center");
                                Shell.settings.setValue("lockscreen.clockX", 500);
                            }
                            onExited: {
                                root.pointerShiftX = 0;
                                root.pointerShiftY = 0;
                            }
                            onWheel: wheel => {
                                if (wheel.angleDelta.y === 0)
                                    return;
                                const current = root.vals["lockscreen.clockScale"] !== undefined ? root.vals["lockscreen.clockScale"] : 100;
                                const delta = wheel.angleDelta.y > 0 ? 5 : -5;
                                root.clampSetting("lockscreen.clockScale", current + delta, 40, 220);
                                wheel.accepted = true;
                            }
                        }

                        // Helpful hint when clock is currently hidden in the selected view
                        Rectangle {
                            objectName: "canvasHiddenHint"
                            visible: !liveLandscape.clockVisible
                            anchors.centerIn: parent
                            radius: Tokens.radiusPill
                            color: Qt.alpha(Tokens.surfaceContainer, 0.92)
                            border.width: 1
                            border.color: Tokens.outline
                            width: Math.min(parent.width - Tokens.space32, hiddenHintRow.implicitWidth + Tokens.space24)
                            height: hiddenHintRow.implicitHeight + Tokens.space16
                            RowLayout {
                                id: hiddenHintRow
                                anchors.centerIn: parent
                                width: parent.width - Tokens.space24
                                spacing: Tokens.space8
                                Label {
                                    Layout.fillWidth: true
                                    text: I18n.t("clock.canvas.hidden-hint")
                                    font: Tokens.caption
                                    color: Tokens.textPrimary
                                    elide: Text.ElideRight
                                }
                                OwoButton {
                                    objectName: "canvasHiddenEnable"
                                    text: I18n.t("common.on")
                                    emphasized: true
                                    onClicked: Shell.settings.setValue(root.lockPreviewMode ? "lockscreen.clockEnabled" : "desktop.clockEnabled", true)
                                }
                            }
                        }

                        HoverHandler {
                            id: canvasHover
                        }

                        DropArea {
                            id: dropArea
                            anchors.fill: parent
                            onDropped: drop => {
                                if (drop.hasUrls && drop.urls.length > 0)
                                    Shell.importWallpaper(drop.urls[0]);
                            }
                        }

                        // Matting progress overlay chip
                        Rectangle {
                            visible: Shell.matting.busy || Shell.wallpaperTheme.busy
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.margins: Tokens.space12
                            radius: height / 2
                            color: Qt.alpha(Tokens.surfaceContainer, 0.92)
                            height: busyRow.implicitHeight + Tokens.space8 * 2
                            width: busyRow.implicitWidth + Tokens.space16 * 2
                            RowLayout {
                                id: busyRow
                                anchors.centerIn: parent
                                spacing: Tokens.space8
                                BusyIndicator {
                                    running: parent.visible
                                    implicitWidth: 18
                                    implicitHeight: 18
                                }
                                Label {
                                    text: Shell.matting.stage === "downloading" ? I18n.t("clock.canvas.matting.busy-dl") : Shell.matting.busy ? I18n.t("clock.canvas.matting.busy-seg") : I18n.t("wallpaper.stage." + (Shell.wallpaperTheme.stage || "generating"))
                                    font: Tokens.caption
                                    color: Tokens.textPrimary
                                }
                            }
                        }
                    }
                }

                // Quick 1-click Auto-Alignment Toolbar
                RowLayout {
                    visible: !liveLandscape.freeLayout
                    Layout.fillWidth: true
                    spacing: Tokens.space6
                    Item {
                        Layout.fillWidth: true
                    }
                    OwoButton {
                        objectName: "canvasAlignLeftBtn"
                        text: I18n.t("clock.canvas.align.h-left")
                        emphasized: Math.abs((root.vals["lockscreen.clockX"] || 500) - 160) <= 10 && root.vals["lockscreen.clockAlign"] === "left"
                        onClicked: {
                            Shell.settings.setValue("lockscreen.clockAlign", "left");
                            Shell.settings.setValue("lockscreen.clockX", 160);
                        }
                    }
                    OwoButton {
                        objectName: "canvasCenterX"
                        text: I18n.t("clock.canvas.align.h-center")
                        emphasized: Math.abs((root.vals["lockscreen.clockX"] || 500) - 500) <= 10 && root.vals["lockscreen.clockAlign"] === "center"
                        onClicked: {
                            Shell.settings.setValue("lockscreen.clockAlign", "center");
                            Shell.settings.setValue("lockscreen.clockX", 500);
                        }
                    }
                    OwoButton {
                        objectName: "canvasAlignRightBtn"
                        text: I18n.t("clock.canvas.align.h-right")
                        emphasized: Math.abs((root.vals["lockscreen.clockX"] || 500) - 840) <= 10 && root.vals["lockscreen.clockAlign"] === "right"
                        onClicked: {
                            Shell.settings.setValue("lockscreen.clockAlign", "right");
                            Shell.settings.setValue("lockscreen.clockX", 840);
                        }
                    }
                    Rectangle {
                        width: 1
                        height: 20
                        color: Tokens.outline
                        opacity: 0.5
                    }
                    OwoButton {
                        objectName: "canvasAlignTopBtn"
                        text: I18n.t("clock.canvas.align.v-top")
                        emphasized: Math.abs((root.vals["lockscreen.clockY"] || 225) - 180) <= 10
                        onClicked: Shell.settings.setValue("lockscreen.clockY", 180)
                    }
                    OwoButton {
                        objectName: "canvasAlignMiddleBtn"
                        text: I18n.t("clock.canvas.align.v-middle")
                        emphasized: Math.abs((root.vals["lockscreen.clockY"] || 225) - 500) <= 10
                        onClicked: Shell.settings.setValue("lockscreen.clockY", 500)
                    }
                    OwoButton {
                        objectName: "canvasAlignBottomBtn"
                        text: I18n.t("clock.canvas.align.v-bottom")
                        emphasized: Math.abs((root.vals["lockscreen.clockY"] || 225) - 760) <= 10
                        onClicked: Shell.settings.setValue("lockscreen.clockY", 760)
                    }
                    Item {
                        Layout.fillWidth: true
                    }
                }

                Label {
                    text: I18n.t(liveLandscape.freeLayout ? "clock.canvas.free-hint" : "clock.canvas.drop-hint")
                    font: Tokens.caption
                    color: Tokens.textSecondary
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }

            // Right inspector sidebar
            ScrollView {
                objectName: "canvasInspectorScroll"
                Layout.preferredWidth: Math.min(376, Math.max(296, Math.round(root.width * 0.35)))
                Layout.minimumWidth: 280
                Layout.fillHeight: true
                clip: true
                contentWidth: availableWidth

                ColumnLayout {
                    width: parent.width
                    spacing: Tokens.space12

                    // 1. Toggles for Desktop & Lockscreen & Depth
                    SettingsSection {
                        title: I18n.t("clock.canvas.section.wallpaper")
                        OwoSwitch {
                            Layout.fillWidth: true
                            objectName: "canvasDesktopClockToggle"
                            text: I18n.t("clock.canvas.desktop-toggle")
                            checked: root.vals["desktop.clockEnabled"] !== false
                            onToggled: requested => Shell.settings.setValue("desktop.clockEnabled", requested)
                        }
                        OwoSwitch {
                            Layout.fillWidth: true
                            objectName: "canvasLockClockToggle"
                            text: I18n.t("clock.canvas.lock-toggle")
                            checked: root.vals["lockscreen.clockEnabled"] !== false
                            onToggled: requested => Shell.settings.setValue("lockscreen.clockEnabled", requested)
                        }
                        OwoSwitch {
                            Layout.fillWidth: true
                            objectName: "canvasDepthToggle"
                            text: I18n.t("clock.canvas.depth-toggle")
                            checked: root.vals["wallpaper.depthEnabled"] === true
                            onToggled: requested => Shell.settings.setValue("wallpaper.depthEnabled", requested)
                        }

                        OwoSelect {
                            id: canvasWallpaperChoice
                            Layout.fillWidth: true
                            model: root.wallpaperItems.map(item => item.label)
                            currentIndex: Math.max(0, root.wallpaperItems.findIndex(item => item.id === Tokens.wallpaperChoice))
                            onActivated: index => {
                                const selected = root.wallpaperItems[index];
                                if (selected && selected.id === "custom" && !root.vals["appearance.wallpaperFile"])
                                    canvasWallpaperDialog.open();
                                else if (selected)
                                    Shell.state.requestValue("appearance.wallpaper", selected.id);
                                canvasWallpaperChoice.currentIndex = Qt.binding(() => Math.max(0, root.wallpaperItems.findIndex(item => item.id === Tokens.wallpaperChoice)));
                            }
                        }

                        OwoButton {
                            objectName: "canvasImportWallpaper"
                            Layout.fillWidth: true
                            text: I18n.t("wallpaper.import")
                            emphasized: true
                            enabled: Shell.wallpaperTheme.enabled && !Shell.wallpaperTheme.busy
                            onClicked: canvasWallpaperDialog.open()
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Tokens.space8
                            OwoTextField {
                                id: canvasUrlField
                                Layout.fillWidth: true
                                placeholderText: I18n.t("wallpaper.address-placeholder")
                                enabled: Shell.wallpaperTheme.enabled && !Shell.wallpaperTheme.busy
                                onAccepted: Shell.importWallpaperAddress(text)
                            }
                            OwoButton {
                                text: I18n.t("wallpaper.apply")
                                implicitHeight: canvasUrlField.implicitHeight
                                enabled: canvasUrlField.text.trim().length > 0 && Shell.wallpaperTheme.enabled && !Shell.wallpaperTheme.busy
                                onClicked: Shell.importWallpaperAddress(canvasUrlField.text)
                            }
                        }

                        WallpaperDepthControls {
                            Layout.fillWidth: true
                        }
                    }

                    // 2. Layout & Position
                    SettingsSection {
                        title: I18n.t("clock.canvas.section.layout")
                        Label {
                            text: I18n.t("clock.canvas.layout")
                            font: Tokens.label
                            color: Tokens.textSecondary
                        }
                        OwoSelect {
                            id: canvasLayoutChoice
                            objectName: "canvasLayoutChoice"
                            Layout.fillWidth: true
                            model: root.layoutModes.map(m => I18n.t("clock.canvas.layout." + m))
                            currentIndex: Math.max(0, root.layoutModes.indexOf(root.vals["lockscreen.clockLayout"]))
                            onActivated: index => {
                                Shell.settings.setValue("lockscreen.clockLayout", root.layoutModes[index]);
                                canvasLayoutChoice.currentIndex = Qt.binding(() => Math.max(0, root.layoutModes.indexOf(root.vals["lockscreen.clockLayout"])));
                            }
                        }
                        Label {
                            visible: !liveLandscape.freeLayout
                            text: I18n.t("clock.canvas.align")
                            font: Tokens.label
                            color: Tokens.textSecondary
                        }
                        OwoSelect {
                            objectName: "canvasAlignChoice"
                            visible: !liveLandscape.freeLayout
                            Layout.fillWidth: true
                            model: root.alignModes.map(a => I18n.t("clock.canvas.align." + a))
                            currentIndex: Math.max(0, root.alignModes.indexOf(root.vals["lockscreen.clockAlign"]))
                            onActivated: index => Shell.settings.setValue("lockscreen.clockAlign", root.alignModes[index])
                        }
                        OwoSwitch {
                            Layout.fillWidth: true
                            objectName: "canvasShowDateSwitch"
                            text: I18n.t("clock.canvas.show-date")
                            checked: root.vals["lockscreen.clockShowDate"] !== false
                            onToggled: requested => Shell.settings.setValue("lockscreen.clockShowDate", requested)
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            visible: !liveLandscape.freeLayout && root.vals["lockscreen.clockShowDate"] !== false
                            spacing: Tokens.space8
                            OwoButton {
                                Layout.fillWidth: true
                                text: I18n.t("clock.canvas.date-above")
                                emphasized: root.vals["lockscreen.clockDatePosition"] !== "below"
                                onClicked: Shell.settings.setValue("lockscreen.clockDatePosition", "above")
                            }
                            OwoButton {
                                Layout.fillWidth: true
                                text: I18n.t("clock.canvas.date-below")
                                emphasized: root.vals["lockscreen.clockDatePosition"] === "below"
                                onClicked: Shell.settings.setValue("lockscreen.clockDatePosition", "below")
                            }
                        }
                    }

                    // 3. Typography & Size
                    SettingsSection {
                        title: I18n.t("clock.canvas.section.typography")
                        OwoSelect {
                            id: canvasFontStyle
                            objectName: "canvasFontStyle"
                            Layout.fillWidth: true
                            model: root.fontStyles.map(s => I18n.t("settings.clock.style." + s))
                            currentIndex: Math.max(0, root.fontStyles.indexOf(root.vals["lockscreen.clockStyle"]))
                            onActivated: index => {
                                Shell.settings.setValue("lockscreen.clockStyle", root.fontStyles[index]);
                                canvasFontStyle.currentIndex = Qt.binding(() => Math.max(0, root.fontStyles.indexOf(root.vals["lockscreen.clockStyle"])));
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            OwoButton {
                                text: I18n.t("settings.clock.import")
                                enabled: Shell.settings.persistent
                                onClicked: canvasFontDialog.open()
                            }
                            Label {
                                Layout.fillWidth: true
                                visible: root.vals["lockscreen.clockStyle"] === "custom"
                                text: root.vals["lockscreen.clockFontFamily"] || ""
                                font: Tokens.caption
                                color: Tokens.textSecondary
                                elide: Text.ElideRight
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: I18n.t("clock.canvas.scale")
                                font: Tokens.label
                                color: Tokens.textSecondary
                            }
                            Label {
                                text: (root.vals["lockscreen.clockScale"] || 100) + "%"
                                font: Tokens.caption
                                color: Tokens.textPrimary
                            }
                        }
                        OwoSlider {
                            objectName: "canvasScaleSlider"
                            Layout.fillWidth: true
                            from: 40
                            to: 220
                            stepSize: 5
                            value: root.vals["lockscreen.clockScale"] !== undefined ? root.vals["lockscreen.clockScale"] : 100
                            onMoved: root.clampSetting("lockscreen.clockScale", value, 40, 220)
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: I18n.t("clock.canvas.weight")
                                font: Tokens.label
                                color: Tokens.textSecondary
                            }
                            Label {
                                text: (root.vals["lockscreen.clockWeight"] || 0) === 0 ? I18n.t("common.auto") : String(root.vals["lockscreen.clockWeight"])
                                font: Tokens.caption
                                color: Tokens.textPrimary
                            }
                        }
                        OwoSlider {
                            objectName: "canvasWeightSlider"
                            Layout.fillWidth: true
                            from: 0
                            to: 900
                            stepSize: 100
                            value: root.vals["lockscreen.clockWeight"] !== undefined ? root.vals["lockscreen.clockWeight"] : 0
                            onMoved: root.clampSetting("lockscreen.clockWeight", value, 0, 900)
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: I18n.t("clock.canvas.tracking")
                                font: Tokens.label
                                color: Tokens.textSecondary
                            }
                            Label {
                                text: (root.vals["lockscreen.clockTracking"] || 0) + " px"
                                font: Tokens.caption
                                color: Tokens.textPrimary
                            }
                        }
                        OwoSlider {
                            objectName: "canvasTrackingSlider"
                            Layout.fillWidth: true
                            from: -20
                            to: 40
                            stepSize: 1
                            value: root.vals["lockscreen.clockTracking"] !== undefined ? root.vals["lockscreen.clockTracking"] : 0
                            onMoved: root.clampSetting("lockscreen.clockTracking", value, -20, 40)
                        }
                    }

                    // 4. Color, Opacity & Depth Strength
                    SettingsSection {
                        title: I18n.t("clock.canvas.section.color")
                        OwoSelect {
                            id: canvasColorMode
                            objectName: "canvasColorMode"
                            Layout.fillWidth: true
                            model: root.colorModes.map(c => I18n.t("clock.canvas.color." + c))
                            currentIndex: Math.max(0, root.colorModes.indexOf(root.vals["lockscreen.clockColorMode"]))
                            onActivated: index => {
                                Shell.settings.setValue("lockscreen.clockColorMode", root.colorModes[index]);
                                canvasColorMode.currentIndex = Qt.binding(() => Math.max(0, root.colorModes.indexOf(root.vals["lockscreen.clockColorMode"])));
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Tokens.space8
                            Repeater {
                                model: root.colorSwatches
                                delegate: Rectangle {
                                    required property color modelData
                                    width: 26
                                    height: 26
                                    radius: 13
                                    color: modelData
                                    border.width: root.vals["lockscreen.clockColorMode"] === "custom" && String(root.vals["lockscreen.clockCustomColor"]).toLowerCase() === String(modelData).toLowerCase() ? 2.5 : 1
                                    border.color: border.width > 1 ? Tokens.primary : Tokens.outline
                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            Shell.settings.setValue("lockscreen.clockCustomColor", String(parent.modelData));
                                            Shell.settings.setValue("lockscreen.clockColorMode", "custom");
                                        }
                                    }
                                }
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: I18n.t("clock.canvas.opacity")
                                font: Tokens.label
                                color: Tokens.textSecondary
                            }
                            OwoButton {
                                objectName: "canvasOpacityAutoReset"
                                visible: (root.vals["lockscreen.clockOpacity"] ?? -1) >= 0
                                variant: "text"
                                implicitHeight: 28
                                horizontalPadding: Tokens.space8
                                minimumWidth: 0
                                text: I18n.t("clock.canvas.auto-reset")
                                onClicked: Shell.settings.setValue("lockscreen.clockOpacity", -1)
                            }
                            Label {
                                text: (root.vals["lockscreen.clockOpacity"] ?? -1) < 0 ? I18n.t("common.auto") : (root.vals["lockscreen.clockOpacity"] + "%")
                                font: Tokens.caption
                                color: Tokens.textPrimary
                            }
                        }
                        OwoSlider {
                            objectName: "canvasOpacitySlider"
                            Layout.fillWidth: true
                            from: 20
                            to: 100
                            stepSize: 5
                            value: (root.vals["lockscreen.clockOpacity"] ?? -1) < 0 ? 94 : root.vals["lockscreen.clockOpacity"]
                            onMoved: root.clampSetting("lockscreen.clockOpacity", value, 20, 100)
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: I18n.t("clock.canvas.depth-strength")
                                font: Tokens.label
                                color: Tokens.textSecondary
                            }
                            Label {
                                text: String(root.vals["wallpaper.depthStrength"] !== undefined ? root.vals["wallpaper.depthStrength"] : 2)
                                font: Tokens.caption
                                color: Tokens.textPrimary
                            }
                        }
                        OwoSlider {
                            objectName: "canvasDepthSlider"
                            Layout.fillWidth: true
                            from: 0
                            to: 3
                            stepSize: 1
                            value: root.vals["wallpaper.depthStrength"] !== undefined ? root.vals["wallpaper.depthStrength"] : 2
                            onMoved: root.clampSetting("wallpaper.depthStrength", value, 0, 3)
                        }
                    }
                }
            }
        }
    }

    FileDialog {
        id: canvasWallpaperDialog
        title: I18n.t("wallpaper.import")
        parentWindow: root.parent ? root.parent.Window.window : null
        nameFilters: [I18n.t("wallpaper.image-filter")]
        onAccepted: Shell.importWallpaper(selectedFile)
    }
    FileDialog {
        id: canvasFontDialog
        title: I18n.t("settings.clock.import")
        options: FileDialog.DontUseNativeDialog
        nameFilters: [I18n.t("settings.clock.font-files") + " (*.ttf *.otf)"]
        onAccepted: root.importFontFailed = !Shell.settings.importClockFont(selectedFile)
    }
}
