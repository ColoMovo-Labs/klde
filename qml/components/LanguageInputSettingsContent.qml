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
            readonly property var voices: Shell.language.availableVoices
            Layout.fillWidth: true
            model: voices.map(v => v.name)
            currentIndex: Math.max(0, voices.findIndex(v => v.id === Shell.language.voice))
            Accessible.name: I18n.t("language.voice")
            onActivated: index => {
                const chosen = voiceSelector.voices[index];
                if (chosen) {
                    if (chosen.preferredLocale && chosen.preferredLocale.length > 0 && Shell.language.locale !== chosen.preferredLocale)
                        Shell.language.setLocale(chosen.preferredLocale);
                    Shell.language.setVoice(chosen.id);
                }
                voiceSelector.currentIndex = Qt.binding(() => Math.max(0, voiceSelector.voices.findIndex(v => v.id === Shell.language.voice)));
            }
        }
        ColumnLayout {
            visible: Shell.language.externalPackCount > 0
            Layout.fillWidth: true
            spacing: Tokens.space8
            RowLayout {
                Layout.fillWidth: true
                Label {
                    text: I18n.t("language.packs.title")
                    font: Tokens.label
                    color: Tokens.textSecondary
                    Layout.fillWidth: true
                }
                OwoButton {
                    text: I18n.t("language.packs.reload")
                    onClicked: Shell.language.reloadPacks()
                }
            }
            Repeater {
                model: Shell.language.availableVoices.filter(v => !v.builtin)
                delegate: Rectangle {
                    id: langPackCard
                    required property var modelData
                    readonly property bool active: Shell.language.voice === modelData.id
                    Layout.fillWidth: true
                    implicitHeight: langPackRow.implicitHeight + Tokens.space24
                    radius: Tokens.radiusL
                    color: active ? Tokens.primaryContainer : Tokens.surfaceContainerHigh
                    RowLayout {
                        id: langPackRow
                        anchors.fill: parent
                        anchors.margins: Tokens.space12
                        spacing: Tokens.space12
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            RowLayout {
                                spacing: Tokens.space8
                                Label {
                                    text: langPackCard.modelData.name
                                    font: Tokens.label
                                    color: Tokens.textPrimary
                                }
                                Label {
                                    visible: langPackCard.modelData.version.length > 0
                                    text: "v" + langPackCard.modelData.version
                                    font: Tokens.caption
                                    color: Tokens.textSecondary
                                }
                            }
                            Label {
                                visible: langPackCard.modelData.description.length > 0
                                text: langPackCard.modelData.description
                                font: Tokens.caption
                                color: Tokens.textSecondary
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }
                        }
                        OwoButton {
                            text: I18n.t(langPackCard.active ? "language.packs.active" : "language.packs.apply")
                            emphasized: !langPackCard.active
                            enabled: !langPackCard.active
                            onClicked: {
                                if (langPackCard.modelData.preferredLocale && langPackCard.modelData.preferredLocale.length > 0)
                                    Shell.language.setLocale(langPackCard.modelData.preferredLocale);
                                Shell.language.setVoice(langPackCard.modelData.id);
                            }
                        }
                    }
                }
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
