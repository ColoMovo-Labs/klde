// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import Owo.Visuals
import Owo.Controls
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

ShellPopup {
    id: root
    objectName: "inputPopup"
    onOpened: Shell.input.refresh()
    onClosed: anchorControl = null
    signal settingsRequested
    property StatusModule anchorControl: null
    readonly property real anchorX: anchorControl && anchorControl.visible ? anchorControl.ribbonAnchorX : -1
    readonly property real edgeMargin: Shell.ribbon.margin
    width: Math.min(Tokens.panelWidth, parent ? Math.max(1, parent.width - edgeMargin * 2) : Tokens.panelWidth)
    x: {
        if (!parent)
            return 0;
        const rightmost = parent.width - width - edgeMargin;
        return anchorX < 0 ? rightmost : Math.max(edgeMargin, Math.min(rightmost, anchorX - width / 2));
    }
    height: column.implicitHeight + padding * 2
    contentItem: ColumnLayout {
        id: column
        spacing: Tokens.space12
        RowLayout {
            Layout.fillWidth: true
            Label {
                text: I18n.t(Shell.input.simulated ? "input.preview" : "input.engine")
                font: Tokens.title
                color: Tokens.textPrimary
                Layout.fillWidth: true
            }
            ShellIconButton {
                objectName: "closeInputPopup"
                iconName: "close"
                text: I18n.t("input.close")
                onClicked: root.close()
            }
        }
        Label {
            text: I18n.t(Shell.input.simulated ? "input.disclosure" : "input.native.disclosure")
            font: Tokens.caption
            color: Tokens.textSecondary
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
        }
        Repeater {
            model: Shell.input.methods
            delegate: OwoButton {
                required property var modelData
                objectName: "inputMethod-" + modelData.id
                Layout.fillWidth: true
                text: (modelData.id === Shell.input.currentId ? "✓ " : "") + (modelData.name || I18n.t(modelData.labelId))
                emphasized: modelData.id === Shell.input.currentId
                checkable: true
                checked: modelData.id === Shell.input.currentId
                onToggled: checked = Qt.binding(() => modelData.id === Shell.input.currentId)
                Accessible.role: Accessible.RadioButton
                Accessible.checkable: true
                Accessible.checked: modelData.id === Shell.input.currentId
                enabled: Shell.input.simulated || Shell.input.switchingSupported
                onClicked: Shell.input.simulated ? Shell.input.selectPreview(modelData.id) : Shell.input.requestSwitch(modelData.id)
            }
        }
        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: I18n.t(!Shell.input.engineAvailable ? "input.unavailable" : Shell.input.simulated ? "input.detected" : Shell.input.capabilities.busy ? "input.status.loading" : Shell.input.capabilities.controllerReady ? "input.native.ready" : "input.status.failed")
            font: Tokens.caption
            color: Tokens.textSecondary
        }
        OwoButton {
            objectName: "openInputSettings"
            Layout.fillWidth: true
            text: I18n.t("input.settings")
            onClicked: {
                root.close();
                root.settingsRequested();
            }
        }
        OwoButton {
            objectName: "restartInputMethod"
            Layout.fillWidth: true
            visible: !Shell.input.simulated
            enabled: Shell.input.capabilities.canRestart
            text: I18n.t(Shell.input.capabilities.restarting ? "input.restart.pending" : "input.restart")
            onClicked: Shell.input.restart()
        }
    }
}
