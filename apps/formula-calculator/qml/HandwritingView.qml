// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import Owo.Formula 1.0

Item {
    id: root
    property string exact: ""
    property string approximate: ""
    property string pretty: ""
    property string error: ""
    function clearResult() {
        exact = "";
        approximate = "";
        pretty = "";
        error = "";
    }
    function edited() {
        CalcBridge.invalidatePending();
        error = "";
        editDelay.restart();
    }
    function insertTemplate(kind) {
        var start = formula.selectionStart, end = formula.selectionEnd;
        if (!formula.selectedText.length)
            start = end = formula.cursorPosition;
        var selected = formula.selectedText, text = "", cursor = 0;
        if (kind === "fraction") {
            text = "\\frac{" + selected + "}{}";
            cursor = selected.length ? text.length - 1 : 6;
        } else if (kind === "sqrt") {
            text = "\\sqrt{" + selected + "}";
            cursor = selected.length ? text.length : 6;
        } else if (kind === "square") {
            text = selected + "^{2}";
            cursor = text.length;
        } else if (kind === "pi") {
            text = "\\pi ";
            cursor = text.length;
        } else if (kind === "integral") {
            text = "\\int_0^1 " + (selected.length ? selected : "x") + "\\,dx";
            cursor = 9;
        } else {
            text = "(" + selected + ")";
            cursor = selected.length ? text.length : 1;
        }
        formula.remove(start, end);
        formula.insert(start, text);
        formula.cursorPosition = start + cursor;
        formula.forceActiveFocus();
        edited();
    }
    onEnabledChanged: if (!enabled)
        editDelay.stop()
    Connections {
        target: CalcBridge
        function onCalculationFinished(ok, latex, exact, approx, message) {
            if (latex.length)
                formula.text = latex;
            root.exact = ok ? exact : "";
            root.approximate = ok ? approx : "";
            root.pretty = ok ? CalcBridge.exactDisplay : "";
            root.error = ok ? "" : message;
        }
    }
    ColumnLayout {
        anchors.fill: parent
        spacing: 12
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 126
            radius: 16
            color: Theme.surface
            border.color: Theme.outline
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 6
                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: Theme.t("Exact result", "精确结果")
                        font.pixelSize: 12
                        color: Theme.secondary
                        Layout.fillWidth: true
                    }
                    BusyIndicator {
                        implicitWidth: 20
                        implicitHeight: 20
                        running: CalcBridge.busy
                        visible: running
                    }
                    CalcButton {
                        implicitHeight: 28
                        implicitWidth: 64
                        padding: 3
                        objectName: "copyFormula"
                        text: Theme.t("Copy", "复制")
                        enabled: root.exact.length > 0
                        Accessible.name: Theme.t("Copy exact LaTeX result", "复制精确结果 LaTeX")
                        onClicked: CalcBridge.copyText(root.exact)
                    }
                }
                Flickable {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    contentWidth: resultText.paintedWidth
                    contentHeight: resultText.paintedHeight
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    Text {
                        id: resultText
                        objectName: "formulaResult"
                        text: root.pretty.length ? root.pretty : "—"
                        textFormat: Text.PlainText
                        font.family: "monospace"
                        font.pixelSize: 23
                        color: root.pretty.length ? Theme.text : Theme.secondary
                    }
                    ScrollBar.horizontal: ScrollBar {}
                }
                Label {
                    Layout.fillWidth: true
                    text: root.approximate.length ? "≈ " + root.approximate : Theme.t("Symbolic / offline", "符号计算 · 完全离线")
                    textFormat: Text.PlainText
                    color: Theme.secondary
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 6
            RowLayout {
                Layout.fillWidth: true
                Label {
                    text: Theme.t("Editable formula", "公式 · 可直接修改")
                    color: Theme.secondary
                    font.pixelSize: 12
                    Layout.fillWidth: true
                }
                Label {
                    visible: CalcBridge.lastOcrMs >= 0
                    text: "OCR " + Math.round(CalcBridge.lastOcrMs) + " ms"
                    font.pixelSize: 11
                    color: Theme.secondary
                }
            }
            TextField {
                id: formula
                objectName: "latexInput"
                Layout.fillWidth: true
                implicitHeight: 44
                font.family: "monospace"
                font.pixelSize: 15
                maximumLength: 2048
                selectByMouse: true
                placeholderText: "\\frac{1}{2} + \\sqrt{9}"
                placeholderTextColor: Theme.secondary
                color: Theme.text
                leftPadding: 12
                rightPadding: 12
                Accessible.name: Theme.t("Edit recognized LaTeX", "编辑识别后的 LaTeX 公式")
                onTextEdited: root.edited()
                onAccepted: {
                    editDelay.stop();
                    if (text.trim().length)
                        CalcBridge.evaluateLatex(text);
                }
                background: Rectangle {
                    radius: 12
                    color: Theme.surface
                    border.width: formula.activeFocus ? 2 : 1
                    border.color: formula.activeFocus ? Theme.primary : Theme.outline
                }
            }
            Flickable {
                Layout.fillWidth: true
                implicitHeight: 38
                contentWidth: symbols.width
                contentHeight: height
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                Row {
                    id: symbols
                    spacing: 6
                    Repeater {
                        model: [
                            {
                                kind: "fraction",
                                label: Theme.t("Fraction", "分数")
                            },
                            {
                                kind: "sqrt",
                                label: Theme.t("Root", "根号")
                            },
                            {
                                kind: "square",
                                label: Theme.t("Square", "平方")
                            },
                            {
                                kind: "pi",
                                label: "π"
                            },
                            {
                                kind: "integral",
                                label: Theme.t("Integral", "积分")
                            },
                            {
                                kind: "brackets",
                                label: "( )"
                            }
                        ]
                        delegate: CalcButton {
                            required property var modelData
                            height: 34
                            implicitHeight: 34
                            text: modelData.label
                            tonal: true
                            font.pixelSize: 12
                            onClicked: root.insertTemplate(modelData.kind)
                        }
                    }
                }
            }
        }
        Label {
            Layout.fillWidth: true
            visible: root.error.length > 0
            text: root.error
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
            maximumLineCount: 3
            color: Theme.error
            font.pixelSize: 12
            Accessible.role: Accessible.AlertMessage
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 140
            radius: 16
            color: "white"
            border.color: Theme.outline
            clip: true
            HandwritingPad {
                id: pad
                anchors.fill: parent
                anchors.margins: 10
                onEdited: {
                    editDelay.stop();
                    CalcBridge.invalidatePending();
                    root.error = "";
                }
                onCleared: {
                    editDelay.stop();
                    formula.clear();
                    root.clearResult();
                }
                onCaptureError: function (message) {
                    root.error = message;
                }
            }
            Row {
                anchors.top: parent.top
                anchors.right: parent.right
                anchors.margins: 10
                spacing: 6
                CalcButton {
                    objectName: "undoStroke"
                    text: "↶"
                    implicitWidth: 64
                    height: 34
                    padding: 4
                    enabled: pad.strokeCount > 0 && !pad.drawing
                    Accessible.name: Theme.t("Undo one stroke", "撤销一笔")
                    onClicked: pad.undo()
                }
                CalcButton {
                    objectName: "clearStrokes"
                    text: Theme.t("Clear", "清空")
                    height: 34
                    padding: 4
                    font.pixelSize: 12
                    enabled: !pad.drawing
                    Accessible.name: Theme.t("Clear handwriting and start again", "清空手写并重新开始")
                    onClicked: pad.reset()
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Label {
                Layout.fillWidth: true
                text: CalcBridge.serverReady ? Theme.t("Pause to recognize · strokes stay", "停笔自动识别 · 识别后保留笔迹") : Theme.t("Manual formulas work without OCR", "可先手动输入公式计算")
                color: Theme.secondary
                font.pixelSize: 11
                elide: Text.ElideRight
            }
            CalcButton {
                text: Theme.t("Calculate", "计算")
                emphasis: true
                implicitHeight: 34
                font.pixelSize: 12
                enabled: CalcBridge.evaluationReady && formula.text.trim().length > 0
                onClicked: {
                    editDelay.stop();
                    CalcBridge.evaluateLatex(formula.text);
                }
            }
        }
        Rectangle {
            visible: CalcBridge.backendError.length > 0
            Layout.fillWidth: true
            implicitHeight: backendRow.implicitHeight + 16
            radius: 12
            color: Theme.container
            RowLayout {
                id: backendRow
                anchors.fill: parent
                anchors.margins: 8
                Label {
                    Layout.fillWidth: true
                    text: CalcBridge.backendError
                    textFormat: Text.PlainText
                    wrapMode: Text.WordWrap
                    maximumLineCount: 3
                    elide: Text.ElideRight
                    font.pixelSize: 11
                    color: Theme.secondary
                }
                CalcButton {
                    text: Theme.t("Retry", "重试")
                    implicitHeight: 32
                    font.pixelSize: 12
                    onClicked: CalcBridge.restartBackend()
                }
            }
        }
    }
    Timer {
        id: editDelay
        interval: 400
        onTriggered: {
            if (formula.text.trim().length)
                CalcBridge.evaluateLatex(formula.text);
            else {
                CalcBridge.invalidatePending();
                root.clearResult();
            }
        }
    }
}
