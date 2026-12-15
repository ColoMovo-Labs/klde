// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import Owo.Visuals
import Owo.Controls
import KLDE.Backends

ColumnLayout {
    id: root
    objectName: "extensionsSettingsContent"
    signal openAppearanceRequested
    signal openLanguageRequested
    signal openFileDrawerRequested

    spacing: Tokens.space16

    // Top Overview & Pack Installer Action Bar
    SettingsSection {
        title: I18n.t("extensions.hub.title")

        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            font: Tokens.body
            color: Tokens.textSecondary
            text: I18n.t("extensions.hub.summary")
                .arg(Shell.extensions.themePacks.length)
                .arg(Shell.extensions.languagePacks.length)
                .arg(Shell.extensions.featureModules.length)
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8

            OwoButton {
                objectName: "extensionsInstallZipButton"
                text: I18n.t("extensions.action.install")
                emphasized: true
                onClicked: installPackDialog.open()
            }
            OwoButton {
                objectName: "extensionsReloadButton"
                text: I18n.t("extensions.action.rescan")
                onClicked: Shell.extensions.reloadAll()
            }
            OwoButton {
                objectName: "extensionsOpenFolderButton"
                text: I18n.t("extensions.action.open-folder")
                onClicked: Shell.extensions.openUserExtensionsFolder()
            }
        }

        Rectangle {
            visible: Shell.extensions.statusMessage.length > 0
            Layout.fillWidth: true
            implicitHeight: statusLbl.implicitHeight + Tokens.space16
            radius: Tokens.radiusM
            color: Shell.extensions.statusError
                ? Qt.tint(Tokens.surfaceContainer, Qt.rgba(Tokens.error.r, Tokens.error.g, Tokens.error.b, 0.16))
                : Tokens.primaryContainer

            Label {
                id: statusLbl
                anchors.fill: parent
                anchors.margins: Tokens.space8
                anchors.leftMargin: Tokens.space12
                anchors.rightMargin: Tokens.space12
                text: Shell.extensions.statusMessage
                font: Tokens.caption
                color: Shell.extensions.statusError ? Tokens.error : Tokens.textPrimary
                wrapMode: Text.WordWrap
                verticalAlignment: Text.AlignVCenter
            }
        }

        FileDialog {
            id: installPackDialog
            title: I18n.t("extensions.action.install")
            options: FileDialog.DontUseNativeDialog
            nameFilters: ["owoDE Extension Packs (*.zip theme-pack.json language-pack.json)"]
            onAccepted: Shell.extensions.installPackFromUrl(selectedFile)
        }
    }

    // 1. Theme Wallpaper Extension Packs
    SettingsSection {
        title: I18n.t("extensions.themes.title")

        Label {
            visible: Shell.extensions.themePacks.length === 0
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            font: Tokens.caption
            color: Tokens.textSecondary
            text: I18n.t("extensions.themes.empty")
        }

        Repeater {
            model: Shell.extensions.themePacks
            delegate: Rectangle {
                id: themeCard
                required property var modelData
                objectName: "extensionThemeCard-" + modelData.id
                Layout.fillWidth: true
                implicitHeight: themeCardRow.implicitHeight + Tokens.space24
                radius: Tokens.radiusL
                color: modelData.active ? Tokens.primaryContainer : Tokens.surfaceContainerHigh
                border.width: modelData.active ? 1.5 : 0
                border.color: Tokens.primary

                RowLayout {
                    id: themeCardRow
                    anchors.fill: parent
                    anchors.margins: Tokens.space12
                    spacing: Tokens.space12

                    Rectangle {
                        Layout.preferredWidth: 88
                        Layout.preferredHeight: 54
                        radius: Tokens.radiusM
                        color: Tokens.surfaceElevated
                        clip: true

                        Image {
                            anchors.fill: parent
                            source: Tokens.darkMode && themeCard.modelData.nightUrl ? themeCard.modelData.nightUrl : themeCard.modelData.dayUrl
                            sourceSize.width: 176
                            sourceSize.height: 108
                            fillMode: Image.PreserveAspectCrop
                            asynchronous: true
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 3

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Tokens.space8
                            Label {
                                text: themeCard.modelData.name
                                font: Tokens.label
                                color: Tokens.textPrimary
                                elide: Text.ElideRight
                            }
                            Rectangle {
                                radius: Tokens.radiusPill
                                color: Qt.alpha(Tokens.primary, 0.14)
                                implicitWidth: verBadge.implicitWidth + 10
                                implicitHeight: 20
                                Label {
                                    id: verBadge
                                    anchors.centerIn: parent
                                    text: "v" + (themeCard.modelData.version || "1.0") + " · " + (themeCard.modelData.userScope ? I18n.t("extensions.scope.user") : I18n.t("extensions.scope.system"))
                                    font: Tokens.caption
                                    color: Tokens.primary
                                }
                            }
                        }

                        Label {
                            visible: (themeCard.modelData.description || "").length > 0
                            Layout.fillWidth: true
                            text: themeCard.modelData.description || ""
                            font: Tokens.caption
                            color: Tokens.textSecondary
                            wrapMode: Text.WordWrap
                        }
                    }

                    RowLayout {
                        spacing: Tokens.space6
                        OwoButton {
                            text: themeCard.modelData.active ? I18n.t("extensions.state.active") : I18n.t("extensions.action.apply")
                            emphasized: !themeCard.modelData.active
                            enabled: !themeCard.modelData.active
                            onClicked: Shell.state.requestValue("appearance.wallpaper", themeCard.modelData.id)
                        }
                        OwoButton {
                            visible: themeCard.modelData.removable === true
                            text: I18n.t("extensions.action.remove")
                            onClicked: Shell.extensions.removeUserPack("theme", themeCard.modelData.id)
                        }
                    }
                }
            }
        }

        OwoButton {
            text: I18n.t("extensions.themes.open-appearance")
            onClicked: root.openAppearanceRequested()
        }
    }

    // 2. Language & Voice Extension Packs
    SettingsSection {
        title: I18n.t("extensions.languages.title")

        Label {
            visible: Shell.extensions.languagePacks.length === 0
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            font: Tokens.caption
            color: Tokens.textSecondary
            text: I18n.t("extensions.languages.empty")
        }

        Repeater {
            model: Shell.extensions.languagePacks
            delegate: Rectangle {
                id: langCard
                required property var modelData
                objectName: "extensionLangCard-" + modelData.id
                Layout.fillWidth: true
                implicitHeight: langCardRow.implicitHeight + Tokens.space24
                radius: Tokens.radiusL
                color: modelData.active ? Tokens.primaryContainer : Tokens.surfaceContainerHigh
                border.width: modelData.active ? 1.5 : 0
                border.color: Tokens.primary

                RowLayout {
                    id: langCardRow
                    anchors.fill: parent
                    anchors.margins: Tokens.space12
                    spacing: Tokens.space12

                    Rectangle {
                        Layout.preferredWidth: 44
                        Layout.preferredHeight: 44
                        radius: Tokens.radiusM
                        color: Qt.alpha(Tokens.primary, 0.16)
                        Glyph {
                            anchors.centerIn: parent
                            name: "globe"
                            lightInk: Tokens.darkMode
                            tintColor: Tokens.primary
                            width: 22
                            height: 22
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 3

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Tokens.space8
                            Label {
                                text: langCard.modelData.name
                                font: Tokens.label
                                color: Tokens.textPrimary
                                elide: Text.ElideRight
                            }
                            Rectangle {
                                radius: Tokens.radiusPill
                                color: Qt.alpha(Tokens.primary, 0.14)
                                implicitWidth: langVerBadge.implicitWidth + 10
                                implicitHeight: 20
                                Label {
                                    id: langVerBadge
                                    anchors.centerIn: parent
                                    text: "v" + (langCard.modelData.version || "1.0") + " · " + (langCard.modelData.userScope ? I18n.t("extensions.scope.user") : I18n.t("extensions.scope.system"))
                                    font: Tokens.caption
                                    color: Tokens.primary
                                }
                            }
                        }

                        Label {
                            visible: (langCard.modelData.description || "").length > 0
                            Layout.fillWidth: true
                            text: langCard.modelData.description || ""
                            font: Tokens.caption
                            color: Tokens.textSecondary
                            wrapMode: Text.WordWrap
                        }
                    }

                    RowLayout {
                        spacing: Tokens.space6
                        OwoButton {
                            text: langCard.modelData.active ? I18n.t("extensions.action.restore-standard") : I18n.t("extensions.action.enable")
                            emphasized: !langCard.modelData.active
                            onClicked: {
                                const nextVoice = langCard.modelData.active ? "standard" : langCard.modelData.id;
                                Shell.language.setVoice(nextVoice);
                                Shell.settings.setValue("language.voice", nextVoice);
                            }
                        }
                        OwoButton {
                            visible: langCard.modelData.removable === true
                            text: I18n.t("extensions.action.remove")
                            onClicked: Shell.extensions.removeUserPack("language", langCard.modelData.id)
                        }
                    }
                }
            }
        }

        OwoButton {
            text: I18n.t("extensions.languages.open-settings")
            onClicked: root.openLanguageRequested()
        }
    }

    // 3. Desktop, Shell & KWin Functional Extensions
    SettingsSection {
        title: I18n.t("extensions.features.title")

        Repeater {
            model: Shell.extensions.featureModules
            delegate: Rectangle {
                id: featCard
                required property var modelData
                objectName: "extensionFeatureCard-" + modelData.id
                Layout.fillWidth: true
                implicitHeight: featCol.implicitHeight + Tokens.space24
                radius: Tokens.radiusL
                color: Tokens.surfaceContainerHigh

                ColumnLayout {
                    id: featCol
                    anchors.fill: parent
                    anchors.margins: Tokens.space12
                    spacing: Tokens.space8

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Tokens.space12

                        Rectangle {
                            Layout.preferredWidth: 40
                            Layout.preferredHeight: 40
                            radius: Tokens.radiusM
                            color: Qt.alpha(Tokens.primary, 0.14)
                            Glyph {
                                anchors.centerIn: parent
                                name: featCard.modelData.icon || "apps"
                                lightInk: Tokens.darkMode
                                tintColor: Tokens.primary
                                width: 20
                                height: 20
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label {
                                Layout.fillWidth: true
                                text: featCard.modelData.name
                                font: Tokens.label
                                color: Tokens.textPrimary
                                elide: Text.ElideRight
                            }
                            Label {
                                Layout.fillWidth: true
                                text: featCard.modelData.description
                                font: Tokens.caption
                                color: Tokens.textSecondary
                                wrapMode: Text.WordWrap
                            }
                        }

                        OwoButton {
                            visible: featCard.modelData.id === "file-drawer" && featCard.modelData.enabled
                            text: I18n.t("desktop.drawer.open")
                            onClicked: root.openFileDrawerRequested()
                        }

                        OwoSwitch {
                            visible: featCard.modelData.toggleable === true
                            checked: featCard.modelData.enabled === true
                            onToggled: requested => Shell.extensions.toggleFeatureModule(featCard.modelData.id, requested)
                        }

                        Rectangle {
                            visible: !featCard.modelData.toggleable
                            radius: Tokens.radiusPill
                            color: Tokens.primaryContainer
                            implicitWidth: builtinBadge.implicitWidth + 12
                            implicitHeight: 24
                            Label {
                                id: builtinBadge
                                anchors.centerIn: parent
                                text: featCard.modelData.badge || I18n.t("extensions.state.active")
                                font: Tokens.caption
                                color: Tokens.primary
                            }
                        }
                    }

                    // Optional App Suite detection pills on the KWin/System card
                    Flow {
                        visible: (featCard.modelData.suiteApps || []).length > 0
                        Layout.fillWidth: true
                        spacing: Tokens.space8

                        Repeater {
                            model: featCard.modelData.suiteApps || []
                            delegate: AbstractButton {
                                id: suiteChip
                                required property var modelData
                                enabled: modelData.installed === true
                                implicitHeight: 28
                                leftPadding: Tokens.space12
                                rightPadding: Tokens.space12
                                implicitWidth: leftPadding + rightPadding + suiteChipLbl.implicitWidth
                                hoverEnabled: true
                                onClicked: Shell.extensions.launchSuiteApp(modelData.binary)
                                background: Rectangle {
                                    radius: Tokens.radiusPill
                                    color: suiteChip.modelData.installed
                                        ? (suiteChip.hovered ? Qt.alpha(Tokens.primary, 0.24) : Qt.alpha(Tokens.primary, 0.14))
                                        : Qt.alpha(Tokens.surfaceElevated, 0.5)
                                }
                                contentItem: Label {
                                    id: suiteChipLbl
                                    text: suiteChip.modelData.name + " · " + (suiteChip.modelData.installed ? I18n.t("extensions.suite.installed") : I18n.t("extensions.suite.optional"))
                                    font: Tokens.caption
                                    color: suiteChip.modelData.installed ? Tokens.primary : Tokens.textSecondary
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
