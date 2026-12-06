// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Owo.Visuals
import Owo.Controls

ApplicationWindow {
    id: root
    width: 1120
    height: morphScene.toString().length > 0 ? 1580 : textScale > 1 ? 1400 : 1160
    visible: true
    title: "owoDE · Basic controls gallery"
    color: Tokens.background
    property url morphScene
    property bool dark: false
    property bool english: false
    property bool reduceMotion: false
    property bool demoChecked: true
    property int actions: 0
    property bool demoBusy: false
    property real textScale: 1
    property int density: 1
    Binding {
        target: Tokens
        property: "textScale"
        value: root.textScale
    }
    Binding {
        target: Tokens
        property: "densityMode"
        value: root.density
    }
    Timer {
        id: busyReset
        interval: 1200
        onTriggered: root.demoBusy = false
    }
    property int seedIndex: 0
    property int schemeIndex: 1
    readonly property var currentPalette: AuditPalettes.cases[(seedIndex * AuditPalettes.schemes.length + schemeIndex) * 2 + (dark ? 1 : 0)].palette
    Binding {
        target: Tokens
        property: "wallpaperPalette"
        value: root.currentPalette
    }
    function tr(zh, en) {
        return english ? en : zh;
    }
    Binding {
        target: Tokens
        property: "darkMode"
        value: root.dark
    }
    Binding {
        target: Tokens
        property: "locale"
        value: root.english ? "en_US" : "zh_CN"
    }
    Binding {
        target: Tokens
        property: "reducedMotion"
        value: root.reduceMotion
    }
    component Caption: Label {
        font: Tokens.caption
        color: Tokens.textSecondary
        wrapMode: Text.Wrap
    }
    component Heading: Label {
        font: Tokens.title
        color: Tokens.textPrimary
    }
    ScrollView {
        anchors.fill: parent
        anchors.margins: 32
        contentWidth: availableWidth
        ColumnLayout {
            width: parent.width
            spacing: 24
            Label {
                text: root.tr("基础控件画廊", "Basic controls gallery")
                font: Tokens.headline
                color: Tokens.textPrimary
            }
            Caption {
                text: root.tr("同一组真实控件 · 独立验证", "One set of real controls · isolated validation")
            }
            Flow {
                Layout.fillWidth: true
                spacing: 12
                OwoButton {
                    text: root.tr("切换深浅", "Light / dark")
                    onClicked: root.dark = !root.dark
                }
                OwoButton {
                    text: root.english ? "中文" : "English"
                    onClicked: root.english = !root.english
                }
                OwoButton {
                    text: root.tr("减少动效", "Reduced motion") + (root.reduceMotion ? " ✓" : "")
                    onClicked: root.reduceMotion = !root.reduceMotion
                }
                OwoSelect {
                    width: 140
                    model: ["100%", "125%", "150%"]
                    currentIndex: [1, 1.25, 1.5].indexOf(root.textScale)
                    onActivated: root.textScale = [1, 1.25, 1.5][currentIndex]
                }
                OwoSelect {
                    width: 150
                    model: root.english ? ["Comfortable", "Balanced", "Dense"] : ["舒适", "均衡", "紧凑"]
                    currentIndex: root.density
                    onActivated: root.density = currentIndex
                }
            }
            RowLayout {
                spacing: 12
                OwoSelect {
                    objectName: "galleryPaletteSeed"
                    Accessible.name: root.tr("主题种子", "Theme seed")
                    Layout.preferredWidth: 240
                    model: root.english ? ["Snow", "Rose", "Forest", "Warm"] : ["雪山", "玫瑰", "森林", "暖阳"]
                    onActivated: root.seedIndex = currentIndex
                }
                OwoSelect {
                    objectName: "galleryPaletteScheme"
                    Accessible.name: root.tr("主题方案", "Theme scheme")
                    Layout.preferredWidth: 240
                    model: AuditPalettes.schemes
                    currentIndex: root.schemeIndex
                    onActivated: root.schemeIndex = currentIndex
                }
            }
            Loader {
                objectName: "galleryMorphLoader"
                Layout.fillWidth: true
                active: root.morphScene.toString().length > 0
                source: root.morphScene
                Layout.preferredHeight: item ? item.implicitHeight : 0
            }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: buttons.implicitHeight + 40
                radius: 28
                color: Tokens.surfaceContainer
                ColumnLayout {
                    id: buttons
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: 16
                    Heading {
                        text: root.tr("按钮", "Buttons")
                    }
                    Caption {
                        text: "Dux DButton · MIT · 7904baf · filled / tonal / outlined / text"
                    }
                    Flow {
                        Layout.fillWidth: true
                        spacing: 12
                        Repeater {
                            model: ["filled", "tonal", "outlined", "text"]
                            OwoButton {
                                required property string modelData
                                variant: modelData
                                objectName: "galleryButton_" + modelData
                                text: modelData
                                iconName: "add"
                                onClicked: root.actions++
                            }
                        }
                        OwoElevatedButton {
                            objectName: "galleryElevated"
                            text: "Elevated"
                            onClicked: root.actions++
                        }
                    }
                    Caption {
                        text: "Elevated: same Dux DButton + Qt 6.8 public MultiEffect"
                    }
                    Flow {
                        Layout.fillWidth: true
                        spacing: 12
                        OwoButton {
                            objectName: "galleryDisabledButton"
                            text: root.tr("不可用", "Disabled")
                            enabled: false
                            emphasized: true
                        }
                        OwoButton {
                            text: root.demoBusy ? root.tr("等待中", "Working") : root.tr("忙碌示例", "Busy sample")
                            busy: root.demoBusy
                            enabled: !root.demoBusy
                            onClicked: {
                                root.demoBusy = true;
                                busyReset.restart();
                            }
                        }
                        OwoButton {
                            text: root.tr("键盘焦点", "Keyboard focus")
                            variant: "outlined"
                            Component.onCompleted: forceActiveFocus(Qt.TabFocusReason)
                            onClicked: root.actions++
                        }
                    }
                    Caption {
                        text: root.tr("操作次数：", "Actions: ") + root.actions
                    }
                }
            }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: switches.implicitHeight + 40
                radius: 28
                color: Tokens.surfaceContainer
                ColumnLayout {
                    id: switches
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: 16
                    Heading {
                        text: root.tr("开关", "Switches")
                    }
                    Caption {
                        text: "Dux DToggle · controlled toggled(bool) request → backend binding"
                    }
                    OwoSwitch {
                        Layout.fillWidth: true
                        objectName: "gallerySwitch"
                        text: root.tr("启用示例", "Enable sample")
                        description: root.tr("弹簧滑块、勾选图标与键盘焦点", "Spring thumb, check icon and keyboard focus")
                        checked: root.demoChecked
                        onToggled: checked => root.demoChecked = checked
                    }
                    OwoSwitch {
                        Layout.fillWidth: true
                        text: root.tr("不可用", "Disabled")
                        checked: true
                        enabled: false
                    }
                }
            }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: selects.implicitHeight + 40
                radius: 28
                color: Tokens.surfaceContainer
                ColumnLayout {
                    id: selects
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: 16
                    Heading {
                        text: root.tr("选择菜单", "Select menus")
                    }
                    Caption {
                        text: "Qt 6.8 Material ComboBox · Dux container skin · native keyboard / popup"
                    }
                    RowLayout {
                        spacing: 16
                        OwoSelect {
                            Layout.preferredWidth: 280
                            objectName: "gallerySelect"
                            Accessible.name: root.tr("配色方案示例", "Palette sample")
                            model: root.english ? ["Follow wallpaper", "Tonal spot", "Expressive"] : ["跟随壁纸", "柔和色调", "富于表现"]
                            currentIndex: 0
                        }
                        OwoSelect {
                            Layout.preferredWidth: 220
                            model: root.english ? ["Disabled"] : ["不可用"]
                            enabled: false
                        }
                    }
                }
            }
            Caption {
                Layout.fillWidth: true
                text: root.tr("Ribbon、Dock、Temporal Capsule 与 Temporal Landscape 沿用 owoDE 的场景设计。", "Ribbon, Dock, Temporal Capsule and Temporal Landscape keep owoDE scene composition.")
            }
        }
    }
}
