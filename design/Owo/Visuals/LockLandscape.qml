// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// Shared by the desktop wallpaper layer, interactive canvas editor, installed
// greeter and Visual Lab. Keep dependencies strictly QtQuick-only so the lock
// screen greeter loads cleanly without shell backend plugins.
Item {
    id: root
    property url wallpaperSource
    property url foregroundSource
    property url clockFontSource
    property url clockFontsRoot: "qrc:/assets/fonts/"
    property string clockStyle: "android"
    property string timeText: ""
    property string dateText: ""
    property date calendarDate: new Date()
    property string clockParts: "[]"
    property bool editClockParts: false
    readonly property bool freeLayout: clockLayout === "free"
    readonly property var partDefaults: [
        [325, 225, 100], [425, 225, 100], [500, 225, 100], [575, 225, 100], [675, 225, 100],
        [320, 95, 100], [445, 95, 100], [550, 95, 100], [670, 95, 100]
    ]
    readonly property var savedParts: {
        try {
            const parts = JSON.parse(clockParts);
            return Array.isArray(parts) ? parts : [];
        } catch (error) {
            return [];
        }
    }
    signal clockPartChanged(int index, int x, int y, int size)
    function partPosition(index: int): var {
        return savedParts[index] || partDefaults[index];
    }
    readonly property var partText: {
        const time = timeText.split(":");
        const hours = (time[0] || "").padStart(2, "0");
        const minutes = (time[1] || "").padStart(2, "0");
        return [hours[0], hours[1], ":", minutes[0], minutes[1],
                Qt.formatDate(calendarDate, "yyyy"), Qt.formatDate(calendarDate, "MMMM"),
                Qt.formatDate(calendarDate, "d"), Qt.formatDate(calendarDate, "dddd")];
    }
    property bool depthEnabled: true
    property bool transparencyEnabled: false
    property bool blurEnabled: true
    property int blurQuality: 2
    property bool clockVisible: true
    property string clockLayout: "horizontal"
    property string clockAlign: "center" // "left", "center", "right"
    property int clockX: 500 // permille 100..900
    property int clockY: 225 // permille 80..880
    property int clockScale: 100 // percent 40..220
    property int clockWeightOverride: 0 // 0 = preset default, or 100..900
    property int clockTracking: 0
    property int clockOpacityPercent: -1 // < 0 = follow effect tier
    property bool showDate: true
    property string datePosition: "above" // "above", "below"
    property int depthStrength: 2 // 0..3
    property real depthShiftX: 0 // -1..1 parallax offset
    property real depthShiftY: 0
    property string clockColorMode: "auto" // "auto", "accent", "light", "dark", "custom"
    property string clockCustomColor: ""
    property color accentColor: "#1769a8"
    property color dimColor: "#e8efff"
    property real dimOpacity: 0
    property real topSafeMargin: 16

    // Bounded translucency follows the shell's effect tier. Keep the digits
    // sharp instead of running a live blur in the authentication process.
    readonly property real clockOpacity: clockOpacityPercent >= 0 ? Math.max(0.2, Math.min(1.0, clockOpacityPercent / 100.0)) : (transparencyEnabled && blurEnabled ? [1, 0.94, 0.90, 0.86][Math.max(0, Math.min(3, blurQuality))] : 1)
    property color clockColor: "#173b61"
    property color dateColor: "#15233c"
    readonly property color effectiveClockColor: {
        if (clockColorMode === "custom" && clockCustomColor.length > 0)
            return clockCustomColor;
        if (clockColorMode === "light")
            return "#f5f7ff";
        if (clockColorMode === "dark")
            return "#17202a";
        if (clockColorMode === "accent")
            return accentColor;
        return clockColor;
    }
    readonly property color effectiveDateColor: {
        if (clockColorMode === "light")
            return "#e6edfa";
        if (clockColorMode === "dark")
            return "#15233c";
        if (clockColorMode === "custom" && clockCustomColor.length > 0)
            return clockCustomColor;
        return dateColor;
    }
    readonly property bool depthActive: depthEnabled && background.status === Image.Ready && foreground.status === Image.Ready && String(foregroundSource).length > 0
    readonly property real baseClockPixelSize: Math.min(height * (clockStyle === "android" ? 0.25 : 0.29), width * 0.24, 400)
    readonly property real clockPixelSize: {
        const scaled = baseClockPixelSize * Math.max(0.4, Math.min(2.2, clockScale / 100.0)) * (clockLayout === "stacked" ? 0.78 : clockLayout === "editorial" ? 0.88 : 1.0);
        return Math.max(24, Math.min(height * 0.56, scaled));
    }
    readonly property bool customFontAllowed: String(clockFontSource).startsWith("file:///")
    readonly property url selectedFontSource: clockStyle === "custom" && customFontAllowed ? clockFontSource : clockStyle === "android" ? clockFontsRoot + "google-sans-flex/GoogleSansFlex[ROND,opsz,slnt,wdth,wght].ttf" : clockStyle === "rounded" ? clockFontsRoot + "comfortaa/Comfortaa-Bold.otf" : clockStyle === "geometric" ? clockFontsRoot + "rubik/Rubik[wght].ttf" : clockStyle === "mono" ? "" : clockFontsRoot + "roboto-condensed/RobotoCondensed[wght].ttf"
    readonly property int clockWeight: clockWeightOverride > 0 ? clockWeightOverride : (clockStyle === "android" ? Font.ExtraBold : clockStyle === "slender" ? Font.Light : Font.Bold)
    readonly property string formattedTimeText: {
        if (clockLayout !== "stacked")
            return timeText;
        const parts = String(timeText).split(":");
        return parts.length === 2 ? parts[0] + "\n" + parts[1] : timeText;
    }
    readonly property real parallaxOverscan: (depthActive && depthStrength > 0 && (Math.abs(depthShiftX) > 0.0005 || Math.abs(depthShiftY) > 0.0005)) ? (1.0 + depthStrength * 0.015) : 1.0
    readonly property real maxParallaxPx: parallaxOverscan > 1.0 ? Math.min(width, height) * (parallaxOverscan - 1.0) * 0.42 : 0.0
    readonly property real edgeMargin: Math.max(24, width * 0.03)
    readonly property real textAlignmentFlag: clockAlign === "left" ? Text.AlignLeft : clockAlign === "right" ? Text.AlignRight : Text.AlignHCenter
    readonly property real clockInkTop: {
        if (clockLayout === "stacked")
            return clock.y + Math.max(0, (clock.height - clock.contentHeight) / 2);
        return clock.y + clock.baselineOffset + clockMetrics.tightBoundingRect.y;
    }
    readonly property real clockInkBottom: {
        if (clockLayout === "stacked")
            return clock.y + Math.min(clock.height, (clock.height + clock.contentHeight) / 2);
        return clockInkTop + clockMetrics.tightBoundingRect.height;
    }
    readonly property real clockInkHeight: Math.max(20, clockInkBottom - clockInkTop)
    readonly property real maxBlockWidth: Math.max(80, root.width - root.edgeMargin * 2)
    readonly property real blockVisualWidth: Math.min(maxBlockWidth, Math.max(80, clockProbe.implicitWidth, root.showDate && String(root.dateText).length > 0 ? dateProbe.implicitWidth : 0))
    readonly property real blockVisualLeft: {
        const bw = blockVisualWidth;
        const minL = edgeMargin;
        const maxL = Math.max(minL, root.width - edgeMargin - bw);
        const centerTarget = root.width * (clockX / 1000.0);
        return Math.max(minL, Math.min(maxL, centerTarget - bw * 0.5));
    }
    readonly property rect clockHitRect: {
        const minTop = Math.min(clockInkTop, root.showDate && root.datePosition === "above" ? date.y : clockInkTop);
        const maxBot = Math.max(clockInkBottom, root.showDate && root.datePosition === "below" ? date.y + date.height : clockInkBottom);
        return Qt.rect(Math.max(0, blockVisualLeft), Math.max(0, minTop), Math.max(80, blockVisualWidth), Math.max(36, maxBot - minTop));
    }
    clip: true

    FontLoader {
        id: clockFace
        objectName: "lockClockFontLoader"
        source: root.selectedFontSource
    }
    FontLoader {
        id: fallbackFace
        source: root.clockFontsRoot + "roboto-condensed/RobotoCondensed[wght].ttf"
    }
    Image {
        id: background
        objectName: "lockLandscapeBackground"
        anchors.fill: parent
        source: root.wallpaperSource
        sourceSize: Qt.size(width, height)
        fillMode: Image.PreserveAspectCrop
        scale: root.parallaxOverscan
        transform: Translate {
            x: root.depthShiftX * root.maxParallaxPx * 0.35
            y: root.depthShiftY * root.maxParallaxPx * 0.35
        }
    }
    Rectangle {
        anchors.fill: parent
        color: root.dimColor
        opacity: root.dimOpacity
        visible: root.dimOpacity > 0
    }
    TextMetrics {
        id: clockMetrics
        font: clock.font
        text: clock.text
    }
    Text {
        id: clockProbe
        visible: false
        text: root.formattedTimeText
        textFormat: Text.PlainText
        lineHeight: clock.lineHeight
        font: clock.font
    }
    Text {
        id: dateProbe
        visible: false
        text: root.dateText
        textFormat: Text.PlainText
        font: date.font
    }
    Text {
        id: clock
        objectName: "lockAmbientClock"
        visible: !root.freeLayout && root.clockVisible && root.width > 0 && root.height > 0
        width: root.blockVisualWidth
        x: root.blockVisualLeft
        y: {
            const safeTop = Math.max(16, root.topSafeMargin);
            const minTop = root.showDate && root.datePosition === "above" ? safeTop + date.height + 12 : safeTop;
            const visualH = Math.max(24, root.clockLayout === "stacked" ? contentHeight : clockMetrics.tightBoundingRect.height);
            const targetTop = root.height * (root.clockY / 1000.0) - visualH / 2;
            const clampedTop = Math.max(minTop, Math.min(Math.max(minTop, root.height - visualH - 16), targetTop));
            if (root.clockLayout === "stacked")
                return clampedTop;
            return clampedTop - baselineOffset - clockMetrics.tightBoundingRect.y;
        }
        horizontalAlignment: root.textAlignmentFlag
        fontSizeMode: root.clockLayout === "stacked" ? Text.FixedSize : Text.HorizontalFit
        minimumPixelSize: 16
        lineHeight: root.clockLayout === "stacked" ? 0.84 : 1.0
        text: root.formattedTimeText
        textFormat: Text.PlainText
        color: root.effectiveClockColor
        opacity: root.clockOpacity
        font.family: root.clockStyle === "mono" ? "DejaVu Sans Mono" : clockFace.status === FontLoader.Ready ? clockFace.name : fallbackFace.status === FontLoader.Ready ? fallbackFace.name : "Sans Serif"
        font.pixelSize: root.clockPixelSize
        font.weight: root.clockWeight
        font.letterSpacing: root.clockTracking
        font.variableAxes: root.clockStyle === "android" && root.clockWeightOverride === 0 ? ({
                "wght": root.clockWeight,
                "ROND": 100,
                "wdth": 90,
                "opsz": 144
            }) : ({
                "wght": root.clockWeight
            })
        font.features: ({
                "tnum": 1
            })
        transform: Translate {
            x: root.depthShiftX * root.maxParallaxPx * 0.65
            y: root.depthShiftY * root.maxParallaxPx * 0.65
        }
        Accessible.role: Accessible.StaticText
        Accessible.name: root.timeText
    }
    Repeater {
        model: root.freeLayout && root.clockVisible ? (root.showDate ? 9 : 5) : 0
        delegate: Text {
            id: part
            required property int index
            objectName: "clockPart-" + index
            readonly property var position: root.partPosition(index)
            readonly property bool datePart: index >= 5
            property point dragPosition: Qt.point(position[0], position[1])
            text: root.partText[index]
            textFormat: Text.PlainText
            color: datePart ? root.effectiveDateColor : root.effectiveClockColor
            opacity: root.clockOpacity
            font.family: datePart ? date.font.family : clock.font.family
            font.weight: datePart ? date.font.weight : clock.font.weight
            font.features: datePart ? ({}) : clock.font.features
            font.variableAxes: datePart ? ({}) : clock.font.variableAxes
            font.pixelSize: Math.max(8, Math.round((datePart ? date.font.pixelSize : root.clockPixelSize) * position[2] / 100))
            x: Math.max(0, Math.min(root.width - width, root.width * (pointer.pressed ? dragPosition.x : position[0]) / 1000 - width / 2))
            y: Math.max(0, Math.min(root.height - height, root.height * (pointer.pressed ? dragPosition.y : position[1]) / 1000 - height / 2))
            activeFocusOnTab: root.editClockParts
            Accessible.role: Accessible.StaticText
            Accessible.name: text
            transform: Translate {
                x: root.depthShiftX * root.maxParallaxPx * 0.65
                y: root.depthShiftY * root.maxParallaxPx * 0.65
            }

            Keys.onPressed: event => {
                if (!root.editClockParts)
                    return;
                const horizontal = (event.key === Qt.Key_Right ? 1 : event.key === Qt.Key_Left ? -1 : 0);
                const vertical = (event.key === Qt.Key_Down ? 1 : event.key === Qt.Key_Up ? -1 : 0);
                if (horizontal === 0 && vertical === 0)
                    return;
                root.clockPartChanged(part.index, Math.max(0, Math.min(1000, position[0] + 10 * horizontal)),
                                      Math.max(0, Math.min(1000, position[1] + 10 * vertical)), position[2]);
                event.accepted = true;
            }
            Rectangle {
                parent: root
                z: 2
                x: part.x
                y: part.y
                width: part.width
                height: part.height
                radius: 6
                color: "transparent"
                border.color: root.accentColor
                visible: root.editClockParts && (pointer.containsMouse || part.activeFocus)
            }
            MouseArea {
                id: pointer
                anchors.fill: parent
                enabled: root.editClockParts
                hoverEnabled: enabled
                cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                property point pressPoint
                property point startPoint
                onPressed: mouse => {
                    part.forceActiveFocus(Qt.MouseFocusReason);
                    pressPoint = mapToItem(root, mouse.x, mouse.y);
                    startPoint = Qt.point((part.x + part.width / 2) * 1000 / root.width,
                                          (part.y + part.height / 2) * 1000 / root.height);
                    part.dragPosition = startPoint;
                }
                onPositionChanged: mouse => {
                    if (!pressed)
                        return;
                    const point = mapToItem(root, mouse.x, mouse.y);
                    part.dragPosition = Qt.point(
                        Math.max(0, Math.min(1000, startPoint.x + (point.x - pressPoint.x) * 1000 / root.width)),
                        Math.max(0, Math.min(1000, startPoint.y + (point.y - pressPoint.y) * 1000 / root.height)));
                }
                onReleased: {
                    const x = Math.round(part.dragPosition.x);
                    const y = Math.round(part.dragPosition.y);
                    if (part.dragPosition.x !== startPoint.x || part.dragPosition.y !== startPoint.y)
                        root.clockPartChanged(part.index, x, y, part.position[2]);
                }
                onWheel: wheel => {
                    if (wheel.angleDelta.y !== 0) {
                        const size = Math.max(40, Math.min(220, part.position[2] + (wheel.angleDelta.y > 0 ? 5 : -5)));
                        root.clockPartChanged(part.index, part.position[0], part.position[1], size);
                        wheel.accepted = true;
                    }
                }
            }
        }
    }
    Image {
        id: foreground
        objectName: "lockMountainForeground"
        anchors.fill: parent
        source: root.depthEnabled ? root.foregroundSource : ""
        sourceSize: Qt.size(width, height)
        fillMode: Image.PreserveAspectCrop
        visible: root.depthActive
        scale: root.parallaxOverscan
        transform: Translate {
            x: root.depthShiftX * root.maxParallaxPx
            y: root.depthShiftY * root.maxParallaxPx
        }
        // Same viewBox and crop as the background when static. Any parallax
        // uses a shared overscan bound so foreground edges never separate.
    }
    Rectangle {
        visible: root.clockVisible && root.clockLayout === "editorial" && root.showDate
        width: 3
        height: Math.max(14, date.height * 0.82)
        radius: 1.5
        color: root.accentColor
        opacity: 0.9
        x: root.clockAlign === "right" ? root.blockVisualLeft + root.blockVisualWidth + 6 : root.blockVisualLeft + (root.clockAlign === "center" ? (root.blockVisualWidth - Math.min(root.blockVisualWidth, date.contentWidth)) / 2 : 0) - 9
        y: date.y + (date.height - height) / 2
        transform: Translate {
            x: root.depthShiftX * root.maxParallaxPx * 0.65
            y: root.depthShiftY * root.maxParallaxPx * 0.65
        }
    }
    Text {
        id: date
        objectName: "lockLandscapeDate"
        visible: !root.freeLayout && root.clockVisible && root.showDate && String(root.dateText).length > 0
        x: clock.x
        width: clock.width
        y: {
            const gap = Math.max(8, Math.min(20, root.height * 0.015));
            if (root.datePosition === "below")
                return Math.min(Math.max(12, root.height - height - 16), root.clockInkBottom + gap);
            return Math.max(root.topSafeMargin, root.clockInkTop - height - gap);
        }
        text: root.dateText
        textFormat: Text.PlainText
        horizontalAlignment: root.textAlignmentFlag
        wrapMode: Text.WordWrap
        color: root.effectiveDateColor
        opacity: root.clockOpacity
        font.pixelSize: Math.min(24, Math.max(14, root.height * 0.025))
        font.weight: Font.Medium
        transform: Translate {
            x: root.depthShiftX * root.maxParallaxPx * 0.65
            y: root.depthShiftY * root.maxParallaxPx * 0.65
        }
    }
}
