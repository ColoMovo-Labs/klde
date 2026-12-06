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
    signal candidateRequested
    onVisibleChanged: {
        if (visible && !Shell.input.simulated)
            Shell.input.refresh();
    }
    spacing: 20

    SettingsSection {
        title: I18n.t("settings.page.language")
        subtitle: I18n.t("language.session")
        Label {
            text: I18n.t("language.locale")
            font: Tokens.label
            color: Tokens.textSecondary
        }
        OwoSelect {
            id: localeSelector
            objectName: "localeSelector"
            Layout.fillWidth: true
            model: [I18n.t("language.english"), I18n.t("language.chinese")]
            currentIndex: Shell.language.locale === "zh_CN" ? 1 : 0
            Accessible.name: I18n.t("language.locale")
            onActivated: index => {
                Shell.language.setLocale(index === 1 ? "zh_CN" : "en");
                localeSelector.currentIndex = Qt.binding(() => Shell.language.locale === "zh_CN" ? 1 : 0);
            }
        }
        Label {
            text: I18n.t("language.voice")
            font: Tokens.label
            color: Tokens.textSecondary
        }
        OwoSelect {
            id: voiceSelector
            objectName: "voiceSelector"
            Layout.fillWidth: true
            model: [I18n.t("language.standard"), I18n.t("language.cute")]
            currentIndex: Shell.language.voice === "cute" ? 1 : 0
            Accessible.name: I18n.t("language.voice")
            onActivated: index => {
                Shell.language.setVoice(index === 1 ? "cute" : "standard");
                voiceSelector.currentIndex = Qt.binding(() => Shell.language.voice === "cute" ? 1 : 0);
            }
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: sample.implicitHeight + Tokens.space32
            radius: Tokens.radiusL
            color: Tokens.primaryContainer
            Label {
                id: sample
                anchors.fill: parent
                anchors.margins: Tokens.space16
                text: I18n.t("shell.quick.title") + "\n" + I18n.t("friendly.weather.unavailable")
                font: Tokens.body
                color: Tokens.textPrimary
                wrapMode: Text.WordWrap
            }
        }
    }

    SettingsSection {
        title: I18n.t("input.engine")
        subtitle: I18n.t(Shell.input.simulated ? "input.disclosure" : "input.native.disclosure")
        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: I18n.t(!Shell.input.engineAvailable ? "input.unavailable" : Shell.input.simulated ? "input.detected" : Shell.input.capabilities.busy ? "input.status.loading" : Shell.input.capabilities.controllerReady ? "input.native.ready" : "input.status.failed")
            font: Tokens.label
            color: Tokens.textPrimary
        }
        GridLayout {
            columns: 2
            Layout.fillWidth: true
            columnSpacing: Tokens.space8
            rowSpacing: Tokens.space8
            Repeater {
                model: Shell.input.methods
                delegate: OwoButton {
                    id: methodButton
                    required property var modelData
                    Layout.fillWidth: true
                    text: (modelData.name || I18n.t(modelData.labelId))
                    emphasized: modelData.id === Shell.input.currentId
                    checkable: true
                    checked: emphasized
                    Accessible.name: text
                    enabled: Shell.input.simulated || Shell.input.switchingSupported
                    onClicked: Shell.input.simulated ? Shell.input.selectPreview(modelData.id) : Shell.input.requestSwitch(modelData.id)
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            visible: !Shell.input.simulated
            OwoButton {
                enabled: Shell.input.engineAvailable
                emphasized: true
                text: I18n.t("input.native.configure")
                onClicked: Shell.input.configure()
            }
            OwoButton {
                enabled: Shell.input.engineAvailable && !Shell.input.capabilities.busy
                text: I18n.t("input.refresh")
                onClicked: Shell.input.refresh()
            }
        }
        Label {
            visible: !Shell.input.simulated
            text: I18n.t("input.wowtype.title")
            font: Tokens.label
            color: Tokens.textPrimary
        }
        Label {
            visible: !Shell.input.simulated
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: Tokens.textSecondary
            text: I18n.t(Shell.input.capabilities.wowtypeConfigured ? "input.wowtype.configured" : Shell.input.capabilities.wowtypeAvailable ? "input.wowtype.available" : Shell.input.capabilities.wowtypeKnown ? "input.wowtype.missing" : "input.wowtype.unknown")
        }
        OwoButton {
            visible: !Shell.input.simulated && Shell.input.capabilities.wowtypeSettings
            text: I18n.t("input.wowtype.settings")
            onClicked: Shell.input.openConfiguration("wowtype")
        }
        OwoSwitch {
            Layout.fillWidth: true
            objectName: "settingsInputSimplified"
            visible: Shell.input.simulated
            text: I18n.t("lab.input.simplified")
            checked: Shell.state.snapshot.input.simplified
            onToggled: requested => Shell.state.requestValue("input.simplified", requested)
        }
        OwoButton {
            visible: Shell.input.simulated
            text: I18n.t("lab.candidate.title")
            onClicked: root.candidateRequested()
        }
        OwoTextArea {
            Layout.fillWidth: true
            Layout.preferredHeight: Tokens.controlHeight * 2.4
            placeholderText: I18n.t("language.input-test")
            Accessible.name: I18n.t("language.input-test")
        }
        Label {
            text: I18n.t("input.theme")
            font: Tokens.label
            color: Tokens.textPrimary
        }
        Label {
            text: I18n.t("input.theme.note")
            font: Tokens.caption
            color: Tokens.textSecondary
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
        }
        SystemSettingsButton {
            panel: "system"
            label: I18n.t("settings.bridge.region")
        }
    }
}
