// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window

ApplicationWindow {
    id: root
    required property var windowColors
    property bool chinese: false
    property bool floating: true
    property bool reducedMotion: false
    readonly property bool maximized: visibility === Window.Maximized
    flags: Qt.Window | Qt.FramelessWindowHint
    color: "transparent"
    function toggleMaximized(): void {
        if (maximized)
            showNormal();
        else
            showMaximized();
    }
    background: Rectangle {
        color: root.windowColors.background
        radius: root.floating && !root.maximized ? 24 : 0
        border.width: root.active ? 2 : 1
        border.color: root.active ? root.windowColors.primary : root.windowColors.outline
    }
    header: Item {
        id: titleBar
        objectName: "appTitleBar"
        height: visible ? 52 : 0
        visible: root.floating && root.visibility !== Window.FullScreen
        Rectangle {
            anchors.fill: parent
            anchors.margins: 6
            radius: 20
            color: root.windowColors.surfaceContainer
        }
        MouseArea {
            anchors.left: parent.left
            anchors.right: controls.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            onPressed: root.startSystemMove()
            onDoubleClicked: root.toggleMaximized()
        }
        Label {
            anchors.left: parent.left
            anchors.leftMargin: 22
            anchors.right: controls.left
            anchors.verticalCenter: parent.verticalCenter
            text: root.title
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: root.windowColors.textPrimary
            font.pixelSize: 14
            font.weight: Font.DemiBold
        }
        Row {
            id: controls
            objectName: "appWindowControls"
            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            spacing: 4
            Repeater {
                model: ["minimize", "maximize", "close"]
                delegate: ToolButton {
                    id: button
                    required property string modelData
                    objectName: "window-" + modelData
                    width: 40
                    height: 34
                    hoverEnabled: true
                    Accessible.name: modelData === "minimize" ? (root.chinese ? "最小化" : "Minimize") : modelData === "maximize" ? (root.maximized ? (root.chinese ? "还原" : "Restore") : (root.chinese ? "最大化" : "Maximize")) : (root.chinese ? "关闭" : "Close")
                    onClicked: {
                        if (modelData === "minimize")
                            root.showMinimized();
                        else if (modelData === "maximize")
                            root.toggleMaximized();
                        else
                            root.close();
                    }
                    background: Rectangle {
                        radius: button.down ? 10 : button.hovered ? 16 : 12
                        color: button.down ? root.windowColors.primary : button.hovered ? root.windowColors.primaryContainer : "transparent"
                        Behavior on radius {
                            NumberAnimation {
                                duration: root.reducedMotion ? 0 : 180
                                easing.type: Easing.OutCubic
                            }
                        }
                        Behavior on color {
                            ColorAnimation {
                                duration: root.reducedMotion ? 0 : 120
                            }
                        }
                        border.width: button.visualFocus ? 2 : 0
                        border.color: root.windowColors.primary
                    }
                    contentItem: Item {
                        readonly property color ink: button.down ? root.windowColors.onPrimary : root.windowColors.textPrimary
                        Rectangle {
                            visible: button.modelData === "minimize"
                            width: 14
                            height: 2
                            radius: 1
                            color: parent.ink
                            anchors.centerIn: parent
                        }
                        Rectangle {
                            visible: button.modelData === "maximize"
                            width: 13
                            height: 11
                            radius: 2
                            color: "transparent"
                            border.width: 1.6
                            border.color: parent.ink
                            anchors.centerIn: parent
                        }
                        Rectangle {
                            visible: button.modelData === "maximize" && root.maximized
                            width: 10
                            height: 2
                            color: parent.ink
                            x: parent.width / 2 - 4
                            y: parent.height / 2 - 8
                        }
                        Rectangle {
                            visible: button.modelData === "close"
                            width: 16
                            height: 2
                            radius: 1
                            rotation: 45
                            color: parent.ink
                            anchors.centerIn: parent
                        }
                        Rectangle {
                            visible: button.modelData === "close"
                            width: 16
                            height: 2
                            radius: 1
                            rotation: -45
                            color: parent.ink
                            anchors.centerIn: parent
                        }
                    }
                }
            }
        }
    }
    Item {
        parent: root.contentItem
        x: 0
        y: -titleBar.height
        width: root.width
        height: root.height
        z: 10000
        visible: root.floating && !root.maximized && root.visibility !== Window.FullScreen
        Repeater {
            model: [Qt.TopEdge | Qt.LeftEdge, Qt.TopEdge, Qt.TopEdge | Qt.RightEdge, Qt.LeftEdge, Qt.RightEdge, Qt.BottomEdge | Qt.LeftEdge, Qt.BottomEdge, Qt.BottomEdge | Qt.RightEdge]
            delegate: MouseArea {
                required property int modelData
                readonly property bool edgeLeft: (modelData & Qt.LeftEdge) !== 0
                readonly property bool edgeRight: (modelData & Qt.RightEdge) !== 0
                readonly property bool edgeTop: (modelData & Qt.TopEdge) !== 0
                readonly property bool edgeBottom: (modelData & Qt.BottomEdge) !== 0
                width: edgeLeft || edgeRight ? 6 : parent.width - 12
                height: edgeTop || edgeBottom ? 6 : parent.height - 12
                x: edgeLeft ? 0 : edgeRight ? parent.width - 6 : 6
                y: edgeTop ? 0 : edgeBottom ? parent.height - 6 : 6
                cursorShape: (edgeLeft && edgeTop) || (edgeRight && edgeBottom) ? Qt.SizeFDiagCursor : (edgeRight && edgeTop) || (edgeLeft && edgeBottom) ? Qt.SizeBDiagCursor : edgeLeft || edgeRight ? Qt.SizeHorCursor : Qt.SizeVerCursor
                onPressed: event => event.accepted = root.startSystemResize(modelData)
            }
        }
    }
}
