// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import Owo.Visuals
import Owo.Controls
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import KLDE.Backends

ColumnLayout {
    id: root
    signal languageInputRequested
    signal viewRequested(string view)
    property Item wallpaperPickerSource: null
    function openWallpaperPicker(source: Item): void {
        if (!root.visible || !root.Window.window || wallpaperDialog.visible)
            return;
        root.wallpaperPickerSource = source;
        wallpaperDialog.open();
    }
    function returnFromWallpaperPicker(): void {
        const source = root.wallpaperPickerSource;
        root.wallpaperPickerSource = null;
        if (root.visible && source && source.visible && source.enabled)
            source.forceActiveFocus(Qt.PopupFocusReason);
    }
    onVisibleChanged: {
        if (!visible && wallpaperDialog && wallpaperDialog.visible)
            wallpaperDialog.reject();
    }
    readonly property var paletteStyles: ["auto", "tonal-spot", "expressive", "neutral", "vibrant", "monochrome", "fidelity", "content", "fruit-salad", "rainbow"]
    readonly property string wallpaperImage: Tokens.wallpaperChoice === "custom" && Shell.settings.values["appearance.wallpaperFile"] ? Shell.settings.values["appearance.wallpaperFile"] : Assets.root + "wallpapers/" + (Tokens.wallpaperChoice === "snow" || Tokens.wallpaperChoice === "custom" ? Tokens.darkMode ? "first-night" : "first-light" : Tokens.wallpaperChoice + (Tokens.darkMode ? "-night" : "")) + ".svg"
    spacing: 20
    component Section: Pane {
        id: section
        property string title
        default property alias entries: body.data
        Layout.fillWidth: true
        padding: 20
        background: Rectangle {
            radius: 24
            color: Tokens.surfaceContainer
        }
        contentItem: ColumnLayout {
            spacing: 16
            Label {
                text: section.title
                font: Tokens.title
                color: Tokens.textPrimary
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                Accessible.role: Accessible.Heading
            }
            ColumnLayout {
                id: body
                Layout.fillWidth: true
                spacing: 16
            }
        }
    }
    Section {
        title: I18n.t("settings.appearance.personalize")
        RowLayout {
            Layout.fillWidth: true
            spacing: 20
            Rectangle {
                Layout.preferredWidth: 164
                Layout.preferredHeight: 118
                radius: Tokens.radiusL
                color: Tokens.surfaceElevated
                border.width: 1
                border.color: Tokens.outline
                clip: true
                Image {
                    anchors.fill: parent
                    source: root.wallpaperImage
                    sourceSize.width: 328
                    sourceSize.height: 236
                    fillMode: Image.PreserveAspectCrop
                    Accessible.ignored: true
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.clockCanvasRequested()
                }
                DropArea {
                    anchors.fill: parent
                    onDropped: drop => {
                        if (drop.hasUrls && drop.urls.length > 0)
                            Shell.importWallpaper(drop.urls[0]);
                    }
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 12
                Label {
                    text: I18n.t("wallpaper.palette")
                    font: Tokens.label
                    color: Tokens.textSecondary
                }
                OwoSelect {
                    id: wallpaperPaletteStyle
                    objectName: "wallpaperPaletteStyle"
                    Layout.fillWidth: true
                    model: root.paletteStyles.map(style => I18n.t("wallpaper.palette." + style))
                    currentIndex: root.paletteStyles.indexOf(Shell.settings.values["appearance.paletteScheme"])
                    enabled: !Shell.wallpaperTheme.busy
                    Accessible.name: I18n.t("wallpaper.palette")
                    onActivated: index => {
                        Shell.settings.setValue("appearance.paletteScheme", root.paletteStyles[index]);
                        wallpaperPaletteStyle.currentIndex = Qt.binding(() => root.paletteStyles.indexOf(Shell.settings.values["appearance.paletteScheme"]));
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Repeater {
                        model: [Tokens.primary, Tokens.secondary, Tokens.tertiary, Tokens.primaryContainer, Tokens.surfaceElevated]
                        delegate: Rectangle {
                            required property color modelData
                            color: modelData
                            radius: 12
                            Layout.fillWidth: true
                            implicitHeight: 28
                            Accessible.ignored: true
                        }
                    }
                }
            }
        }
        OwoSelect {
            id: wallpaperPreset
            Layout.fillWidth: true
            model: [I18n.t("wallpaper.builtin.snow"), I18n.t("wallpaper.builtin.abstract"), I18n.t("wallpaper.builtin.quiet"), I18n.t("wallpaper.builtin.kemono"), I18n.t("wallpaper.custom")]
            currentIndex: ["snow", "abstract", "quiet", "kemono", "custom"].indexOf(Tokens.wallpaperChoice)
            Accessible.name: I18n.t("wallpaper.title")
            onActivated: index => {
                if (index === 4 && !Shell.settings.values["appearance.wallpaperFile"])
                    Qt.callLater(root.openWallpaperPicker, wallpaperPreset);
                else
                    Shell.state.requestValue("appearance.wallpaper", ["snow", "abstract", "quiet", "kemono", "custom"][index]);
                wallpaperPreset.currentIndex = Qt.binding(() => ["snow", "abstract", "quiet", "kemono", "custom"].indexOf(Tokens.wallpaperChoice));
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            OwoTextField {
                id: wallpaperAddress
                objectName: "wallpaperAddress"
                Layout.fillWidth: true
                placeholderText: I18n.t("wallpaper.address-placeholder")
                Accessible.name: I18n.t("wallpaper.address")
                enabled: Shell.wallpaperTheme.enabled && !Shell.wallpaperTheme.busy
                onAccepted: Shell.importWallpaperAddress(text)
            }
            OwoButton {
                objectName: "wallpaperAddressApply"
                text: I18n.t("wallpaper.apply")
                emphasized: true
                implicitHeight: wallpaperAddress.implicitHeight
                enabled: wallpaperAddress.enabled && wallpaperAddress.text.trim().length > 0
                onClicked: Shell.importWallpaperAddress(wallpaperAddress.text)
            }
        }
        RowLayout {
            Layout.fillWidth: true
            OwoButton {
                id: wallpaperImport
                objectName: "wallpaperImport"
                text: I18n.t("wallpaper.import")
                emphasized: true
                enabled: Shell.wallpaperTheme.enabled && !Shell.wallpaperTheme.busy
                onClicked: root.openWallpaperPicker(wallpaperImport)
            }
            Item {
                Layout.fillWidth: true
            }
            BusyIndicator {
                visible: Shell.wallpaperTheme.busy
                running: visible
                implicitWidth: 28
                implicitHeight: 28
            }
            Label {
                visible: Shell.wallpaperTheme.busy
                text: I18n.t("wallpaper.stage." + (Shell.wallpaperTheme.stage || "generating"))
                color: Tokens.textSecondary
                font: Tokens.caption
            }
            OwoButton {
                visible: Shell.wallpaperTheme.busy
                text: I18n.t("wallpaper.cancel")
                onClicked: Shell.wallpaperTheme.cancel()
            }
        }
        Label {
            visible: Shell.wallpaperTheme.error.length > 0
            text: I18n.t("wallpaper.error." + Shell.wallpaperTheme.error)
            color: Tokens.error
            font: Tokens.body
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
            Accessible.role: Accessible.AlertMessage
        }
    }
    Section {
        title: I18n.t("shell.effects.theme")
        SelectionGroup {
            objectName: "appearanceThemeChoice"
            Layout.fillWidth: true
            illustrated: true
            model: [I18n.t("common.light"), I18n.t("common.dark"), I18n.t("common.auto")]
            currentIndex: ["light", "dark", "auto"].indexOf(Shell.scenes.current.visual.theme)
            Accessible.name: I18n.t("shell.effects.theme")
            onActivated: index => Shell.scenes.customize("theme", ["light", "dark", "auto"][index])
        }
        ColumnLayout {
            visible: Shell.scenes.current.visual.theme === "auto"
            Layout.fillWidth: true
            Label {
                text: I18n.t("settings.appearance.schedule")
                font: Tokens.label
                color: Tokens.textSecondary
            }
            Repeater {
                model: ["dayStart", "nightStart"]
                delegate: RowLayout {
                    id: scheduleRow
                    required property string modelData
                    Layout.fillWidth: true
                    Label {
                        text: I18n.t("settings.appearance." + (scheduleRow.modelData === "dayStart" ? "day-start" : "night-start"))
                        font: Tokens.body
                        color: Tokens.textPrimary
                        Layout.fillWidth: true
                    }
                    SpinBox {
                        objectName: "themeSchedule-" + scheduleRow.modelData
                        Accessible.name: I18n.t("settings.appearance." + (scheduleRow.modelData === "dayStart" ? "day-start" : "night-start"))
                        font: Tokens.body
                        palette.text: Tokens.textPrimary
                        palette.base: Tokens.surfaceContainerHigh
                        palette.button: Tokens.surfaceContainerHigh
                        palette.buttonText: Tokens.textPrimary
                        from: 0
                        to: 1439
                        stepSize: 30
                        editable: true
                        value: Shell.settings.values["appearance." + scheduleRow.modelData]
                        validator: RegularExpressionValidator {
                            regularExpression: /^(?:[01]\d|2[0-3]):[0-5]\d$/
                        }
                        textFromValue: value => String(Math.floor(value / 60)).padStart(2, "0") + ":" + String(value % 60).padStart(2, "0")
                        valueFromText: text => {
                            const parts = text.split(":");
                            return Number(parts[0]) * 60 + Number(parts[1]);
                        }
                        onValueModified: {
                            const other = scheduleRow.modelData === "dayStart" ? "nightStart" : "dayStart";
                            if (value !== Shell.settings.values["appearance." + other])
                                Shell.settings.setValue("appearance." + scheduleRow.modelData, value);
                        }
                    }
                }
            }
        }
        Label {
            visible: Shell.appearance.enabled
            text: I18n.t(Shell.appearance.busy ? "settings.appearance.syncing" : Shell.appearance.applicationThemeReady ? "settings.appearance.synced" : "settings.appearance.sync-partial")
            font: Tokens.caption
            color: Tokens.textSecondary
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        OwoButton {
            visible: Shell.appearance.enabled && !Shell.appearance.busy && !Shell.appearance.applicationThemeReady
            text: I18n.t("settings.appearance.retry-sync")
            onClicked: Shell.appearance.retry()
        }
    }
    WallpaperEffectsSettingsContent {
        Layout.fillWidth: true
        onViewRequested: view => root.viewRequested(view)
    }
    Section {
        title: I18n.t("settings.appearance.feel")
        Label {
            text: I18n.t("shell.effects.motion")
            font: Tokens.label
            color: Tokens.textSecondary
        }
        SelectionGroup {
            objectName: "appearanceMotionChoice"
            Layout.fillWidth: true
            model: [I18n.t("common.reduced"), I18n.t("common.normal"), I18n.t("common.expressive"), I18n.t("lab.motion.fast")]
            currentIndex: Shell.scenes.current.visual.motion
            Accessible.name: I18n.t("shell.effects.motion")
            onActivated: index => Shell.scenes.customize("motion", index)
        }
        Label {
            text: I18n.t("lab.density")
            font: Tokens.label
            color: Tokens.textSecondary
        }
        SelectionGroup {
            Layout.fillWidth: true
            model: [I18n.t("lab.density.comfortable"), I18n.t("lab.density.balanced"), I18n.t("lab.density.dense")]
            currentIndex: Tokens.densityMode
            Accessible.name: I18n.t("lab.density")
            onActivated: index => Shell.scenes.customize("density", index)
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            OwoSwitch {
                Layout.fillWidth: true
                objectName: "appearanceTransparency"
                text: I18n.t("shell.effects.transparency")
                checked: Shell.scenes.current.visual.transparency
                onToggled: requested => Shell.scenes.customize("transparency", requested)
            }
            OwoSwitch {
                Layout.fillWidth: true
                objectName: "appearanceShadows"
                text: I18n.t("shell.effects.shadows")
                checked: Shell.scenes.current.visual.shadows
                onToggled: requested => Shell.scenes.customize("shadows", requested)
            }
        }
        OwoSelect {
            id: appearanceBlurQuality
            objectName: "appearanceBlurQuality"
            Layout.fillWidth: true
            model: [I18n.t("common.off"), I18n.t("common.low"), I18n.t("common.medium"), I18n.t("common.high")]
            currentIndex: Shell.scenes.current.visual.blurEnabled ? Shell.scenes.current.visual.blurQuality : 0
            Accessible.name: I18n.t("shell.scene.blur.accessible")
            onActivated: index => {
                Shell.scenes.setBlurQuality(index);
                appearanceBlurQuality.currentIndex = Qt.binding(() => Shell.scenes.current.visual.blurEnabled ? Shell.scenes.current.visual.blurQuality : 0);
            }
        }
    }
    Section {
        title: I18n.t("shell.effects.accent")
        SelectionGroup {
            Layout.fillWidth: true
            model: [I18n.t("common.auto"), I18n.t("shell.effects.teal"), I18n.t("shell.effects.lilac"), I18n.t("shell.effects.apricot")]
            currentIndex: ["auto", "teal", "lilac", "apricot"].indexOf(Tokens.accentChoice)
            Accessible.name: I18n.t("shell.effects.accent")
            onActivated: index => Shell.settings.setValue("appearance.accent", ["auto", "teal", "lilac", "apricot"][index])
        }
    }
    Section {
        title: I18n.t("settings.clock.title")
        ClockFontControls {
            showHeading: false
        }
    }
    Section {
        title: I18n.t("settings.appearance.window-title")
        RowLayout {
            Layout.fillWidth: true
            Label {
                text: I18n.t("settings.appearance.window-radius")
                font: Tokens.body
                color: Tokens.textPrimary
                Layout.fillWidth: true
            }
            OwoSelect {
                id: windowCornerRadius
                objectName: "windowCornerRadius"
                readonly property var radii: [0, 8, 12, 16, 20, 24, 32]
                model: radii.map(radius => radius + " px")
                currentIndex: radii.indexOf(Shell.settings.values["appearance.windowRadius"])
                enabled: Shell.appearance.frameAvailable
                onActivated: index => {
                    Shell.settings.setValue("appearance.windowRadius", radii[index]);
                    windowCornerRadius.currentIndex = Qt.binding(() => radii.indexOf(Shell.settings.values["appearance.windowRadius"]));
                }
            }
        }
        OwoSwitch {
            objectName: "windowFocusBorder"
            Layout.fillWidth: true
            text: I18n.t("settings.appearance.focus-border")
            enabled: Shell.appearance.frameAvailable
            checked: Shell.settings.values["appearance.focusBorder"] === true
            onToggled: requested => Shell.settings.setValue("appearance.focusBorder", requested)
        }
        Label {
            visible: !Shell.appearance.frameAvailable
            text: I18n.t("settings.appearance.windows-unavailable")
            font: Tokens.caption
            color: Tokens.textSecondary
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
    }
    OwoButton {
        objectName: "appearanceResetScene"
        text: I18n.t("shell.scene.reset")
        onClicked: Shell.scenes.resetCurrent()
    }
    FileDialog {
        id: wallpaperDialog
        objectName: "wallpaperDialog"
        title: I18n.t("wallpaper.import")
        parentWindow: root.Window.window
        nameFilters: [I18n.t("wallpaper.image-filter")]
        onRejected: root.returnFromWallpaperPicker()
        onAccepted: {
            root.returnFromWallpaperPicker();
            Shell.importWallpaper(selectedFile);
        }
    }
}
