// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Owo.Visuals

Control {
    id: root
    property var model: []
    property var icons: []
    property int currentIndex: 0
    property bool illustrated: false
    readonly property int count: model.length
    signal activated(int index)
    implicitHeight: illustrated ? 100 : 52
    implicitWidth: 300
    activeFocusOnTab: true
    Accessible.role: Accessible.Grouping
    function choose(index: int): void {
        if (index >= 0 && index < count) {
            activated(index);
        }
    }
    Keys.onLeftPressed: choose((currentIndex + count - 1) % count)
    Keys.onRightPressed: choose((currentIndex + 1) % count)
    Keys.onPressed: event => {
        if (event.key === Qt.Key_Home) {
            choose(0);
            event.accepted = true;
        } else if (event.key === Qt.Key_End) {
            choose(count - 1);
            event.accepted = true;
        }
    }
    contentItem: RowLayout {
        spacing: 4
        Repeater {
            model: root.model
            delegate: AbstractButton {
                id: choice
                required property string modelData
                required property int index
                readonly property bool selected: root.currentIndex === index
                objectName: root.objectName + "-" + index
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.fillHeight: true
                text: modelData
                hoverEnabled: true
                focusPolicy: Qt.NoFocus
                Accessible.role: Accessible.RadioButton
                Accessible.name: text
                Accessible.checked: selected
                onClicked: {
                    root.forceActiveFocus(Qt.MouseFocusReason);
                    root.choose(index);
                }
                background: Rectangle {
                    radius: choice.down ? 12 : choice.selected ? 26 : 16
                    color: choice.selected ? Tokens.primary : Tokens.surfaceContainerHigh
                    border.width: root.visualFocus && choice.selected ? 2 : 0
                    border.color: Tokens.textPrimary
                    Behavior on radius {
                        NumberAnimation {
                            duration: Tokens.springSpatialMicro.duration
                            easing.type: Easing.OutCubic
                        }
                    }
                    Behavior on color {
                        ColorAnimation {
                            duration: Tokens.springEffectsFast.duration
                        }
                    }
                    Rectangle {
                        anchors.fill: parent
                        radius: parent.radius
                        color: choice.selected ? Tokens.textOnPrimary : Tokens.primary
                        opacity: choice.down ? 0.12 : choice.hovered ? 0.08 : 0
                    }
                }
                contentItem: ColumnLayout {
                    spacing: 6
                    Item {
                        visible: root.illustrated
                        Layout.fillHeight: true
                    }
                    Item {
                        visible: root.illustrated
                        Layout.alignment: Qt.AlignHCenter
                        implicitWidth: 42
                        implicitHeight: 26
                        Rectangle {
                            anchors.fill: parent
                            radius: 7
                            color: choice.selected ? Tokens.textOnPrimary : Tokens.primary
                            opacity: 0.9
                        }
                        Rectangle {
                            x: 4
                            y: 4
                            width: 10
                            height: 18
                            radius: 3
                            color: choice.selected ? Tokens.primary : Tokens.surfaceContainerHigh
                        }
                        Rectangle {
                            x: 18
                            y: 5
                            width: 19
                            height: 7
                            radius: 3
                            color: choice.selected ? Tokens.primary : Tokens.surfaceContainerHigh
                            opacity: choice.index === 1 ? 0.4 : 1
                        }
                        Rectangle {
                            x: 18
                            y: 16
                            width: 13
                            height: 4
                            radius: 2
                            color: choice.selected ? Tokens.primary : Tokens.surfaceContainerHigh
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        Layout.leftMargin: 8
                        Layout.rightMargin: 8
                        text: choice.selected && !root.illustrated ? "✓  " + choice.text : choice.text
                        font: Tokens.label
                        color: choice.selected ? Tokens.textOnPrimary : Tokens.textPrimary
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                    }
                    Item {
                        visible: root.illustrated
                        Layout.fillHeight: true
                    }
                }
            }
        }
    }
}
