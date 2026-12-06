// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import Owo.Visuals
import Owo.Controls
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

LabPanel {
    id: root
    objectName: "temporalDetail"
    heading: I18n.t("temporal.title")
    subtitle: Shell.time.reading.mock ? I18n.t("temporal.mock") : ""
    signal studyRequested
    signal weatherRequested
    signal screenshotRequested
    property int monthOffset: 0
    property bool agentExpanded: false
    property date liveClock: new Date()
    readonly property var media: Shell.state.snapshot.media
    readonly property date currentDate: new Date(Shell.time.reading.dateTime)
    readonly property date visibleMonth: new Date(currentDate.getFullYear(), currentDate.getMonth() + monthOffset, 1)
    readonly property var activeAgents: Shell.agentSessions || []
    readonly property var primaryAgent: activeAgents.length > 0 ? activeAgents[0] : null
    readonly property string liveSecondsText: {
        if (!Shell.time.reading.mock)
            return Qt.formatTime(liveClock, "HH:mm:ss");
        const raw = Shell.time.reading.dateTime || "";
        const tIdx = raw.indexOf("T");
        if (tIdx >= 0 && raw.length >= tIdx + 9)
            return raw.slice(tIdx + 1, tIdx + 9);
        return (Shell.time.reading.timeText || "08:30") + ":00";
    }
    onAboutToShow: monthOffset = 0
    onOpened: {
        liveClock = new Date();
        Shell.watchMediaProgress(true);
    }
    onClosed: Shell.watchMediaProgress(false)
    Timer {
        interval: 1000
        repeat: true
        running: root.opened && !Shell.time.reading.mock && !Shell.smokeTest && !Tokens.reducedMotion
        onTriggered: root.liveClock = new Date()
    }

    // 1. Live Clock + Weather & YunShuang Screenshot Strip
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: clockRow.implicitHeight + Tokens.space24
        radius: Tokens.radiusXL
        color: Tokens.surfaceContainer
        RowLayout {
            id: clockRow
            anchors.fill: parent
            anchors.margins: Tokens.space12
            spacing: Tokens.space12
            ColumnLayout {
                Layout.fillWidth: true
                spacing: Tokens.space2
                Label {
                    objectName: "temporalLiveClock"
                    text: root.liveSecondsText
                    font.family: Tokens.display.family
                    font.pixelSize: 28
                    font.weight: Font.DemiBold
                    color: Tokens.textPrimary
                }
                Label {
                    text: I18n.date(Shell.time.reading.dateTime, false) + " · " + I18n.t("temporal.season." + Shell.time.reading.season)
                    font: Tokens.caption
                    color: Tokens.textSecondary
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }
            ColumnLayout {
                spacing: Tokens.space6
                Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                OwoButton {
                    objectName: "temporalWeather"
                    Layout.fillWidth: true
                    text: Shell.weather.available ? I18n.t(Shell.weather.conditionId) + " · " + I18n.number(Shell.weather.temperature, 0) + "°" : I18n.t("lab.module.weather")
                    Accessible.description: Shell.weather.available ? I18n.t("lab.weather.settings") : I18n.t("friendly.weather.unavailable")
                    onClicked: root.weatherRequested()
                }
                OwoButton {
                    objectName: "temporalCaptureRegion"
                    Layout.fillWidth: true
                    implicitWidth: Math.max(108, captureRow.implicitWidth + horizontalPadding * 2)
                    useCustomContent: true
                    emphasized: true
                    Accessible.name: I18n.t("yunshuang.screenshot.title")
                    onClicked: root.screenshotRequested()
                    contentItem: RowLayout {
                        id: captureRow
                        spacing: Tokens.space6
                        Glyph {
                            name: "screenshot"
                            lightInk: !Tokens.darkMode
                            width: Tokens.iconS
                            height: Tokens.iconS
                            Layout.preferredWidth: Tokens.iconS
                            Layout.preferredHeight: Tokens.iconS
                            Accessible.ignored: true
                        }
                        Label {
                            text: I18n.t("yunshuang.screenshot.title")
                            textFormat: Text.PlainText
                            font: Tokens.label
                            color: ControlTheme.roles.onPrimary
                            Accessible.ignored: true
                        }
                    }
                }
            }
        }
    }

    // 2. Calendar Card
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: calendarCard.implicitHeight + Tokens.space24
        radius: Tokens.radiusXL
        color: Tokens.surfaceContainer
        ColumnLayout {
            id: calendarCard
            anchors.fill: parent
            anchors.margins: Tokens.space12
            spacing: Tokens.space6
            RowLayout {
                Layout.fillWidth: true
                ShellIconButton {
                    objectName: "temporalPreviousMonth"
                    iconName: Qt.application.layoutDirection === Qt.RightToLeft ? "next" : "previous"
                    text: I18n.t("temporal.calendar.previous")
                    onClicked: root.monthOffset -= 1
                }
                Label {
                    Layout.fillWidth: true
                    text: monthGrid.locale.toString(root.visibleMonth, I18n.t("temporal.calendar.month-format")) + (root.monthOffset !== 0 ? " · " + I18n.t("temporal.calendar.today") : "")
                    horizontalAlignment: Text.AlignHCenter
                    font: Tokens.title
                    color: root.monthOffset !== 0 ? Tokens.primary : Tokens.textPrimary
                    Accessible.name: root.monthOffset !== 0 ? I18n.t("temporal.calendar.today") : text
                    MouseArea {
                        anchors.fill: parent
                        enabled: root.monthOffset !== 0
                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: root.monthOffset = 0
                    }
                }
                ShellIconButton {
                    objectName: "temporalNextMonth"
                    iconName: Qt.application.layoutDirection === Qt.RightToLeft ? "previous" : "next"
                    text: I18n.t("temporal.calendar.next")
                    onClicked: root.monthOffset += 1
                }
            }
            DayOfWeekRow {
                Layout.fillWidth: true
                locale: monthGrid.locale
                font: Tokens.caption
                delegate: Label {
                    required property var model
                    text: model.shortName
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    font: Tokens.caption
                    color: Tokens.textSecondary
                    Accessible.name: model.longName
                }
            }
            MonthGrid {
                id: monthGrid
                objectName: "temporalMonthGrid"
                Layout.fillWidth: true
                Layout.preferredHeight: 6 * Tokens.space32
                locale: Qt.locale(Shell.language.locale)
                month: root.visibleMonth.getMonth()
                year: root.visibleMonth.getFullYear()
                delegate: Item {
                    id: cell
                    required property var model
                    readonly property bool isToday: model.date.getFullYear() === root.currentDate.getFullYear() && model.month === root.currentDate.getMonth() && model.day === root.currentDate.getDate()
                    Accessible.role: Accessible.StaticText
                    Accessible.name: monthGrid.locale.toString(model.date, Locale.LongFormat)
                    Rectangle {
                        anchors.centerIn: parent
                        width: Math.min(parent.width, parent.height) - Tokens.space4
                        height: width
                        radius: width / 2
                        visible: cell.isToday
                        color: Tokens.primary
                    }
                    Label {
                        anchors.centerIn: parent
                        font: Tokens.label
                        text: I18n.number(cell.model.day, 0)
                        color: cell.isToday ? Tokens.textOnPrimary : cell.model.month === monthGrid.month ? Tokens.textPrimary : Tokens.textSecondary
                        Accessible.ignored: true
                    }
                    Rectangle {
                        visible: !cell.isToday && cell.model.date.getDate() === root.currentDate.getDate() && cell.model.month === root.visibleMonth.getMonth() && Shell.todos.entries.length > 0
                        width: Tokens.space4
                        height: Tokens.space4
                        radius: width / 2
                        color: Tokens.accentApricot
                        anchors.bottom: parent.bottom
                        anchors.horizontalCenter: parent.horizontalCenter
                    }
                }
            }
        }
    }

    // 3. Expandable Agent Working Status Bar
    Rectangle {
        visible: root.primaryAgent !== null
        Layout.fillWidth: true
        implicitHeight: agentColumn.implicitHeight + Tokens.space16
        radius: Tokens.radiusL
        color: Tokens.surfaceContainerHigh
        border.width: Tokens.space1
        border.color: Qt.rgba(Tokens.accentLilac.r, Tokens.accentLilac.g, Tokens.accentLilac.b, 0.45)
        ColumnLayout {
            id: agentColumn
            anchors.fill: parent
            anchors.margins: Tokens.space8
            spacing: Tokens.space6
            RowLayout {
                Layout.fillWidth: true
                spacing: Tokens.space8
                Rectangle {
                    width: Tokens.space8
                    height: Tokens.space8
                    radius: width / 2
                    color: Tokens.accentApricot
                }
                Label {
                    Layout.fillWidth: true
                    text: root.primaryAgent ? I18n.t("yunshuang.agent.working").arg(root.primaryAgent.name).arg(root.primaryAgent.workspaceName) : I18n.t("yunshuang.agent.none")
                    font: Tokens.label
                    color: Tokens.textPrimary
                    elide: Text.ElideRight
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (root.primaryAgent) {
                                Shell.windowManager.activateWorkspace(root.primaryAgent.workspaceId);
                                root.close();
                            }
                        }
                    }
                }
                OwoButton {
                    objectName: "agentExpandButton"
                    text: I18n.t(root.agentExpanded ? "yunshuang.agent.collapse" : "yunshuang.agent.expand")
                    onClicked: root.agentExpanded = !root.agentExpanded
                }
            }
            Repeater {
                model: root.agentExpanded ? root.activeAgents : []
                delegate: RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: Tokens.space8
                    Label {
                        Layout.fillWidth: true
                        text: modelData.name + " · " + (modelData.task || modelData.workspaceId)
                        font: Tokens.caption
                        color: Tokens.textSecondary
                        elide: Text.ElideRight
                    }
                    OwoButton {
                        text: I18n.t("yunshuang.agent.jump").arg(modelData.workspaceName)
                        onClicked: {
                            Shell.windowManager.activateWorkspace(modelData.workspaceId);
                            root.close();
                        }
                    }
                }
            }
        }
    }

    // 4. Live MPRIS Media Player with Full-Card Drag-to-Seek
    Rectangle {
        id: mediaCard
        objectName: "temporalMedia"
        visible: !Shell.applications.preview && root.media.available
        Layout.fillWidth: true
        implicitHeight: mediaColumn.implicitHeight + Tokens.space24
        radius: Tokens.radiusXL
        activeFocusOnTab: visible && root.media.canSeek
        property int dragProgress: -1
        property string dragTrack: ""
        readonly property real fillProgress: root.media.progressKnown ? (dragProgress >= 0 ? dragProgress : root.media.progress) / 100 : 0
        readonly property color accent: root.media.artworkSeed || Tokens.primary
        readonly property color playedFill: Qt.tint(Tokens.surfaceContainer, Qt.alpha(accent, 0.28))
        readonly property color trackFill: Qt.tint(Tokens.surfaceContainer, Qt.alpha(accent, 0.08))
        border.width: activeFocus ? Tokens.space2 : 0
        border.color: Tokens.primary
        Accessible.role: root.media.canSeek ? Accessible.Slider : Accessible.Pane
        Accessible.name: I18n.t("temporal.media.position")
        Accessible.description: root.media.progressKnown ? I18n.number(root.media.progress, 0) + "%" : ""
        Keys.onLeftPressed: event => {
            if (root.media.canSeek)
                event.accepted = Shell.seekMedia(root.media.trackToken, Math.max(0, root.media.progress - 5));
        }
        Keys.onRightPressed: event => {
            if (root.media.canSeek)
                event.accepted = Shell.seekMedia(root.media.trackToken, Math.min(100, root.media.progress + 5));
        }
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop {
                position: 0
                color: mediaCard.fillProgress > 0 ? mediaCard.playedFill : mediaCard.trackFill
            }
            GradientStop {
                position: Math.max(0, mediaCard.fillProgress - 0.04)
                color: mediaCard.fillProgress > 0 ? mediaCard.playedFill : mediaCard.trackFill
            }
            GradientStop {
                position: Math.min(1, mediaCard.fillProgress + 0.04)
                color: mediaCard.trackFill
            }
            GradientStop {
                position: 1
                color: mediaCard.trackFill
            }
        }
        MouseArea {
            anchors.fill: parent
            enabled: root.media.canSeek
            property real startX: 0
            property int startProgress: 0
            cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
            onPressed: mouse => {
                startX = mouse.x;
                startProgress = root.media.progress;
                mediaCard.dragTrack = root.media.trackToken;
                mediaCard.forceActiveFocus(Qt.MouseFocusReason);
            }
            onPositionChanged: mouse => {
                if (pressed && (mediaCard.dragProgress >= 0 || Math.abs(mouse.x - startX) >= 6)) {
                    const delta = 100 * (mouse.x - startX) / width;
                    mediaCard.dragProgress = Math.max(0, Math.min(100, Math.round(startProgress + delta)));
                }
            }
            onReleased: {
                if (mediaCard.dragProgress >= 0)
                    Shell.seekMedia(mediaCard.dragTrack, mediaCard.dragProgress);
                mediaCard.dragProgress = -1;
            }
            onCanceled: mediaCard.dragProgress = -1
        }
        ColumnLayout {
            id: mediaColumn
            anchors.fill: parent
            anchors.margins: Tokens.space12
            spacing: Tokens.space8
            RowLayout {
                Layout.fillWidth: true
                spacing: Tokens.space12
                Image {
                    Layout.preferredWidth: Tokens.iconL * 2
                    Layout.preferredHeight: width
                    visible: status === Image.Ready
                    source: mediaCard.visible ? root.media.artwork : ""
                    fillMode: Image.PreserveAspectFit
                    sourceSize.width: 96
                    sourceSize.height: 96
                    asynchronous: true
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    Label {
                        Layout.fillWidth: true
                        text: root.media.title || I18n.t("temporal.media.now-playing")
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        color: Tokens.textPrimary
                        font: Tokens.title
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: text.length > 0
                        text: root.media.artist
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        color: Tokens.textSecondary
                    }
                }
                Label {
                    visible: root.media.progressKnown
                    text: Math.round(mediaCard.fillProgress * 100) + "%"
                    font: Tokens.caption
                    color: Tokens.primary
                }
            }
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: Tokens.space8
                ShellIconButton {
                    objectName: "temporalMediaPrevious"
                    iconName: "skip-previous"
                    text: I18n.t("temporal.media.previous")
                    enabled: root.media.canGoPrevious
                    onClicked: Shell.previewAction("shell.media.previous")
                }
                OwoButton {
                    objectName: "temporalMediaPlayPause"
                    text: I18n.t(root.media.playing ? "lab.media.pause" : "lab.media.play")
                    emphasized: root.media.playing
                    enabled: root.media.playing ? root.media.canPause : root.media.canPlay
                    onClicked: Shell.previewAction("shell.media")
                }
                ShellIconButton {
                    objectName: "temporalMediaNext"
                    iconName: "skip-next"
                    text: I18n.t("temporal.media.next")
                    enabled: root.media.canGoNext
                    onClicked: Shell.previewAction("shell.media.next")
                }
            }
        }
    }

    // 5. Persisted Schedule & To-Do List Card
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: todoColumn.implicitHeight + Tokens.space24
        radius: Tokens.radiusXL
        color: Tokens.surfaceContainer
        ColumnLayout {
            id: todoColumn
            anchors.fill: parent
            anchors.margins: Tokens.space12
            spacing: Tokens.space8
            Label {
                text: I18n.t("temporal.todo.title")
                font: Tokens.title
                color: Tokens.textPrimary
            }
            Label {
                visible: !Shell.todos.writable || Shell.todos.entries.length === 0
                text: I18n.t(Shell.todos.writable ? "temporal.todo.empty" : "temporal.todo.save-failed")
                color: Tokens.textSecondary
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: Tokens.space8
                enabled: Shell.todos.writable
                OwoTextField {
                    id: todoTitle
                    objectName: "temporalTodoTitle"
                    Layout.fillWidth: true
                    maximumLength: 160
                    placeholderText: I18n.t("temporal.todo.placeholder")
                    Accessible.name: placeholderText
                    onAccepted: addTodo.clicked()
                }
                OwoButton {
                    id: addTodo
                    objectName: "temporalAddTodo"
                    text: I18n.t("temporal.todo.add")
                    emphasized: true
                    enabled: todoTitle.text.trim().length > 0
                    onClicked: {
                        if (Shell.todos.add(todoTitle.text, ""))
                            todoTitle.clear();
                    }
                }
            }
            Repeater {
                model: Shell.todos.entries
                delegate: RowLayout {
                    id: todo
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: Tokens.space8
                    OwoCheckBox {
                        objectName: "temporalTodoComplete-" + todo.modelData.id
                        checked: todo.modelData.done
                        enabled: Shell.todos.writable
                        Accessible.name: todo.modelData.title
                        onToggled: {
                            Shell.todos.setDone(todo.modelData.id, checked);
                            checked = Qt.binding(() => todo.modelData.done);
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        text: todo.modelData.source ? todo.modelData.source + " · " + todo.modelData.title : todo.modelData.title
                        textFormat: Text.PlainText
                        wrapMode: Text.Wrap
                        font.strikeout: todo.modelData.done
                        color: todo.modelData.done ? Tokens.textSecondary : Tokens.textPrimary
                    }
                    ShellIconButton {
                        objectName: "temporalTodoRemove-" + todo.modelData.id
                        iconName: "close"
                        enabled: Shell.todos.writable
                        text: I18n.t("temporal.todo.remove").arg(todo.modelData.title)
                        onClicked: Shell.todos.remove(todo.modelData.id)
                    }
                }
            }
        }
    }

    // 6. Temporal Atmosphere & Desktop Mode Card
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: atmosphereColumn.implicitHeight + Tokens.space24
        radius: Tokens.radiusXL
        color: Tokens.surfaceContainer
        ColumnLayout {
            id: atmosphereColumn
            anchors.fill: parent
            anchors.margins: Tokens.space12
            spacing: Tokens.space8
            TemporalCapsule {
                sizeMode: "compact"
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: Math.min(implicitWidth, atmosphereColumn.width)
                Layout.preferredHeight: implicitHeight
            }
            Label {
                text: (Shell.time.reading.mock ? I18n.t("temporal.astronomy") : I18n.t("temporal.astronomy.local")) + " · " + I18n.t("temporal.moon-phase." + Shell.time.reading.astronomy.moonPhase) + (Shell.time.reading.mock ? " · " + Shell.time.reading.astronomy.sunrise + "/" + Shell.time.reading.astronomy.sunset : "")
                font: Tokens.caption
                color: Tokens.textSecondary
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            StateChoice {
                visible: Shell.time.reading.mock
                label: I18n.t("temporal.phase")
                path: "temporal.phase"
                values: ["auto", "clear-morning", "cloudy-day", "sunset", "rainy-evening", "starry-night", "moonlit-night"]
                labels: values.map(v => I18n.t("temporal.phase." + v))
            }
            Label {
                text: I18n.t("temporal.desktop-mode")
                font: Tokens.label
                color: Tokens.textSecondary
            }
            DesktopModeChoice {
                Layout.fillWidth: true
            }
            OwoButton {
                visible: Shell.time.reading.mock
                text: I18n.t("temporal.advance")
                Layout.fillWidth: true
                onClicked: Shell.state.advanceMinutes(1)
            }
        }
    }
}
