// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import Owo.Formula 1.0

ApplicationWindow {
    id: root
    width: 420
    height: 700
    minimumWidth: 360
    minimumHeight: 620
    visible: true
    color: Theme.background
    title: Theme.t("Calculator · owoDE", "计算器 · owoDE")
    font.pixelSize: 14
    palette.window: Theme.surface
    palette.windowText: Theme.text
    palette.text: Theme.text
    palette.base: Theme.surface
    palette.button: Theme.container
    palette.buttonText: Theme.text
    palette.highlight: Theme.primary
    palette.highlightedText: Theme.onPrimary
    property int mode: initialHandwriting ? 1 : 0
    onModeChanged: {
        CalcBridge.invalidatePending();
        if (mode === 0)
            standard.focusInput();
    }
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 14
        RowLayout {
            Layout.fillWidth: true
            Label {
                text: Theme.t("Calculator", "计算器")
                font.pixelSize: 23
                font.weight: Font.DemiBold
                color: Theme.text
                Layout.fillWidth: true
            }
            Rectangle {
                id: engineDot
                width: 8
                height: 8
                radius: 4
                color: CalcBridge.serverReady ? "#3f9b69" : CalcBridge.backendError.length ? Theme.error : "#e4a149"
                SequentialAnimation on opacity {
                    running: !CalcBridge.serverReady && !CalcBridge.backendError.length
                    loops: Animation.Infinite
                    NumberAnimation {
                        to: 0.3
                        duration: 700
                    }
                    NumberAnimation {
                        to: 1
                        duration: 700
                    }
                    onRunningChanged: if (!running)
                        engineDot.opacity = 1
                }
            }
            Label {
                text: CalcBridge.serverReady ? Theme.t("OCR ready", "OCR 就绪") : CalcBridge.backendError.length ? Theme.t("OCR unavailable", "OCR 未就绪") : Theme.t("Loading OCR", "正在加载 OCR")
                color: Theme.secondary
                font.pixelSize: 12
            }
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 48
            radius: 24
            color: Theme.container
            Rectangle {
                width: (parent.width - 8) / 2
                height: parent.height - 8
                y: 4
                x: 4 + root.mode * width
                radius: 20
                color: Theme.surface
                Behavior on x {
                    NumberAnimation {
                        duration: 200
                        easing.type: Easing.OutCubic
                    }
                }
            }
            RowLayout {
                anchors.fill: parent
                anchors.margins: 4
                spacing: 0
                Repeater {
                    model: [Theme.t("Standard", "标准计算"), Theme.t("Handwriting / formula", "手写 / 公式")]
                    delegate: Button {
                        id: segment
                        required property string modelData
                        required property int index
                        objectName: "mode-" + index
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        text: modelData
                        Accessible.checked: root.mode === index
                        onClicked: root.mode = index
                        contentItem: Text {
                            text: segment.text
                            color: root.mode === segment.index ? Theme.primary : Theme.secondary
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            font.pixelSize: 14
                            font.weight: root.mode === segment.index ? Font.DemiBold : Font.Normal
                        }
                        background: Rectangle {
                            color: "transparent"
                            radius: 20
                            border.width: segment.visualFocus ? 2 : 0
                            border.color: Theme.primary
                        }
                    }
                }
            }
        }
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            StandardCalcView {
                id: standard
                width: parent.width
                height: parent.height
                x: root.mode === 0 ? 0 : -24
                opacity: root.mode === 0 ? 1 : 0
                visible: opacity > 0
                enabled: root.mode === 0
                Behavior on opacity {
                    NumberAnimation {
                        duration: 170
                    }
                }
                Behavior on x {
                    NumberAnimation {
                        duration: 170
                        easing.type: Easing.OutCubic
                    }
                }
            }
            HandwritingView {
                width: parent.width
                height: parent.height
                x: root.mode === 1 ? 0 : 24
                opacity: root.mode === 1 ? 1 : 0
                visible: opacity > 0
                enabled: root.mode === 1
                Behavior on opacity {
                    NumberAnimation {
                        duration: 170
                    }
                }
                Behavior on x {
                    NumberAnimation {
                        duration: 170
                        easing.type: Easing.OutCubic
                    }
                }
            }
        }
    }
}
