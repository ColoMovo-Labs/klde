// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import Owo.Visuals
import Owo.Controls
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import KLDE.Backends

// One settings surface for every owoDE preference. The pages reuse the panel
// contents that previously lived in separate popups.
ShellPopup {
    id: root
    objectName: "settingsCenter"
    signal viewRequested(string view)
    property bool standalone: false
    property string page: "appearance"
    readonly property var pages: [
        {
            id: "appearance",
            icon: "sun"
        },
        {
            id: "desktop",
            icon: "grid"
        },
        {
            id: "ribbon",
            icon: "list"
        },
        {
            id: "extensions",
            icon: "apps"
        },
        {
            id: "workspaces",
            icon: "overview"
        },
        {
            id: "shortcuts",
            icon: "terminal"
        },
        {
            id: "displays",
            icon: "display"
        },
        {
            id: "network",
            icon: "wifi"
        },
        {
            id: "sound",
            icon: "volume"
        },
        {
            id: "language",
            icon: "globe"
        },
        {
            id: "power",
            icon: "leaf"
        },
        {
            id: "weather",
            icon: "weather"
        },
        {
            id: "android",
            icon: "smartphone"
        },
        {
            id: "updates",
            icon: "update"
        },
        {
            id: "about",
            icon: "info"
        }
    ]
    readonly property int pageIndex: Math.max(0, pages.findIndex(entry => entry.id === page))
    function openPage(id: string): void {
        if (pages.some(entry => entry.id === id))
            page = id;
    }
    function step(delta: int): void {
        page = pages[(pageIndex + delta + pages.length) % pages.length].id;
    }
    // Moves keyboard focus from the category list into the current page.
    function focusPage(): void {
        const first = firstFocusable(pageLoader.item);
        if (first)
            first.forceActiveFocus(Qt.TabFocusReason);
    }
    function firstFocusable(item: Item): Item {
        if (!item || !item.visible || !item.enabled)
            return null;
        if (item.activeFocusOnTab)
            return item;
        for (const child of item.children) {
            const found = firstFocusable(child);
            if (found)
                return found;
        }
        return null;
    }
    modal: !standalone
    closePolicy: standalone ? Popup.CloseOnEscape : Popup.CloseOnEscape | Popup.CloseOnPressOutside
    padding: 12
    width: standalone && parent ? parent.width : Math.min(Tokens.settingsCenterWidth, parent ? parent.width - Tokens.space32 : Tokens.settingsCenterWidth)
    height: standalone && parent ? parent.height : Math.min(Tokens.settingsCenterHeight, parent ? Math.max(320, parent.height - Tokens.space32) : Tokens.settingsCenterHeight)
    background: Rectangle {
        radius: 32
        color: Tokens.surfaceContainer
    }
    onOpened: navigation.forceActiveFocus()
    onPageChanged: {
        // Look the index up here: the pageIndex binding may not have been
        // re-evaluated yet when this handler runs.
        navigation.currentIndex = Math.max(0, pages.findIndex(entry => entry.id === page));
        pageScroll.ScrollBar.vertical.position = 0;
        if (!Tokens.reducedMotion)
            pageReveal.restart();
    }
    contentItem: RowLayout {
        spacing: Tokens.space16
        // Ctrl+Tab / Ctrl+Shift+Tab and Ctrl+PageDown / Ctrl+PageUp switch
        // pages from anywhere inside the settings center.
        Shortcut {
            sequences: ["Ctrl+Tab", "Ctrl+PgDown"]
            enabled: root.opened
            onActivated: root.step(1)
        }
        Shortcut {
            sequences: ["Ctrl+Shift+Tab", "Ctrl+PgUp"]
            enabled: root.opened
            onActivated: root.step(-1)
        }
        ColumnLayout {
            Layout.preferredWidth: root.width < 760 ? Math.max(168, Math.round(root.width * 0.27)) : Tokens.settingsNavWidth
            Layout.fillHeight: true
            spacing: Tokens.space16
            Label {
                id: navigationTitle
                objectName: "settingsNavigationTitle"
                Layout.fillWidth: true
                // Popup padding is 12: these margins give 32px from its edge.
                Layout.topMargin: 20
                Layout.leftMargin: 20
                text: I18n.t("settings.title")
                font: Tokens.headline
                color: Tokens.textPrimary
                elide: Text.ElideRight
                Accessible.role: Accessible.Heading
            }
            ListView {
                id: navigation
                objectName: "settingsNavigation"
                Layout.fillWidth: true
                Layout.fillHeight: true
                model: root.pages
                clip: true
                focus: true
                activeFocusOnTab: true
                keyNavigationEnabled: true
                boundsBehavior: Flickable.StopAtBounds
                spacing: 4
                highlightMoveDuration: Tokens.springSpatial.duration
                highlightMoveVelocity: -1
                highlightResizeDuration: 0
                Accessible.role: Accessible.PageTabList
                Accessible.name: I18n.t("settings.title")
                onCurrentIndexChanged: {
                    if (currentIndex >= 0)
                        root.page = root.pages[currentIndex].id;
                }
                Component.onCompleted: currentIndex = root.pageIndex
                Keys.onRightPressed: root.focusPage()
                Keys.onReturnPressed: root.focusPage()
                Keys.onEnterPressed: root.focusPage()
                ScrollBar.vertical: ScrollBar {
                    policy: ScrollBar.AsNeeded
                }
                highlight: Rectangle {
                    radius: Tokens.radiusPill
                    color: Tokens.primaryContainer
                    border.width: navigation.activeFocus ? Tokens.space2 : 0
                    border.color: Tokens.primary
                }
                delegate: ItemDelegate {
                    id: entry
                    required property var modelData
                    required property int index
                    objectName: "settingsPage-" + modelData.id
                    width: ListView.view.width
                    height: Math.max(52, Tokens.controlHeight)
                    leftPadding: 20
                    rightPadding: 16
                    focusPolicy: Qt.NoFocus
                    text: I18n.t("settings.page." + modelData.id)
                    Accessible.role: Accessible.PageTab
                    Accessible.name: text
                    Accessible.selected: ListView.isCurrentItem
                    onClicked: {
                        navigation.currentIndex = index;
                        navigation.forceActiveFocus();
                    }
                    background: Rectangle {
                        radius: Tokens.radiusPill
                        color: entry.hovered && !entry.ListView.isCurrentItem ? Tokens.surfaceContainer : "transparent"
                    }
                    contentItem: RowLayout {
                        spacing: 16
                        Icon {
                            name: entry.modelData.icon
                            tintColor: entry.ListView.isCurrentItem ? Tokens.primary : Tokens.iconTint
                            width: 22
                            height: 22
                            Layout.preferredWidth: 22
                            Layout.preferredHeight: 22
                        }
                        Label {
                            text: entry.text
                            font: entry.ListView.isCurrentItem ? Tokens.label : Tokens.body
                            color: Tokens.textPrimary
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }
                }
            }
        }
        Pane {
            Layout.fillWidth: true
            Layout.fillHeight: true
            padding: 24
            topPadding: 20
            background: Rectangle {
                radius: 24
                color: Tokens.surface
            }
            contentItem: ColumnLayout {
                // Keep the settings scroll/card top unchanged after title alignment.
                spacing: Tokens.space16 + 4
                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        objectName: "settingsHeadline"
                        Layout.alignment: Qt.AlignTop
                        text: I18n.t("settings.page." + root.page)
                        font: Tokens.headline
                        color: Tokens.textPrimary
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                        Accessible.role: Accessible.Heading
                    }
                    ShellIconButton {
                        objectName: "settingsClose"
                        iconName: "close"
                        text: I18n.t("settings.close")
                        onClicked: root.close()
                    }
                }
                ScrollView {
                    id: pageScroll
                    objectName: "settingsPageScroll"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    contentWidth: availableWidth
                    clip: true
                    Flickable {
                        id: pageFlickable
                        contentWidth: width
                        contentHeight: pageHost.implicitHeight
                        boundsBehavior: Flickable.StopAtBounds
                        clip: true
                        Item {
                            id: pageHost
                            width: pageFlickable.width
                            implicitHeight: pageLoader.implicitHeight
                            Loader {
                                id: pageLoader
                                objectName: "settingsPageLoader"
                                width: parent.width
                                sourceComponent: {
                                    switch (root.page) {
                                    case "desktop":
                                        return desktopPage;
                                    case "ribbon":
                                        return ribbonPage;
                                    case "extensions":
                                        return extensionsPage;
                                    case "workspaces":
                                        return workspacesPage;
                                    case "shortcuts":
                                        return shortcutsPage;
                                    case "displays":
                                        return displaysPage;
                                    case "network":
                                        return networkPage;
                                    case "sound":
                                        return soundPage;
                                    case "language":
                                        return languagePage;
                                    case "power":
                                        return powerPage;
                                    case "weather":
                                        return weatherPage;
                                    case "android":
                                        return androidPage;
                                    case "updates":
                                        return updatesPage;
                                    case "about":
                                        return aboutPage;
                                    }
                                    return appearancePage;
                                }
                            }
                            ParallelAnimation {
                                id: pageReveal
                                NumberAnimation {
                                    target: pageLoader
                                    property: "opacity"
                                    from: 0
                                    to: 1
                                    duration: Tokens.springEffects.duration
                                    easing.type: Easing.BezierSpline
                                    easing.bezierCurve: Tokens.springEffects.curve
                                }
                                NumberAnimation {
                                    target: pageLoader
                                    property: "y"
                                    from: Tokens.space16
                                    to: 0
                                    duration: Tokens.springSpatial.duration
                                    easing.type: Easing.BezierSpline
                                    easing.bezierCurve: Tokens.springSpatial.curve
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    Component {
        id: appearancePage
        VisualSettingsContent {
            onLanguageInputRequested: root.openPage("language")
            onViewRequested: view => root.viewRequested(view)
        }
    }
    Component {
        id: desktopPage
        ColumnLayout {
            id: desktopColumn
            readonly property var dockModes: ["smart", "reserve", "hidden"]
            property bool logoImportFailed: false
            spacing: Tokens.space16
            SettingsSection {
                title: I18n.t("settings.dock.title")
                Label {
                    text: I18n.t("settings.dock.mode")
                    font: Tokens.label
                    color: Tokens.textSecondary
                }
                OwoSelect {
                    id: settingsDockMode
                    objectName: "settingsDockMode"
                    Layout.fillWidth: true
                    model: desktopColumn.dockModes.map(mode => I18n.t("settings.dock.mode." + mode))
                    currentIndex: desktopColumn.dockModes.indexOf(Shell.settings.values["dock.mode"])
                    Accessible.name: I18n.t("settings.dock.mode")
                    onActivated: index => {
                        Shell.settings.setValue("dock.mode", desktopColumn.dockModes[index]);
                        settingsDockMode.currentIndex = Qt.binding(() => desktopColumn.dockModes.indexOf(Shell.settings.values["dock.mode"]));
                    }
                }
                Label {
                    text: I18n.t("settings.dock.help." + Shell.settings.values["dock.mode"])
                    font: Tokens.caption
                    color: Tokens.textSecondary
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
                Label {
                    text: I18n.t("settings.dock.logo")
                    font: Tokens.label
                    color: Tokens.textSecondary
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: Tokens.space8
                    Rectangle {
                        implicitWidth: Tokens.controlHeight
                        implicitHeight: Tokens.controlHeight
                        radius: Tokens.radiusL
                        color: Tokens.surfaceElevated
                        Accessible.ignored: true
                        Glyph {
                            visible: !(Shell.settings.values["dock.logoSource"] || "") || dockLogoPreview.status === Image.Error
                            anchors.centerIn: parent
                            name: "klde"
                            width: Tokens.iconL
                            height: Tokens.iconL
                        }
                        Image {
                            id: dockLogoPreview
                            anchors.centerIn: parent
                            width: Tokens.iconL
                            height: Tokens.iconL
                            source: Shell.settings.values["dock.logoSource"] || ""
                            visible: source.toString().length > 0 && status !== Image.Error
                            fillMode: Image.PreserveAspectFit
                            sourceSize.width: width
                            sourceSize.height: height
                        }
                    }
                    OwoButton {
                        objectName: "importDockLogo"
                        text: I18n.t("settings.dock.logo.import")
                        emphasized: true
                        enabled: Shell.settings.persistent
                        onClicked: logoDialog.open()
                    }
                    OwoButton {
                        objectName: "resetDockLogo"
                        text: I18n.t("settings.dock.logo.reset")
                        enabled: !!Shell.settings.values["dock.logoSource"]
                        onClicked: Shell.settings.reset("dock.logoSource")
                    }
                }
                Label {
                    visible: desktopColumn.logoImportFailed
                    text: I18n.t("settings.dock.logo.error")
                    color: Tokens.error
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
                FileDialog {
                    id: logoDialog
                    title: I18n.t("settings.dock.logo.import")
                    options: FileDialog.DontUseNativeDialog
                    nameFilters: ["Images (*.png *.jpg *.jpeg *.webp *.svg)"]
                    onAccepted: desktopColumn.logoImportFailed = !Shell.settings.importDockLogo(selectedFile)
                }
            }
            SettingsSection {
                title: I18n.t("settings.page.desktop")
                OwoSwitch {
                    Layout.fillWidth: true
                    objectName: "settingsDesktopIcons"
                    text: I18n.t("settings.desktop.icons")
                    checked: Shell.settings.values["desktop.iconsEnabled"] !== false
                    onToggled: requested => Shell.settings.setValue("desktop.iconsEnabled", requested)
                }
                OwoSwitch {
                    Layout.fillWidth: true
                    objectName: "settingsDesktopDrawer"
                    text: I18n.t("settings.desktop.drawer")
                    checked: Shell.settings.values["desktop.drawerEnabled"] !== false
                    onToggled: requested => Shell.settings.setValue("desktop.drawerEnabled", requested)
                }
                OwoSwitch {
                    Layout.fillWidth: true
                    objectName: "settingsAmbient"
                    text: I18n.t("settings.desktop.ambient")
                    checked: Shell.state.snapshot.appearance.ambient
                    onToggled: requested => Shell.state.requestValue("appearance.ambient", requested)
                }
                OwoButton {
                    text: I18n.t("settings.desktop.open-extensions")
                    onClicked: root.openPage("extensions")
                }
            }
        }
    }
    Component {
        id: extensionsPage
        ExtensionsSettingsContent {
            onOpenAppearanceRequested: root.openPage("appearance")
            onOpenLanguageRequested: root.openPage("language")
            onOpenFileDrawerRequested: {
                root.close();
                root.viewRequested("file-drawer");
            }
        }
    }
    Component {
        id: ribbonPage
        RibbonSettingsContent {}
    }
    Component {
        id: workspacesPage
        WorkspaceSettingsContent {}
    }
    Component {
        id: shortcutsPage
        ShortcutSettingsContent {}
    }
    Component {
        id: displaysPage
        DisplaySettingsContent {}
    }
    Component {
        id: networkPage
        NetworkSettingsContent {}
    }
    Component {
        id: soundPage
        SoundSettingsContent {}
    }
    Component {
        id: languagePage
        LanguageInputSettingsContent {
            onCandidateRequested: root.viewRequested("input-candidate")
        }
    }
    Component {
        id: powerPage
        PowerSettingsContent {}
    }
    Component {
        id: weatherPage
        WeatherSettingsContent {}
    }
    Component {
        id: androidPage
        WaydroidSettingsContent {}
    }
    Component {
        id: updatesPage
        UpdatesSettingsContent {}
    }
    Component {
        id: aboutPage
        AboutSettingsContent {
            onUpdatesRequested: root.openPage("updates")
        }
    }
}
