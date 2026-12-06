// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtCore
import QtQuick
import QtQuick.Dialogs
import Owo.Visuals
import Owo.Controls
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

ColumnLayout {
    id: root
    signal viewRequested(string view)
    readonly property var effects: Shell.wallpaperEffects.state
    spacing: Tokens.space16

    FileDialog {
        id: picker
        objectName: "depthImagePicker"
        property bool foreground: false
        title: I18n.t(foreground ? "wallpaper.depth.foreground" : "wallpaper.depth.background")
        currentFolder: StandardPaths.writableLocation(StandardPaths.PicturesLocation)
        options: FileDialog.DontUseNativeDialog | FileDialog.ReadOnly
        nameFilters: [I18n.t("wallpaper.depth.images")]
        onAccepted: Shell.wallpaperEffects.importDepthLayer(foreground, selectedFile)
    }

    SettingsSection {
        title: I18n.t("wallpaper.depth.title")

        OwoButton {
            objectName: "openClockCanvasFromEffects"
            text: I18n.t("clock.canvas.open")
            emphasized: true
            onClicked: root.viewRequested("clock-canvas")
        }
        GridLayout {
            Layout.fillWidth: true
            columns: width >= 420 ? 2 : 1
            rowSpacing: Tokens.space8
            columnSpacing: Tokens.space12
            Repeater {
                model: ["background", "foreground"]
                delegate: Pane {
                    id: card
                    required property string modelData
                    readonly property bool foreground: modelData === "foreground"
                    readonly property url asset: foreground ? WallpaperSource.customForeground : root.effects.customBackground
                    readonly property bool imported: foreground ? root.effects.hasStoredForeground : root.effects.customBackground.length > 0
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    Layout.alignment: Qt.AlignTop
                    padding: Tokens.space12
                    background: Rectangle {
                        color: Tokens.surfaceContainer
                        radius: Tokens.radiusL
                    }
                    contentItem: ColumnLayout {
                        spacing: Tokens.space8
                        Label {
                            text: I18n.t("wallpaper.depth." + card.modelData)
                            font: Tokens.label
                            color: Tokens.textPrimary
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 96
                            radius: Tokens.radiusM
                            color: Tokens.surface
                            Image {
                                anchors.fill: parent
                                fillMode: Image.PreserveAspectFit
                                sourceSize: Qt.size(360, 180)
                                asynchronous: true
                                source: card.foreground || card.imported ? card.asset : WallpaperSource.selectedWallpaper
                            }
                            Icon {
                                anchors.centerIn: parent
                                visible: card.foreground && card.asset.toString().length === 0
                                name: "grid"
                                width: Tokens.iconL
                                height: width
                            }
                        }
                        OwoButton {
                            objectName: card.modelData + "Import"
                            text: I18n.t("wallpaper.depth.import")
                            enabled: !root.effects.depthBusy
                            Layout.fillWidth: true
                            onClicked: {
                                picker.foreground = card.foreground;
                                picker.open();
                            }
                        }
                        OwoButton {
                            text: I18n.t("wallpaper.depth.remove")
                            visible: card.imported
                            enabled: !root.effects.depthBusy
                            Layout.fillWidth: true
                            onClicked: Shell.wallpaperEffects.clearDepthLayer(card.foreground)
                        }
                    }
                }
            }
        }
        WallpaperDepthControls {
            Layout.fillWidth: true
        }
    }

    SettingsSection {
        visible: Shell.applications.preview
        title: I18n.t("wallpaper.mode")
        subtitle: I18n.t(root.effects.stale ? "wallpaper.cache.stale" : "wallpaper.cache." + root.effects.cacheState)

        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            MockBadge {}
            Label {
                text: I18n.t("wallpaper.mock")
                font: Tokens.caption
                color: Tokens.textSecondary
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }
        StateChoice {
            label: I18n.t("wallpaper.mode")
            path: "wallpaperEffects.mode"
            values: ["normal", "depth", "soft-blur"]
            labels: values.map(v => I18n.t("wallpaper.mode." + v))
        }
        StateChoice {
            label: I18n.t("wallpaper.quality")
            path: "wallpaperEffects.quality"
            values: ["power-saver", "standard", "refined"]
            labels: values.map(v => I18n.t("wallpaper.quality." + v))
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            OwoSwitch {
                Layout.fillWidth: true
                objectName: "wallpaperEffectsForeground"
                text: I18n.t("wallpaper.foreground")
                checked: root.effects.foreground
                onToggled: requested => Shell.state.requestValue("wallpaperEffects.foreground", requested)
            }
            OwoSwitch {
                Layout.fillWidth: true
                objectName: "wallpaperEffectsLockLinked"
                text: I18n.t("wallpaper.link")
                checked: root.effects.lockLinked
                onToggled: requested => Shell.state.requestValue("wallpaperEffects.lockLinked", requested)
            }
            OwoSwitch {
                Layout.fillWidth: true
                objectName: "wallpaperEffectsAutoCache"
                text: I18n.t("wallpaper.auto")
                checked: root.effects.autoCache
                onToggled: requested => Shell.state.requestValue("wallpaperEffects.autoCache", requested)
            }
        }
        StateSlider {
            label: I18n.t("wallpaper.blur")
            iconName: "weather"
            path: "wallpaperEffects.blurStrength"
            maximumValue: 3
            unit: ""
        }
        StateSlider {
            label: I18n.t("wallpaper.lock-blur")
            iconName: "moon"
            path: "wallpaperEffects.lockBlurStrength"
            maximumValue: 3
            unit: ""
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            OwoButton {
                text: I18n.t("wallpaper.regenerate")
                emphasized: true
                onClicked: Shell.wallpaperEffects.regeneratePreview()
            }
            OwoButton {
                text: I18n.t("wallpaper.clear")
                onClicked: Shell.wallpaperEffects.clearPreview()
            }
        }
        OwoButton {
            text: I18n.t("wallpaper.lock-preview")
            Layout.fillWidth: true
            onClicked: root.viewRequested("lock-preview")
        }
    }
}
