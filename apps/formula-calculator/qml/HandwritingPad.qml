// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.15
import Owo.Formula 1.0

Item {
    id: root
    objectName: "handwritingPad"
    property var strokes: []
    property bool drawing: false
    property int revision: 0
    readonly property int strokeCount: strokes.length
    readonly property bool engineReady: CalcBridge.serverReady
    signal edited
    signal cleared
    signal captureError(string message)
    clip: true
    function reset() {
        debounce.stop();
        drawing = false;
        strokes = [];
        revision++;
        ink.requestPaint();
        edited();
        cleared();
    }
    function undo() {
        if (drawing || !strokes.length)
            return;
        strokes = strokes.slice(0, strokes.length - 1);
        revision++;
        ink.requestPaint();
        edited();
        if (strokes.length)
            debounce.restart();
        else {
            debounce.stop();
            cleared();
        }
    }
    function point(x, y) {
        return {
            x: Math.max(0, Math.min(1, x / width)),
            y: Math.max(0, Math.min(1, y / height))
        };
    }
    function begin(x, y) {
        debounce.stop();
        revision++;
        drawing = true;
        var next = strokes.slice(0);
        next.push([point(x, y)]);
        strokes = next;
        ink.requestPaint();
        edited();
    }
    function extend(x, y) {
        if (!drawing || !strokes.length)
            return;
        var stroke = strokes[strokes.length - 1];
        var next = point(x, y), previous = stroke[stroke.length - 1];
        if (Math.pow((next.x - previous.x) * width, 2) + Math.pow((next.y - previous.y) * height, 2) < 1.2)
            return;
        stroke.push(next);
        ink.requestPaint();
    }
    function finish() {
        if (!drawing)
            return;
        drawing = false;
        revision++;
        strokes = strokes.slice(0);
        ink.requestPaint();
        debounce.restart();
    }
    function recognize() {
        if (!enabled || !visible || drawing || !strokes.length)
            return;
        if (!engineReady) {
            captureError(Theme.t("OCR is not ready. Your strokes are kept.", "OCR 尚未就绪，笔迹已保留。"));
            return;
        }
        var capturedRevision = revision;
        var factor = Math.min(2, 1024 / Math.max(width, height));
        ink.grabToImage(function (image) {
            if (capturedRevision !== root.revision || root.drawing || !root.enabled)
                return;
            var path = CalcBridge.newCapturePath();
            if (!path.length || !image.saveToFile(path)) {
                root.captureError(Theme.t("Could not export handwriting.", "无法导出手写图片。"));
                return;
            }
            // Only the transparent ink layer is captured. The C++ bridge flattens
            // it onto pure white before sending it; the display grid never enters OCR.
            CalcBridge.recognizeImage(path);
        }, Qt.size(Math.max(1, Math.round(width * factor)), Math.max(1, Math.round(height * factor))));
    }
    onEngineReadyChanged: if (engineReady && enabled && strokes.length && !drawing)
        debounce.restart()
    onEnabledChanged: {
        if (!enabled)
            debounce.stop();
        else if (strokes.length && engineReady)
            debounce.restart();
    }
    onWidthChanged: {
        grid.requestPaint();
        ink.requestPaint();
    }
    onHeightChanged: {
        grid.requestPaint();
        ink.requestPaint();
    }
    Rectangle {
        anchors.fill: parent
        color: "white"
    }
    Canvas {
        id: grid
        anchors.fill: parent
        onPaint: {
            var ctx = getContext("2d");
            ctx.clearRect(0, 0, width, height);
            ctx.strokeStyle = "#eff3f6";
            ctx.lineWidth = 1;
            ctx.beginPath();
            for (var x = 0.5; x < width; x += 24) {
                ctx.moveTo(x, 0);
                ctx.lineTo(x, height);
            }
            for (var y = 0.5; y < height; y += 24) {
                ctx.moveTo(0, y);
                ctx.lineTo(width, y);
            }
            ctx.stroke();
        }
    }
    Canvas {
        id: ink
        objectName: "inkCanvas"
        anchors.fill: parent
        antialiasing: true
        renderTarget: Canvas.Image
        onPaint: {
            var ctx = getContext("2d");
            ctx.clearRect(0, 0, width, height);
            ctx.strokeStyle = "#111111";
            ctx.fillStyle = "#111111";
            ctx.lineWidth = 3.6;
            ctx.lineCap = "round";
            ctx.lineJoin = "round";
            for (var s = 0; s < root.strokes.length; ++s) {
                var points = root.strokes[s];
                if (!points.length)
                    continue;
                var first = points[0];
                ctx.beginPath();
                if (points.length === 1) {
                    ctx.arc(first.x * width, first.y * height, 1.8, 0, Math.PI * 2);
                    ctx.fill();
                    continue;
                }
                ctx.moveTo(first.x * width, first.y * height);
                for (var i = 1; i < points.length - 1; ++i) {
                    var p = points[i], next = points[i + 1];
                    ctx.quadraticCurveTo(p.x * width, p.y * height, (p.x + next.x) * width / 2, (p.y + next.y) * height / 2);
                }
                var last = points[points.length - 1];
                ctx.lineTo(last.x * width, last.y * height);
                ctx.stroke();
            }
        }
    }
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton
        preventStealing: true
        onPressed: function (mouse) {
            root.begin(mouse.x, mouse.y);
        }
        onPositionChanged: function (mouse) {
            root.extend(mouse.x, mouse.y);
        }
        onReleased: function (mouse) {
            root.extend(mouse.x, mouse.y);
            root.finish();
        }
        onCanceled: root.finish()
    }
    Text {
        visible: root.strokes.length === 0
        anchors.centerIn: parent
        text: Theme.t("Write a formula here\nMouse · trackpad · touch", "在这里写下公式\n支持鼠标、触摸板与单指书写")
        horizontalAlignment: Text.AlignHCenter
        lineHeight: 1.5
        font.pixelSize: 14
        color: "#8c9ba8"
    }
    Timer {
        id: debounce
        interval: 550
        onTriggered: root.recognize()
    }
}
