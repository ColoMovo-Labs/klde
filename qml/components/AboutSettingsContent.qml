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
    signal updatesRequested
    property bool copiedNotice: false
    readonly property var sys: Shell.session.systemInfo
    readonly property var upd: Shell.updates.state
    readonly property var specRows: [
        {
            labelKey: "settings.about.hw.os",
            value: sys.osName || "-"
        },
        {
            labelKey: "settings.about.hw.kernel",
            value: sys.kernel || "-"
        },
        {
            labelKey: "settings.about.hw.cpu",
            value: (sys.cpuModel || "-") + (sys.cpuCores ? " (" + sys.cpuCores + ")" : "")
        },
        {
            labelKey: "settings.about.hw.memory",
            value: sys.memoryTotal || "-"
        },
        {
            labelKey: "settings.about.hw.arch",
            value: sys.architecture || "-"
        },
        {
            labelKey: "settings.about.hw.qt",
            value: "Qt " + (sys.qtVersion || "-")
        }
    ]

    // Which parts of this session read real services and which are simulated.
    readonly property var sources: {
        const live = Shell.state.livePaths;
        const path = name => live.indexOf(name) >= 0;
        return [
            {
                id: "network",
                live: path("network.enabled")
            },
            {
                id: "bluetooth",
                live: path("bluetooth.enabled")
            },
            {
                id: "audio",
                live: path("audio.volume")
            },
            {
                id: "brightness",
                live: path("brightness")
            },
            {
                id: "battery",
                live: path("battery.percent")
            },
            {
                id: "telemetry",
                live: path("cpu.usage")
            },
            {
                id: "power",
                live: path("powerProfile")
            },
            {
                id: "night",
                live: path("nightMode")
            },
            {
                id: "media",
                live: path("media.available")
            },
            {
                id: "weather",
                live: Shell.weatherService.onlineEnabled
            },
            {
                id: "applications",
                live: !Shell.applications.preview
            },
            {
                id: "windows",
                live: Shell.windowManager.capabilities.mock === false && Shell.windowManager.capabilities.available === true
            },
            {
                id: "input",
                live: !Shell.input.simulated && Shell.input.engineAvailable
            },
            {
                id: "android",
                live: !Shell.waydroid.state.mock && Shell.waydroid.state.installed === true
            },
            {
                id: "wallpaper",
                live: false
            },
            {
                id: "lock",
                live: false
            }
        ];
    }
    spacing: Tokens.space16

    Timer {
        id: copiedTimer
        interval: 2200
        onTriggered: root.copiedNotice = false
    }

    SettingsSection {
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space16
            Image {
                source: "qrc:/assets/branding/owode-logo.png"
                sourceSize: Qt.size(Tokens.iconL * 2, Tokens.iconL * 2)
                Layout.preferredWidth: Tokens.iconL * 2
                Layout.preferredHeight: Tokens.iconL * 2
                fillMode: Image.PreserveAspectFit
                Accessible.ignored: true
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: Tokens.space4
                RowLayout {
                    Layout.fillWidth: true
                    spacing: Tokens.space8
                    Label {
                        text: Branding.formalName
                        font: Tokens.headline
                        color: Tokens.textPrimary
                    }
                    Rectangle {
                        implicitHeight: Math.round(24 * Tokens.densityScale)
                        implicitWidth: versionPill.implicitWidth + Tokens.space12
                        radius: height / 2
                        color: Tokens.primaryContainer
                        Label {
                            id: versionPill
                            anchors.centerIn: parent
                            text: root.upd.owodeVersion || Qt.application.version
                            font: Tokens.caption
                            color: Tokens.primary
                        }
                    }
                }
                Label {
                    text: I18n.t("settings.about.version").arg(Qt.application.version).arg(Branding.codename)
                    font: Tokens.body
                    color: Tokens.textSecondary
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
        }
        Label {
            objectName: "settingsAboutSession"
            text: I18n.t("settings.about.session").arg(Shell.session.compositor.length > 0 ? Shell.session.compositor : I18n.t("settings.about.preview")).arg(Shell.displayServer.platform)
            font: Tokens.body
            color: Tokens.textPrimary
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        Label {
            objectName: "settingsAboutStore"
            text: Shell.settings.readOnly ? I18n.t("settings.about.store.readonly").arg(Shell.settings.path) : Shell.settings.persistent ? I18n.t("settings.about.store.file").arg(Shell.settings.path).arg(Shell.settings.version) : I18n.t("settings.about.store.memory")
            textFormat: Text.PlainText
            font: Tokens.caption
            color: Tokens.textSecondary
            wrapMode: Text.WrapAnywhere
            Layout.fillWidth: true
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            OwoButton {
                objectName: "aboutOpenUpdates"
                iconName: "update"
                emphasized: (root.upd.upgradableCount || 0) > 0
                text: (root.upd.upgradableCount || 0) > 0 ? I18n.t("settings.about.check-updates.count").arg(root.upd.upgradableCount) : I18n.t("settings.about.check-updates")
                onClicked: root.updatesRequested()
            }
            OwoButton {
                objectName: "aboutCopyDiagnostics"
                iconName: "copy"
                text: root.copiedNotice ? I18n.t("settings.about.copied") : I18n.t("settings.about.copy")
                onClicked: {
                    const summary = [Branding.formalName + " (" + Branding.codename + ") " + (root.upd.owodeVersion || Qt.application.version), "Session: " + (Shell.session.compositor || "Preview") + " / " + Shell.displayServer.platform, "OS: " + (root.sys.osName || "-"), "Kernel: " + (root.sys.kernel || "-"), "CPU: " + (root.sys.cpuModel || "-"), "Memory: " + (root.sys.memoryTotal || "-"), "Qt: " + (root.sys.qtVersion || "-")].join("\n");
                    Shell.copyText(summary);
                    root.copiedNotice = true;
                    copiedTimer.restart();
                }
            }
            SystemSettingsButton {
                panel: "system"
            }
        }
    }

    SettingsSection {
        title: I18n.t("settings.about.hardware")
        GridLayout {
            Layout.fillWidth: true
            columns: root.width >= 480 ? 2 : 1
            columnSpacing: Tokens.space12
            rowSpacing: Tokens.space8
            Repeater {
                model: root.specRows
                delegate: Rectangle {
                    id: specTile
                    required property var modelData
                    Layout.fillWidth: true
                    implicitHeight: specCol.implicitHeight + Tokens.space16
                    radius: Tokens.radiusM
                    color: Tokens.surfaceElevated
                    ColumnLayout {
                        id: specCol
                        anchors.fill: parent
                        anchors.margins: Tokens.space8
                        spacing: 2
                        Label {
                            text: I18n.t(specTile.modelData.labelKey)
                            font: Tokens.caption
                            color: Tokens.textSecondary
                        }
                        Label {
                            text: specTile.modelData.value
                            font: Tokens.body
                            color: Tokens.textPrimary
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }
                }
            }
        }
    }

    SettingsSection {
        title: I18n.t("settings.about.sources")
        GridLayout {
            Layout.fillWidth: true
            columns: root.width >= 500 ? 2 : 1
            columnSpacing: Tokens.space12
            rowSpacing: Tokens.space8
            Repeater {
                objectName: "settingsSources"
                model: root.sources
                delegate: RowLayout {
                    id: sourceRow
                    required property var modelData
                    objectName: "settingsSource-" + modelData.id
                    Layout.fillWidth: true
                    spacing: Tokens.space8
                    Label {
                        text: I18n.t("settings.about.source." + sourceRow.modelData.id)
                        font: Tokens.body
                        color: Tokens.textPrimary
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    Label {
                        visible: sourceRow.modelData.live
                        text: I18n.t("settings.about.live")
                        font: Tokens.caption
                        color: Tokens.success
                    }
                    MockBadge {
                        mock: !sourceRow.modelData.live
                    }
                }
            }
        }
    }
}
