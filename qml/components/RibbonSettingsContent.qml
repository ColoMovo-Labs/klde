// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import Owo.Visuals
import Owo.Controls
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

ColumnLayout {
    id: root
    property string selectedId: "cpu"
    readonly property var selectedModule: Shell.ribbon.modules.find(m => m.id === root.selectedId) || ({})
    readonly property var leftModules: Shell.ribbon.modules.filter(m => m.section === 0 && m.id !== "time")
    readonly property var rightModules: Shell.ribbon.modules.filter(m => m.section === 2 && m.id !== "time")
    function sectionGroups(sectionId: int): var {
        const result = [];
        for (const m of Shell.ribbon.modules) {
            if (m.section === sectionId && m.id !== "time" && result.indexOf(m.group) < 0)
                result.push(m.group);
        }
        return result;
    }
    spacing: Tokens.space16

    SettingsSection {
        title: I18n.t("lab.ribbon.blueprint")
        subtitle: I18n.t("lab.ribbon.blueprint.hint")

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: Math.max(Tokens.controlHeight + Tokens.space16, previewRow.implicitHeight + Tokens.space12)
            radius: Tokens.radiusL
            color: Tokens.surfaceElevated
            border.width: Tokens.space1
            border.color: Qt.rgba(Tokens.outline.r, Tokens.outline.g, Tokens.outline.b, Tokens.outlineOpacity)
            RowLayout {
                id: previewRow
                anchors.fill: parent
                anchors.margins: Tokens.space6
                spacing: Tokens.space6
                Flow {
                    Layout.fillWidth: true
                    spacing: 4
                    Repeater {
                        model: root.leftModules.filter(m => m.enabled)
                        delegate: OwoButton {
                            id: leftChip
                            required property var modelData
                            minimumWidth: 0
                            horizontalPadding: Tokens.space8
                            implicitHeight: Math.round(28 * Tokens.densityScale)
                            emphasized: root.selectedId === modelData.id
                            text: I18n.t(modelData.titleId)
                            onClicked: root.selectedId = leftChip.modelData.id
                        }
                    }
                }
                Rectangle {
                    implicitWidth: centerChipLabel.implicitWidth + Tokens.space16
                    implicitHeight: Math.round(28 * Tokens.densityScale)
                    radius: height / 2
                    color: Tokens.primaryContainer
                    Label {
                        id: centerChipLabel
                        anchors.centerIn: parent
                        text: Shell.time.reading.timeText || "12:00"
                        font: Tokens.caption
                        color: Tokens.primary
                    }
                }
                Flow {
                    Layout.fillWidth: true
                    layoutDirection: Qt.RightToLeft
                    spacing: 4
                    Repeater {
                        model: root.rightModules.filter(m => m.enabled).slice().reverse()
                        delegate: OwoButton {
                            id: rightChip
                            required property var modelData
                            minimumWidth: 0
                            horizontalPadding: Tokens.space8
                            implicitHeight: Math.round(28 * Tokens.densityScale)
                            emphasized: root.selectedId === modelData.id
                            text: I18n.t(modelData.titleId)
                            onClicked: root.selectedId = rightChip.modelData.id
                        }
                    }
                }
            }
        }

        // Contextual inspector bar for the selected blueprint item
        Flow {
            visible: Boolean(root.selectedModule.id)
            Layout.fillWidth: true
            spacing: Tokens.space6
            OwoButton {
                iconName: "previous"
                text: I18n.t("lab.ribbon.earlier")
                onClicked: Shell.ribbon.move(root.selectedId, -1)
            }
            OwoButton {
                iconName: "next"
                text: I18n.t("lab.ribbon.later")
                onClicked: Shell.ribbon.move(root.selectedId, 1)
            }
            OwoButton {
                text: I18n.t("lab.ribbon.group-left")
                enabled: Boolean(root.selectedModule.group)
                onClicked: Shell.ribbon.moveGroup(root.selectedModule.group, -1)
            }
            OwoButton {
                text: I18n.t("lab.ribbon.group-right")
                enabled: Boolean(root.selectedModule.group)
                onClicked: Shell.ribbon.moveGroup(root.selectedModule.group, 1)
            }
            OwoButton {
                visible: root.selectedModule.required !== true && root.selectedModule.section !== 1
                text: I18n.t(root.selectedModule.section === 0 ? "lab.ribbon.move-right" : "lab.ribbon.move-left")
                onClicked: Shell.ribbon.setSection(root.selectedId, root.selectedModule.section === 0 ? 2 : 0)
            }
            OwoButton {
                visible: root.selectedModule.required !== true
                text: I18n.t(root.selectedModule.enabled ? "lab.ribbon.hide" : "lab.ribbon.show")
                onClicked: Shell.ribbon.setVisible(root.selectedId, !root.selectedModule.enabled)
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            OwoButton {
                objectName: "ribbonEditModeButton"
                Layout.fillWidth: true
                emphasized: Shell.ribbon.editing
                iconName: Shell.ribbon.editing ? "check" : "tune"
                text: I18n.t(Shell.ribbon.editing ? "lab.ribbon.done-direct" : "lab.ribbon.edit-direct")
                onClicked: Shell.ribbon.editing = !Shell.ribbon.editing
            }
            OwoButton {
                text: I18n.t("lab.ribbon.reset")
                onClicked: Shell.ribbon.reset()
            }
        }
    }

    SettingsSection {
        title: I18n.t("settings.page.ribbon")
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            OwoSwitch {
                Layout.fillWidth: true
                objectName: "settingsRibbonEnabled"
                text: I18n.t("lab.ribbon.enable")
                checked: Shell.ribbon.enabled
                onToggled: requested => Shell.ribbon.enabled = requested
            }
            OwoSwitch {
                Layout.fillWidth: true
                objectName: "settingsRibbonCompact"
                text: I18n.t("lab.ribbon.compact")
                checked: Shell.ribbon.compact
                onToggled: requested => Shell.ribbon.compact = requested
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Label {
                Layout.fillWidth: true
                text: I18n.t("lab.ribbon.margin")
                font: Tokens.label
                color: Tokens.textSecondary
            }
            Label {
                text: Math.round(Shell.ribbon.margin) + " px"
                font: Tokens.label
                color: Tokens.textPrimary
            }
        }
        OwoSlider {
            Layout.fillWidth: true
            from: 4
            to: 40
            stepSize: 1
            value: Shell.ribbon.margin
            Accessible.name: I18n.t("lab.ribbon.margin")
            onMoved: Shell.ribbon.margin = Math.round(value)
        }
        RowLayout {
            Layout.fillWidth: true
            Label {
                Layout.fillWidth: true
                text: I18n.t("lab.ribbon.spacing")
                font: Tokens.label
                color: Tokens.textSecondary
            }
            Label {
                text: Math.round(Shell.ribbon.spacing) + " px"
                font: Tokens.label
                color: Tokens.textPrimary
            }
        }
        OwoSlider {
            Layout.fillWidth: true
            from: 2
            to: 16
            stepSize: 1
            value: Shell.ribbon.spacing
            Accessible.name: I18n.t("lab.ribbon.spacing")
            onMoved: Shell.ribbon.spacing = Math.round(value)
        }
    }

    SettingsSection {
        title: I18n.t("lab.ribbon.section-left")
        Repeater {
            model: root.leftModules
            delegate: RowLayout {
                id: leftRow
                required property var modelData
                Layout.fillWidth: true
                spacing: Tokens.space6
                Item {
                    Layout.fillWidth: true
                    implicitWidth: leftToggle.implicitWidth
                    implicitHeight: leftToggle.implicitHeight
                    OwoSwitch {
                        id: leftToggle
                        anchors.fill: parent
                        objectName: "ribbonModuleToggle-" + leftRow.modelData.id
                        text: I18n.t(leftRow.modelData.titleId)
                        enabled: !leftRow.modelData.required
                        checked: leftRow.modelData.enabled
                        onToggled: requested => Shell.ribbon.setVisible(leftRow.modelData.id, requested)
                    }
                }
                ShellIconButton {
                    visible: !leftRow.modelData.required
                    iconName: "next"
                    text: I18n.t("lab.ribbon.move-right")
                    onClicked: Shell.ribbon.setSection(leftRow.modelData.id, 2)
                }
            }
        }
        Flow {
            Layout.fillWidth: true
            spacing: Tokens.space6
            Repeater {
                model: root.sectionGroups(0)
                delegate: RowLayout {
                    id: lgRow
                    required property string modelData
                    spacing: 2
                    ShellIconButton {
                        iconName: "previous"
                        implicitWidth: 28
                        implicitHeight: 28
                        minimumWidth: 28
                        text: I18n.t("lab.ribbon.group-left")
                        onClicked: Shell.ribbon.moveGroup(lgRow.modelData, -1)
                    }
                    Label {
                        text: lgRow.modelData
                        font: Tokens.caption
                        color: Tokens.textSecondary
                    }
                    ShellIconButton {
                        iconName: "next"
                        implicitWidth: 28
                        implicitHeight: 28
                        minimumWidth: 28
                        text: I18n.t("lab.ribbon.group-right")
                        onClicked: Shell.ribbon.moveGroup(lgRow.modelData, 1)
                    }
                }
            }
        }
    }

    SettingsSection {
        title: I18n.t("lab.ribbon.section-right")
        Repeater {
            model: root.rightModules
            delegate: RowLayout {
                id: rightRow
                required property var modelData
                Layout.fillWidth: true
                spacing: Tokens.space6
                Item {
                    Layout.fillWidth: true
                    implicitWidth: rightToggle.implicitWidth
                    implicitHeight: rightToggle.implicitHeight
                    OwoSwitch {
                        id: rightToggle
                        anchors.fill: parent
                        objectName: "ribbonModuleToggle-" + rightRow.modelData.id
                        text: I18n.t(rightRow.modelData.titleId)
                        enabled: !rightRow.modelData.required
                        checked: rightRow.modelData.enabled
                        onToggled: requested => Shell.ribbon.setVisible(rightRow.modelData.id, requested)
                    }
                }
                ShellIconButton {
                    visible: rightRow.modelData.group === "telemetry" || rightRow.modelData.group === "connectivity"
                    iconName: "previous"
                    text: I18n.t("lab.ribbon.earlier")
                    onClicked: Shell.ribbon.move(rightRow.modelData.id, -1)
                }
                ShellIconButton {
                    visible: rightRow.modelData.group === "telemetry" || rightRow.modelData.group === "connectivity"
                    iconName: "next"
                    text: I18n.t("lab.ribbon.later")
                    onClicked: Shell.ribbon.move(rightRow.modelData.id, 1)
                }
                ShellIconButton {
                    visible: !rightRow.modelData.required
                    iconName: "previous"
                    text: I18n.t("lab.ribbon.move-left")
                    onClicked: Shell.ribbon.setSection(rightRow.modelData.id, 0)
                }
            }
        }
        Flow {
            Layout.fillWidth: true
            spacing: Tokens.space6
            Repeater {
                model: root.sectionGroups(2)
                delegate: RowLayout {
                    id: rgRow
                    required property string modelData
                    spacing: 2
                    ShellIconButton {
                        iconName: "previous"
                        implicitWidth: 28
                        implicitHeight: 28
                        minimumWidth: 28
                        text: I18n.t("lab.ribbon.group-left")
                        onClicked: Shell.ribbon.moveGroup(rgRow.modelData, -1)
                    }
                    Label {
                        text: rgRow.modelData
                        font: Tokens.caption
                        color: Tokens.textSecondary
                    }
                    ShellIconButton {
                        iconName: "next"
                        implicitWidth: 28
                        implicitHeight: 28
                        minimumWidth: 28
                        text: I18n.t("lab.ribbon.group-right")
                        onClicked: Shell.ribbon.moveGroup(rgRow.modelData, 1)
                    }
                }
            }
        }
    }
}
