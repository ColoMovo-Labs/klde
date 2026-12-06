// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

ColumnLayout {
    id: root
    spacing: 20

    SettingsSection {
        title: I18n.t("settings.page.sound")
        subtitle: I18n.t("settings.sound.keys")
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            SliderCard {
                objectName: "settingsVolume"
                enabled: Shell.state.snapshot.capabilities.audioOutput
                Layout.fillWidth: true
                label: I18n.t("shell.effects.volume")
                iconName: "volume"
                value: Shell.system.volume
                onValueRequested: requestedValue => Shell.system.volume = requestedValue
            }
            MockBadge {
                path: "audio.volume"
            }
        }
        StateSlider {
            label: I18n.t("lab.module.microphone")
            iconName: "microphone"
            path: "audio.microphone"
            visible: Shell.state.snapshot.capabilities.microphone
        }
        SystemSettingsButton {
            panel: "sound"
            label: I18n.t("settings.bridge.sound")
        }
    }
}
