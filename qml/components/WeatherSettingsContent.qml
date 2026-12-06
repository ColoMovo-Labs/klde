// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import Owo.Controls
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

ColumnLayout {
    id: root
    spacing: 20

    SettingsSection {
        title: I18n.t("settings.page.weather")
        subtitle: I18n.t("privacy.weather.disclosure")

        Label {
            text: "<a href='https://uapis.cn/docs/getting-started/privacy-policy'>" + I18n.t("privacy.weather.terms") + "</a>"
            textFormat: Text.RichText
            onLinkActivated: link => Qt.openUrlExternally(link)
            color: Tokens.textSecondary
            font: Tokens.label
        }
        OwoTextField {
            id: city
            text: Shell.settings.values["weather.city"] || ""
            Layout.fillWidth: true
            placeholderText: I18n.t("shell.weather.city")
            Accessible.name: I18n.t("shell.weather.city.accessible")
            maximumLength: 128
            onEditingFinished: Shell.settings.setValue("weather.city", text.trim())
        }
        OwoSelect {
            id: language
            currentIndex: Shell.settings.values["weather.language"] === "zh" ? 1 : 0
            model: ["English", "中文"]
            Layout.fillWidth: true
            Accessible.name: I18n.t("shell.weather.language")
            onActivated: index => {
                Shell.settings.setValue("weather.language", index === 1 ? "zh" : "en");
                language.currentIndex = Qt.binding(() => Shell.settings.values["weather.language"] === "zh" ? 1 : 0);
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            OwoButton {
                text: I18n.t("privacy.weather.enable")
                emphasized: true
                enabled: city.text.trim().length > 0 && !Shell.weatherService.busy
                onClicked: Shell.weatherService.enableOnline(city.text, language.currentIndex === 0 ? "en" : "zh")
            }
            OwoButton {
                text: I18n.t("privacy.weather.disable")
                enabled: Shell.weatherService.onlineEnabled
                onClicked: Shell.weatherService.disableOnline()
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            Label {
                text: I18n.s(Shell.weatherService.attribution) + " · " + I18n.t("weather.status." + Shell.weatherService.status) + (Shell.weatherService.stale ? I18n.t("shell.weather.stale") : "")
                font: Tokens.label
                color: Tokens.textPrimary
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
            }
            MockBadge {
                mock: Shell.applications.preview && !Shell.weatherService.onlineEnabled
            }
        }
        Label {
            text: I18n.s(Shell.weatherService.message)
            visible: text.length > 0
            font: Tokens.caption
            color: Tokens.textSecondary
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
        }
        OwoButton {
            text: I18n.t("shell.weather.refresh")
            enabled: Shell.weatherService.onlineEnabled && !Shell.weatherService.busy
            onClicked: Shell.weatherService.refresh()
        }
        Label {
            text: I18n.t("privacy.weather.schedule")
            font: Tokens.caption
            color: Tokens.textSecondary
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
        }
    }
}
