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
    spacing: 20
    readonly property bool livePowerProfiles: Shell.state.livePaths.indexOf("powerProfile") >= 0
    onVisibleChanged: {
        if (visible && Shell.session.managed)
            Shell.session.refreshAutoLock();
    }

    SettingsSection {
        title: I18n.t("shell.scene.select")
        subtitle: I18n.t(Shell.applications.preview ? "shell.scene.disclosure"
                         : root.livePowerProfiles ? "shell.scene.live-disclosure"
                         : "shell.scene.visual-disclosure")

        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            OwoSelect {
                id: powerProfileSelect
                Layout.fillWidth: true
                model: [I18n.t("shell.scene.performance"), I18n.t("shell.scene.balanced"), I18n.t("shell.scene.saver")]
                currentIndex: Shell.scenes.activeId === "performance" ? 0 : Shell.scenes.activeId === "balanced" ? 1 : 2
                Accessible.name: I18n.t("shell.scene.select")
                onActivated: index => {
                    Shell.scenes.select(["performance", "balanced", "power-saver"][index]);
                    powerProfileSelect.currentIndex = Qt.binding(() => Shell.scenes.activeId === "performance" ? 0 : Shell.scenes.activeId === "balanced" ? 1 : 2);
                }
            }
            MockBadge {
                visible: Shell.applications.preview
                path: "powerProfile"
            }
        }

        Label {
            visible: Shell.session.managed && Shell.session.autoLockMinutes >= 0
            Layout.fillWidth: true
            text: I18n.t("settings.autolock.shared")
            font: Tokens.label
            color: Tokens.textSecondary
            wrapMode: Text.WordWrap
        }
        OwoSelect {
            id: autoLock
            objectName: "autoLockTimeout"
            visible: Shell.session.managed && Shell.session.autoLockMinutes >= 0
            enabled: Shell.session.autoLockWritable
            Layout.fillWidth: true
            readonly property var presets: {
                const options = [1, 5, 10, 15, 30, 60, 120, 0];
                const current = Shell.session.autoLockMinutes;
                if (current > 0 && !options.includes(current))
                    options.splice(options.length - 1, 0, current);
                return options;
            }
            model: presets.map(minutes => minutes === 0 ? I18n.t("settings.autolock.never")
                                                        : I18n.t("settings.autolock.minutes").arg(minutes))
            currentIndex: presets.indexOf(Shell.session.autoLockMinutes)
            Accessible.name: I18n.t("settings.autolock.shared")
            onActivated: index => {
                Shell.session.setAutoLockMinutes(presets[index]);
                currentIndex = Qt.binding(() => presets.indexOf(Shell.session.autoLockMinutes));
            }
        }
    }

    PolicyControls {
        visible: Shell.applications.preview
        Layout.fillWidth: true
    }
}
