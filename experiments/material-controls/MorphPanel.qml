// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Owo.Visuals
import Owo.Controls
import Owo.Vendor.Dux.Common as Dux
import M3Shapes

ColumnLayout {
    id: root
    spacing: 16
    property bool atEnd: false
    readonly property real progress: Math.max(0, Math.min(1, motion.value))
    readonly property bool settled: motion.settled
    readonly property bool rendererSupported: GraphicsInfo.api !== GraphicsInfo.Software
    readonly property var samples: [circleFlower, rectangleCircle, flowerHeart]
    function goToEnd(value) {
        atEnd = value;
        motion.retarget(value ? 1 : 0);
    }
    function reset() {
        atEnd = false;
        motion.snapTo(0);
    }
    Dux.SpringMotion {
        id: motion
        stiffness: 220
        damping: 23
        positionEpsilon: 0.001
        velocityEpsilon: 0.001
    }
    Label {
        Layout.fillWidth: true
        text: "M3Shapes 1.0.0 · Apache-2.0 · 8a6fe89 · manual morphProgress + Dux SpringMotion"
        font: Tokens.caption
        color: Tokens.textSecondary
        wrapMode: Text.Wrap
    }
    Label {
        Layout.fillWidth: true
        visible: !root.rendererSupported
        text: Tokens.cjk ? "此上游 Shader 不支持 Qt Quick 软件后端；形变实验在 OpenGL 下运行。" : "This upstream shader does not support the Qt Quick software backend. Run the morph lab with OpenGL."
        color: Tokens.textPrimary
        font: Tokens.body
        wrapMode: Text.Wrap
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: 24
        visible: root.rendererSupported
        ColumnLayout {
            Layout.fillWidth: true
            Item {
                Layout.fillWidth: true
                implicitHeight: 190
                MaterialShape {
                    id: circleFlower
                    objectName: "morphCircleFlower"
                    anchors.centerIn: parent
                    width: 168
                    height: 168
                    fromShape: MaterialShape.Circle
                    toShape: MaterialShape.Flower
                    morphProgress: root.progress
                    color: Tokens.primary
                    Accessible.ignored: true
                }
            }
            Label {
                text: "Circle ↔ Flower"
                font: Tokens.label
                color: Tokens.textPrimary
                Layout.alignment: Qt.AlignHCenter
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Item {
                Layout.fillWidth: true
                implicitHeight: 190
                MaterialShape {
                    id: rectangleCircle
                    objectName: "morphRectangleCircle"
                    anchors.centerIn: parent
                    width: 168
                    height: 168
                    customFromShape: rectangle(1, 0.75, 0.14).normalized()
                    toShape: MaterialShape.Circle
                    morphProgress: root.progress
                    color: Tokens.secondary
                    Accessible.ignored: true
                }
            }
            Label {
                text: "Rounded rectangle ↔ Circle"
                font: Tokens.label
                color: Tokens.textPrimary
                Layout.alignment: Qt.AlignHCenter
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Item {
                Layout.fillWidth: true
                implicitHeight: 190
                MaterialShape {
                    id: flowerHeart
                    objectName: "morphFlowerHeart"
                    anchors.centerIn: parent
                    width: 168
                    height: 168
                    fromShape: MaterialShape.Flower
                    toShape: MaterialShape.Heart
                    morphProgress: root.progress
                    color: Tokens.tertiary
                    Accessible.ignored: true
                }
            }
            Label {
                text: "Flower ↔ Heart"
                font: Tokens.label
                color: Tokens.textPrimary
                Layout.alignment: Qt.AlignHCenter
            }
        }
    }
    RowLayout {
        spacing: 12
        OwoButton {
            objectName: "morphToggle"
            text: Tokens.cjk ? "切换 / 中断 / 反向" : "Toggle / interrupt / reverse"
            emphasized: true
            enabled: root.rendererSupported
            onClicked: root.goToEnd(!root.atEnd)
        }
        Label {
            text: (root.settled ? "Settled · " : "Moving · ") + root.progress.toFixed(3)
            font: Tokens.caption
            color: Tokens.textSecondary
        }
    }
}
