// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Owo.Visuals
import Owo.Controls
import KLDE.Backends

FocusScope {
    id: root
    objectName: "welcomeFlow"
    property int pageIndex: 0
    signal finished

    readonly property var pageIds: ["language", "welcome", "appearance", "input", "window", "ready"]
    readonly property int pageCount: pageIds.length
    readonly property int currentPage: Math.max(0, Math.min(pageIndex, pageCount - 1))
    readonly property string pageId: pageIds[currentPage]
    readonly property var visual: Shell.scenes.current.visual
    readonly property string activeWorkspace: Shell.windowManager.activeWorkspace
    readonly property var workspace: Shell.windowManager.workspaces.find(row => row.id === activeWorkspace)
    readonly property bool canSetLayout: !!workspace && Shell.windowManager.capabilities.workspaceLayouts === true

    function chooseLanguage(locale: string, voice: string): void {
        Shell.language.setLocale(locale);
        Shell.language.setVoice(voice);
    }

    function next(): void {
        if (currentPage < pageCount - 1)
            pageIndex = currentPage + 1;
        else
            finished();
    }

    onCurrentPageChanged: {
        if (pageId === "input")
            Shell.input.refresh();
        Qt.callLater(() => pageScroll.contentY = 0);
    }

    Rectangle {
        anchors.fill: parent
        color: Tokens.background
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: root.width < 600 ? Tokens.space16 : Tokens.space32
        spacing: Tokens.space16

        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space12
            Glyph {
                Layout.preferredWidth: 36
                Layout.preferredHeight: 36
            }
            Label {
                text: "Hello, owo"
                font: Tokens.title
                color: Tokens.textPrimary
                Layout.fillWidth: true
                Accessible.role: Accessible.Heading
            }
            Label {
                text: I18n.t("welcome.progress").arg(root.currentPage + 1).arg(root.pageCount)
                font: Tokens.caption
                color: Tokens.textSecondary
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Tokens.surface
            radius: Tokens.radiusXL

            Flickable {
                id: pageScroll
                anchors.fill: parent
                anchors.margins: root.width < 600 ? Tokens.space16 : Tokens.space24
                clip: true
                contentWidth: width
                contentHeight: Math.max(height, pageLoader.height)
                flickableDirection: Flickable.VerticalFlick
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}

                Loader {
                    id: pageLoader
                    width: Math.min(740, pageScroll.width - Tokens.space12)
                    x: (pageScroll.width - width) / 2
                    y: Math.max(0, (pageScroll.height - height) / 2)
                    sourceComponent: [languagePage, welcomePage, appearancePage, inputPage, windowPage, readyPage][root.currentPage]
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            OwoButton {
                objectName: "welcomeSkip"
                visible: root.pageId !== "ready"
                text: I18n.t("welcome.close")
                variant: "text"
                onClicked: root.finished()
            }
            Item { Layout.fillWidth: true }
            OwoButton {
                objectName: "welcomeBack"
                visible: root.currentPage > 0
                text: I18n.t("welcome.back")
                onClicked: root.pageIndex = root.currentPage - 1
            }
            OwoButton {
                objectName: root.pageId === "language" ? "welcomeLanguageContinue" : "welcomeNext"
                emphasized: true
                text: root.pageId === "welcome" ? I18n.t("welcome.get-started")
                    : root.pageId === "ready" ? I18n.t("welcome.done") : I18n.t("welcome.continue")
                onClicked: root.next()
            }
        }
    }

    component PageTitle: Label {
        Layout.fillWidth: true
        font: Tokens.headline
        color: Tokens.textPrimary
        wrapMode: Text.WordWrap
        Accessible.role: Accessible.Heading
    }

    component PageDescription: Label {
        Layout.fillWidth: true
        font: Tokens.body
        color: Tokens.textSecondary
        wrapMode: Text.WordWrap
    }

    component ChoiceButton: OwoButton {
        Layout.fillWidth: true
        checkable: true
        emphasized: checked
        Accessible.role: Accessible.RadioButton
        Accessible.checkable: true
        Accessible.checked: checked
    }

    Component {
        id: languagePage
        ColumnLayout {
            spacing: Tokens.space12
            PageTitle {
                objectName: "welcomeLanguageTitle"
                text: I18n.t("welcome.language.bootstrap")
            }
            PageDescription { text: I18n.t("welcome.language.hello-detail") }
            Repeater {
                model: [
                    {name: "welcomeChinese", label: "简体中文", locale: "zh_CN", voice: "standard"},
                    {name: "welcomeCuteChinese", label: "简体中文 · 可爱", locale: "zh_CN", voice: "cute"},
                    {name: "welcomeEnglish", label: "English", locale: "en", voice: "standard"}
                ]
                delegate: ChoiceButton {
                    id: languageOption
                    required property var modelData
                    objectName: modelData.name
                    text: modelData.label
                    readonly property bool chosen: Shell.language.locale === modelData.locale &&
                        (modelData.locale === "en" || Shell.language.voice === modelData.voice)
                    checked: chosen
                    onToggled: checked = Qt.binding(() => languageOption.chosen)
                    onClicked: root.chooseLanguage(modelData.locale, modelData.voice)
                }
            }
        }
    }

    Component {
        id: welcomePage
        RowLayout {
            spacing: Tokens.space16
            ColumnLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                spacing: Tokens.space12
                PageTitle { text: I18n.t("welcome.title") }
                PageDescription {
                    objectName: "welcomeIntro"
                    lineHeight: 1.35
                    text: I18n.t(Shell.language.locale === "zh_CN" && Shell.language.voice === "cute"
                        ? "welcome.hello.cute-intro" : "welcome.hello.intro")
                }
            }
            Image {
                Layout.preferredWidth: Math.min(300, root.width * 0.4)
                Layout.preferredHeight: Math.min(260, root.width * 0.34)
                source: Assets.root + "branding/owode-logo.png"
                sourceSize.width: 600
                fillMode: Image.PreserveAspectFit
            }
        }
    }

    Component {
        id: appearancePage
        ColumnLayout {
            spacing: Tokens.space12
            readonly property var themes: ["light", "dark", "auto"]
            id: appearance
            PageTitle { text: I18n.t("welcome.appearance.title") }
            PageDescription { text: I18n.t("welcome.hello.appearance") }
            Repeater {
                model: appearance.themes
                delegate: ChoiceButton {
                    required property string modelData
                    objectName: "welcomeTheme-" + modelData
                    text: I18n.t("common." + modelData)
                    checked: root.visual.theme === modelData
                    onToggled: checked = Qt.binding(() => root.visual.theme === modelData)
                    onClicked: Shell.scenes.customize("theme", modelData)
                }
            }
            OwoSwitch {
                objectName: "welcomeReducedMotion"
                Layout.fillWidth: true
                text: I18n.t("welcome.reduced-motion")
                checked: root.visual.motion === 0
                onToggled: requested => Shell.scenes.customize("motion", requested ? 0 : 2)
            }
        }
    }

    Component {
        id: inputPage
        ColumnLayout {
            spacing: Tokens.space12
            PageTitle { text: I18n.t("welcome.input.title") }
            PageDescription {
                text: I18n.t(Shell.input.simulated || Shell.input.switchingSupported
                    ? "welcome.hello.input" : "welcome.hello.input-unavailable")
            }
            Repeater {
                model: Shell.input.methods
                delegate: ChoiceButton {
                    required property var modelData
                    objectName: "welcomeInput-" + modelData.id
                    text: modelData.name || I18n.t(modelData.labelId)
                    enabled: Shell.input.simulated || Shell.input.switchingSupported
                    checked: Shell.input.currentId === modelData.id
                    onToggled: checked = Qt.binding(() => Shell.input.currentId === modelData.id)
                    onClicked: Shell.input.simulated ? Shell.input.selectPreview(modelData.id) : Shell.input.requestSwitch(modelData.id)
                }
            }
        }
    }

    Component {
        id: windowPage
        ColumnLayout {
            spacing: Tokens.space12
            PageTitle { text: I18n.t("welcome.window.title") }
            PageDescription {
                text: I18n.t(root.canSetLayout ? "welcome.hello.workspace" : "settings.workspaces.unsupported")
            }
            GridLayout {
                Layout.fillWidth: true
                columns: width >= 550 ? 2 : 1
                columnSpacing: Tokens.space16
                rowSpacing: Tokens.space12
                LayoutChoice {
                    objectName: "welcomeLayout-0"
                    mode: WindowManagerBackend.Floating
                    text: I18n.t("shell.workspace.floating")
                    description: I18n.t("welcome.layout.floating")
                }
                LayoutChoice {
                    objectName: "welcomeLayout-1"
                    mode: WindowManagerBackend.ClassicTiling
                    text: I18n.t("shell.workspace.tiled")
                    description: I18n.t("welcome.layout.tiling")
                }
            }
        }
    }

    component LayoutChoice: ChoiceButton {
        id: option
        required property int mode
        required property string description
        Layout.minimumWidth: 0
        Layout.preferredWidth: 1
        Layout.preferredHeight: 226
        buttonHeight: 226
        shape: "square"
        horizontalPadding: Tokens.space16
        verticalPadding: Tokens.space16
        useCustomContent: true
        enabled: root.canSetLayout
        variant: "outlined"
        backgroundColor: checked ? Tokens.primaryContainer : Tokens.surfaceContainer
        textColor: Tokens.textPrimary
        border.color: checked ? Tokens.primary : Tokens.outline
        border.width: checked ? 2 : 1
        checked: root.workspace?.layout === mode
        Accessible.description: description
        onToggled: checked = Qt.binding(() => root.workspace?.layout === option.mode)
        onClicked: Shell.windowManager.setWorkspaceLayout(root.activeWorkspace, mode)
        onHoveredChanged: {
            if (hovered)
                demo.replay();
        }
        onVisualFocusChanged: {
            if (visualFocus)
                demo.replay();
        }

        contentItem: ColumnLayout {
            spacing: Tokens.space8
            LayoutDemo {
                id: demo
                Layout.fillWidth: true
                Layout.fillHeight: true
                tiled: option.mode === WindowManagerBackend.ClassicTiling
            }
            RowLayout {
                Layout.fillWidth: true
                Label {
                    Layout.fillWidth: true
                    text: option.text
                    color: option.contentColor
                    font: Tokens.title
                }
                Glyph {
                    visible: option.checked
                    name: "check"
                    Layout.preferredWidth: Tokens.iconS
                    Layout.preferredHeight: Tokens.iconS
                }
            }
            Label {
                Layout.fillWidth: true
                text: option.description
                color: Tokens.textSecondary
                font: Tokens.caption
                wrapMode: Text.WordWrap
            }
        }
    }

    component LayoutDemo: Rectangle {
        id: stage
        required property bool tiled
        property real progress: 1
        radius: Tokens.radiusM
        color: Tokens.background
        clip: true
        Accessible.ignored: true

        function replay(): void {
            if (visible && !Tokens.reducedMotion)
                moveWindows.restart();
        }

        Component.onCompleted: replay()
        onVisibleChanged: {
            if (!visible) {
                moveWindows.stop();
                progress = 1;
            }
        }
        Connections {
            target: Tokens
            function onReducedMotionChanged(): void {
                if (Tokens.reducedMotion) {
                    moveWindows.stop();
                    stage.progress = 1;
                }
            }
        }
        SequentialAnimation {
            id: moveWindows
            PropertyAction { target: stage; property: "progress"; value: 0 }
            PauseAnimation { duration: 260 }
            NumberAnimation {
                target: stage
                property: "progress"
                to: 1
                duration: 680
                easing.type: Easing.InOutCubic
            }
        }

        Repeater {
            model: 2
            delegate: Rectangle {
                id: sample
                required property int index
                readonly property bool second: index === 1
                function travel(start: real, end: real): real {
                    return start + (end - start) * stage.progress;
                }
                x: stage.width * travel(second ? 0.38 : 0.15,
                    stage.tiled ? (second ? 0.515 : 0.07) : (second ? 0.41 : 0.10))
                y: stage.height * travel(second ? 0.37 : 0.19,
                    stage.tiled ? 0.13 : (second ? 0.25 : 0.15))
                width: stage.width * travel(second ? 0.49 : 0.48, stage.tiled ? 0.415 : (second ? 0.48 : 0.52))
                height: stage.height * travel(second ? 0.48 : 0.52, stage.tiled ? 0.74 : (second ? 0.59 : 0.53))
                radius: Tokens.radiusS
                color: second ? Tokens.surfaceVariant : Tokens.primaryContainer
                border.color: second ? Tokens.secondary : Tokens.primary
                border.width: 1
                Rectangle {
                    x: Tokens.space8
                    y: Tokens.space8
                    width: parent.width - Tokens.space16
                    height: 4
                    radius: 2
                    color: sample.border.color
                }
                Rectangle {
                    x: Tokens.space8
                    y: Tokens.space24
                    width: parent.width * 0.42
                    height: 3
                    radius: 2
                    color: sample.border.color
                    opacity: 0.48
                }
            }
        }
    }

    Component {
        id: readyPage
        ColumnLayout {
            spacing: Tokens.space12
            PageTitle { text: I18n.t("welcome.ready.title") }
            PageDescription { text: I18n.t("welcome.hello.ready") }
        }
    }
}
