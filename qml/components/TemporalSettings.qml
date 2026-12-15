// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import Owo.Visuals
import Owo.Controls
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

ShellPopup {
    id: root
    objectName: "temporalDetail"
    signal studyRequested
    signal weatherRequested
    signal screenshotRequested

    property real heightLimit: parent ? Math.max(320, parent.height - y - Tokens.space24) : Tokens.settingsHeight
    property int monthOffset: 0
    property bool agentExpanded: false
    property date liveClock: new Date()

    readonly property var media: Shell.state.snapshot.media
    readonly property date currentDate: new Date(Shell.time.reading.dateTime)
    readonly property date visibleMonth: new Date(currentDate.getFullYear(), currentDate.getMonth() + monthOffset, 1)
    readonly property var activeAgents: Shell.agentSessions || []
    readonly property var primaryAgent: activeAgents.length > 0 ? activeAgents[0] : null
    readonly property int completedTodos: {
        const list = Shell.todos.entries || [];
        let doneCount = 0;
        for (let i = 0; i < list.length; ++i) {
            if (list[i].done)
                ++doneCount;
        }
        return doneCount;
    }

    // Soft translucent glass layers with zero opaque borders (auto-adapts to dark blurred backdrops)
    readonly property color glassTile: Tokens.glassDark ? Qt.rgba(1, 1, 1, 0.10) : Qt.alpha(Tokens.glassSurfaceElevated, 0.44)
    readonly property color glassPill: Tokens.glassDark ? Qt.rgba(1, 1, 1, 0.16) : Qt.alpha(Tokens.glassSurfaceElevated, 0.58)
    readonly property color glassHover: Tokens.glassDark ? Qt.rgba(1, 1, 1, 0.24) : Qt.alpha(Tokens.glassSurfaceElevated, 0.72)
    readonly property color hairline: Qt.alpha(Tokens.glassTextPrimary, Tokens.glassDark ? 0.12 : 0.07)

    readonly property string liveSecondsText: {
        if (!Shell.time.reading.mock)
            return Qt.formatTime(liveClock, "HH:mm:ss");
        const raw = Shell.time.reading.dateTime || "";
        const tIdx = raw.indexOf("T");
        if (tIdx >= 0 && raw.length >= tIdx + 9)
            return raw.slice(tIdx + 1, tIdx + 9);
        return (Shell.time.reading.timeText || "08:30") + ":00";
    }

    readonly property string dateMetaText: {
        const parts = [I18n.date(Shell.time.reading.dateTime, false)];
        const season = Shell.time.reading.season || "unavailable";
        if (season !== "unavailable")
            parts.push(I18n.t("temporal.season." + season));
        const astro = Shell.time.reading.astronomy;
        if (astro && astro.available && astro.moonPhase && astro.moonPhase !== "unknown")
            parts.push(I18n.t("temporal.moon-phase." + astro.moonPhase));
        if (Shell.time.reading.mock && astro && astro.sunrise && astro.sunset && astro.sunrise !== "—")
            parts.push(astro.sunrise + " / " + astro.sunset);
        return parts.join(" · ");
    }

    padding: Tokens.space16
    width: Math.min(688, parent ? parent.width - Tokens.space32 : 688)
    height: Math.min(mainColumn.implicitHeight + topPadding + bottomPadding, heightLimit)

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

    contentItem: ScrollView {
        id: outerScroll
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            id: mainColumn
            width: outerScroll.availableWidth
            spacing: Tokens.space12

            // Top Header Strip: Hero Live Clock + Date/Lunar Meta + Quick Action Pills
            RowLayout {
                Layout.fillWidth: true
                spacing: Tokens.space12

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1
                    RowLayout {
                        spacing: Tokens.space12
                        Label {
                            objectName: "temporalLiveClock"
                            text: root.liveSecondsText
                            font.family: Tokens.displayClockFont
                            font.pixelSize: 30
                            font.weight: Font.Bold
                            font.features: ({ "tnum": 1 })
                            color: Tokens.glassTextPrimary
                        }
                        Rectangle {
                            visible: Shell.time.reading.mock
                            radius: Tokens.radiusPill
                            color: Qt.alpha(Tokens.glassPrimary, 0.18)
                            implicitWidth: mockBadgeText.implicitWidth + Tokens.space12
                            implicitHeight: 22
                            Label {
                                id: mockBadgeText
                                anchors.centerIn: parent
                                text: I18n.t("settings.mock.badge")
                                font: Tokens.caption
                                color: Tokens.glassPrimary
                            }
                        }
                    }
                    Label {
                        text: root.dateMetaText
                        font: Tokens.caption
                        color: Tokens.glassTextSecondary
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                }

                // Weather Pill (Borderless Translucent, Symmetrically Padded)
                AbstractButton {
                    id: weatherPill
                    objectName: "temporalWeather"
                    Layout.alignment: Qt.AlignVCenter
                    leftPadding: Tokens.space12
                    rightPadding: Tokens.space12
                    topPadding: 0
                    bottomPadding: 0
                    implicitHeight: 36
                    implicitWidth: leftPadding + rightPadding + weatherRow.implicitWidth
                    hoverEnabled: true
                    Accessible.role: Accessible.Button
                    Accessible.name: weatherLabel.text
                    Accessible.description: Shell.weather.available ? I18n.t("lab.weather.settings") : I18n.t("friendly.weather.unavailable")
                    onClicked: root.weatherRequested()
                    background: Rectangle {
                        radius: Tokens.radiusPill
                        color: weatherPill.down ? Qt.alpha(Tokens.glassPrimary, 0.24) : weatherPill.hovered ? root.glassHover : root.glassPill
                        border.width: weatherPill.visualFocus ? 2 : 0
                        border.color: Tokens.glassPrimary
                    }
                    contentItem: Item {
                        implicitWidth: weatherRow.implicitWidth
                        implicitHeight: weatherRow.implicitHeight
                        RowLayout {
                            id: weatherRow
                            anchors.centerIn: parent
                            spacing: Tokens.space6
                            Glyph {
                                name: Shell.weather.available && Shell.weather.category ? "weather-" + Shell.weather.category : "weather"
                                lightInk: Tokens.glassDark
                                tintColor: Tokens.glassTextPrimary
                                width: 16
                                height: 16
                                Layout.alignment: Qt.AlignVCenter
                                Accessible.ignored: true
                            }
                            Label {
                                id: weatherLabel
                                text: Shell.weather.available ? I18n.t(Shell.weather.conditionId) + " · " + I18n.number(Shell.weather.temperature, 0) + "°" : I18n.t("lab.module.weather")
                                font: Tokens.label
                                color: Tokens.glassTextPrimary
                                Layout.alignment: Qt.AlignVCenter
                                Accessible.ignored: true
                            }
                        }
                    }
                }

                // Screenshot Pill (Borderless Soft Accent, Symmetrically Padded)
                AbstractButton {
                    id: capturePill
                    objectName: "temporalCaptureRegion"
                    Layout.alignment: Qt.AlignVCenter
                    leftPadding: Tokens.space12
                    rightPadding: Tokens.space12
                    topPadding: 0
                    bottomPadding: 0
                    implicitHeight: 36
                    implicitWidth: leftPadding + rightPadding + captureRow.implicitWidth
                    hoverEnabled: true
                    Accessible.role: Accessible.Button
                    Accessible.name: I18n.t("yunshuang.screenshot.title")
                    onClicked: root.screenshotRequested()
                    background: Rectangle {
                        radius: Tokens.radiusPill
                        color: capturePill.down ? Qt.darker(Tokens.glassPrimary, 1.12) : capturePill.hovered ? Qt.lighter(Tokens.glassPrimary, 1.06) : Qt.alpha(Tokens.glassPrimary, 0.92)
                        border.width: capturePill.visualFocus ? 2 : 0
                        border.color: Tokens.glassTextPrimary
                    }
                    contentItem: Item {
                        implicitWidth: captureRow.implicitWidth
                        implicitHeight: captureRow.implicitHeight
                        RowLayout {
                            id: captureRow
                            anchors.centerIn: parent
                            spacing: Tokens.space6
                            Glyph {
                                name: "screenshot"
                                lightInk: !Tokens.glassDark
                                tintColor: Tokens.glassTextOnPrimary
                                width: 16
                                height: 16
                                Layout.alignment: Qt.AlignVCenter
                                Accessible.ignored: true
                            }
                            Label {
                                text: I18n.t("yunshuang.screenshot.title")
                                textFormat: Text.PlainText
                                font: Tokens.label
                                color: Tokens.glassTextOnPrimary
                                Layout.alignment: Qt.AlignVCenter
                                Accessible.ignored: true
                            }
                        }
                    }
                }

                ShellIconButton {
                    Layout.alignment: Qt.AlignVCenter
                    iconName: "close"
                    text: I18n.t("lab.close")
                    onClicked: root.close()
                }
            }

            // 2-Column High-Density Frosted Bento Body
            GridLayout {
                id: bentoGrid
                Layout.fillWidth: true
                columns: outerScroll.availableWidth >= 520 ? 2 : 1
                columnSpacing: Tokens.space12
                rowSpacing: Tokens.space12

                // LEFT COLUMN: Compact Month Calendar + Desktop Clock Mode
                Rectangle {
                    Layout.fillWidth: bentoGrid.columns === 1
                    Layout.preferredWidth: bentoGrid.columns === 2 ? 276 : -1
                    Layout.fillHeight: true
                    implicitHeight: leftCol.implicitHeight + Tokens.space24
                    radius: Tokens.radiusL
                    color: root.glassTile
                    border.width: 0

                    ColumnLayout {
                        id: leftCol
                        anchors.fill: parent
                        anchors.margins: Tokens.space12
                        spacing: Tokens.space8

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Tokens.space4
                            ShellIconButton {
                                objectName: "temporalPreviousMonth"
                                iconName: Qt.application.layoutDirection === Qt.RightToLeft ? "next" : "previous"
                                text: I18n.t("temporal.calendar.previous")
                                onClicked: root.monthOffset -= 1
                            }
                            Item {
                                Layout.fillWidth: true
                                implicitHeight: monthTitleRow.implicitHeight
                                RowLayout {
                                    id: monthTitleRow
                                    anchors.centerIn: parent
                                    spacing: Tokens.space6
                                    Label {
                                        text: monthGrid.locale.toString(root.visibleMonth, I18n.t("temporal.calendar.month-format"))
                                        font: Tokens.label
                                        color: Tokens.glassTextPrimary
                                    }
                                    Rectangle {
                                        visible: root.monthOffset !== 0
                                        radius: Tokens.radiusPill
                                        color: Qt.alpha(Tokens.glassPrimary, 0.18)
                                        implicitWidth: todayResetLabel.implicitWidth + Tokens.space12
                                        implicitHeight: 20
                                        Label {
                                            id: todayResetLabel
                                            anchors.centerIn: parent
                                            text: I18n.t("temporal.calendar.today")
                                            font: Tokens.caption
                                            color: Tokens.glassPrimary
                                        }
                                    }
                                }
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
                                color: Tokens.glassTextSecondary
                                Accessible.name: model.longName
                            }
                        }

                        MonthGrid {
                            id: monthGrid
                            objectName: "temporalMonthGrid"
                            Layout.fillWidth: true
                            Layout.preferredHeight: 6 * 27
                            locale: Qt.locale(Shell.language.locale)
                            month: root.visibleMonth.getMonth()
                            year: root.visibleMonth.getFullYear()
                            delegate: Item {
                                id: cell
                                required property var model
                                readonly property bool isToday: model.date.getFullYear() === root.currentDate.getFullYear() && model.month === root.currentDate.getMonth() && model.day === root.currentDate.getDate()
                                readonly property bool inCurrentMonth: model.month === monthGrid.month
                                Accessible.role: Accessible.StaticText
                                Accessible.name: monthGrid.locale.toString(model.date, Locale.LongFormat)
                                Rectangle {
                                    anchors.centerIn: parent
                                    width: Math.min(parent.width, parent.height) - 3
                                    height: width
                                    radius: width / 2
                                    visible: cell.isToday
                                    color: Tokens.glassPrimary
                                }
                                Label {
                                    anchors.centerIn: parent
                                    font: cell.isToday ? Tokens.label : Tokens.caption
                                    text: I18n.number(cell.model.day, 0)
                                    color: cell.isToday ? Tokens.glassTextOnPrimary : cell.inCurrentMonth ? Tokens.glassTextPrimary : Qt.alpha(Tokens.glassTextSecondary, 0.50)
                                    Accessible.ignored: true
                                }
                                Rectangle {
                                    visible: !cell.isToday && cell.inCurrentMonth && cell.model.date.getDate() === root.currentDate.getDate() && Shell.todos.entries.length > 0
                                    width: 4
                                    height: 4
                                    radius: 2
                                    color: Tokens.accentApricot
                                    anchors.bottom: parent.bottom
                                    anchors.bottomMargin: 1
                                    anchors.horizontalCenter: parent.horizontalCenter
                                }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            height: 1
                            color: root.hairline
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Tokens.space8
                            Label {
                                text: I18n.t("temporal.desktop-mode")
                                font: Tokens.caption
                                color: Tokens.glassTextSecondary
                            }
                            DesktopModeChoice {
                                id: modeSelect
                                Layout.fillWidth: true
                                implicitHeight: 34
                                font: Tokens.caption
                                background: Rectangle {
                                    implicitWidth: 120
                                    radius: Tokens.radiusPill
                                    color: modeSelect.hovered ? root.glassHover : root.glassPill
                                    border.width: modeSelect.activeFocus ? 2 : 0
                                    border.color: Tokens.primary
                                }
                            }
                        }
                    }
                }

                // RIGHT COLUMN: Active Agent + Single-Band MPRIS Scrubber + Borderless To-Do Notes
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: Tokens.space12

                    // 1. Expandable Agent Working Status Pill (Borderless Soft Lilac Tint)
                    Rectangle {
                        visible: root.primaryAgent !== null
                        Layout.fillWidth: true
                        implicitHeight: agentColumn.implicitHeight + Tokens.space16
                        radius: Tokens.radiusL
                        color: Qt.alpha(Tokens.accentLilac, Tokens.darkMode ? 0.20 : 0.18)
                        border.width: 0

                        ColumnLayout {
                            id: agentColumn
                            anchors.fill: parent
                            anchors.margins: Tokens.space8
                            anchors.leftMargin: Tokens.space12
                            anchors.rightMargin: Tokens.space12
                            spacing: Tokens.space6

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Tokens.space8
                                Rectangle {
                                    width: 7
                                    height: 7
                                    radius: 3.5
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
                                AbstractButton {
                                    id: agentBtn
                                    objectName: "agentExpandButton"
                                    implicitHeight: 26
                                    implicitWidth: agentBtnLabel.implicitWidth + Tokens.space16
                                    hoverEnabled: true
                                    onClicked: root.agentExpanded = !root.agentExpanded
                                    background: Rectangle {
                                        radius: Tokens.radiusPill
                                        color: agentBtn.hovered ? root.glassHover : root.glassPill
                                    }
                                    contentItem: Label {
                                        id: agentBtnLabel
                                        text: I18n.t(root.agentExpanded ? "yunshuang.agent.collapse" : "yunshuang.agent.expand")
                                        font: Tokens.caption
                                        color: Tokens.textPrimary
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                    }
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
                                    AbstractButton {
                                        id: jumpBtn
                                        implicitHeight: 24
                                        implicitWidth: jumpLbl.implicitWidth + Tokens.space12
                                        hoverEnabled: true
                                        onClicked: {
                                            Shell.windowManager.activateWorkspace(modelData.workspaceId);
                                            root.close();
                                        }
                                        background: Rectangle {
                                            radius: Tokens.radiusPill
                                            color: jumpBtn.hovered ? root.glassHover : root.glassPill
                                        }
                                        contentItem: Label {
                                            id: jumpLbl
                                            text: I18n.t("yunshuang.agent.jump").arg(modelData.workspaceName)
                                            font: Tokens.caption
                                            color: Tokens.primary
                                            horizontalAlignment: Text.AlignHCenter
                                            verticalAlignment: Text.AlignVCenter
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // 2. Sleek Single-Band MPRIS Scrubber (Borderless Translucent Fill)
                    Rectangle {
                        id: mediaCard
                        objectName: "temporalMedia"
                        visible: !Shell.applications.preview && root.media.available
                        Layout.fillWidth: true
                        implicitHeight: mediaRow.implicitHeight + Tokens.space24
                        radius: Tokens.radiusL
                        color: root.glassTile
                        clip: true
                        activeFocusOnTab: visible && root.media.canSeek
                        property int dragProgress: -1
                        property string dragTrack: ""
                        readonly property real fillProgress: root.media.progressKnown ? (dragProgress >= 0 ? dragProgress : root.media.progress) / 100 : 0
                        readonly property color accent: root.media.artworkSeed || Tokens.primary
                        border.width: activeFocus ? 2 : 0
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

                        // Soft translucent progress wash
                        Rectangle {
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.bottom: parent.bottom
                            width: Math.max(0, Math.min(parent.width, parent.width * mediaCard.fillProgress))
                            radius: Tokens.radiusL
                            color: Qt.alpha(mediaCard.accent, Tokens.darkMode ? 0.28 : 0.20)
                            visible: mediaCard.fillProgress > 0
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

                        RowLayout {
                            id: mediaRow
                            anchors.fill: parent
                            anchors.margins: Tokens.space12
                            spacing: Tokens.space12

                            Rectangle {
                                Layout.preferredWidth: 38
                                Layout.preferredHeight: 38
                                radius: Tokens.radiusM
                                color: Qt.alpha(mediaCard.accent, 0.20)
                                clip: true
                                Image {
                                    id: coverImg
                                    anchors.fill: parent
                                    visible: status === Image.Ready
                                    source: mediaCard.visible ? root.media.artwork : ""
                                    fillMode: Image.PreserveAspectCrop
                                    sourceSize.width: 80
                                    sourceSize.height: 80
                                    asynchronous: true
                                }
                                Glyph {
                                    anchors.centerIn: parent
                                    visible: coverImg.status !== Image.Ready
                                    name: "music"
                                    lightInk: Tokens.darkMode
                                    width: 18
                                    height: 18
                                    Accessible.ignored: true
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1
                                Label {
                                    Layout.fillWidth: true
                                    text: root.media.title || I18n.t("temporal.media.now-playing")
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    color: Tokens.textPrimary
                                    font: Tokens.label
                                }
                                Label {
                                    Layout.fillWidth: true
                                    readonly property string pct: root.media.progressKnown ? Math.round(mediaCard.fillProgress * 100) + "%" : ""
                                    visible: text.length > 0
                                    text: root.media.artist && pct ? root.media.artist + " · " + pct : (root.media.artist || pct)
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    font: Tokens.caption
                                    color: Tokens.textSecondary
                                }
                            }

                            RowLayout {
                                spacing: Tokens.space4
                                ShellIconButton {
                                    objectName: "temporalMediaPrevious"
                                    iconName: "skip-previous"
                                    text: I18n.t("temporal.media.previous")
                                    enabled: root.media.canGoPrevious
                                    onClicked: Shell.previewAction("shell.media.previous")
                                }
                                AbstractButton {
                                    id: playBtn
                                    objectName: "temporalMediaPlayPause"
                                    implicitHeight: 32
                                    implicitWidth: Math.max(58, playLbl.implicitWidth + Tokens.space16)
                                    hoverEnabled: true
                                    enabled: root.media.playing ? root.media.canPause : root.media.canPlay
                                    Accessible.name: playLbl.text
                                    onClicked: Shell.previewAction("shell.media")
                                    background: Rectangle {
                                        radius: Tokens.radiusPill
                                        color: root.media.playing ? Qt.alpha(Tokens.primary, 0.88) : (playBtn.hovered ? root.glassHover : root.glassPill)
                                    }
                                    contentItem: Label {
                                        id: playLbl
                                        text: I18n.t(root.media.playing ? "lab.media.pause" : "lab.media.play")
                                        font: Tokens.label
                                        color: root.media.playing ? Tokens.textOnPrimary : Tokens.textPrimary
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                    }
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

                    // 3. Borderless High-Density To-Do Notes Tile
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        implicitHeight: todoInner.implicitHeight + Tokens.space24
                        radius: Tokens.radiusL
                        color: root.glassTile
                        border.width: 0

                        ColumnLayout {
                            id: todoInner
                            anchors.fill: parent
                            anchors.margins: Tokens.space12
                            spacing: Tokens.space8

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Tokens.space8
                                Label {
                                    text: I18n.t("temporal.todo.title")
                                    font: Tokens.label
                                    color: Tokens.glassTextPrimary
                                }
                                Item {
                                    Layout.fillWidth: true
                                }
                                Rectangle {
                                    visible: Shell.todos.entries.length > 0
                                    radius: Tokens.radiusPill
                                    color: root.glassPill
                                    implicitWidth: countBadge.implicitWidth + Tokens.space12
                                    implicitHeight: 20
                                    Label {
                                        id: countBadge
                                        anchors.centerIn: parent
                                        text: I18n.number(root.completedTodos, 0) + " / " + I18n.number(Shell.todos.entries.length, 0)
                                        font: Tokens.caption
                                        color: Tokens.glassTextSecondary
                                    }
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Tokens.space8
                                enabled: Shell.todos.writable

                                TextField {
                                    id: todoTitle
                                    objectName: "temporalTodoTitle"
                                    Layout.fillWidth: true
                                    implicitHeight: 36
                                    leftPadding: Tokens.space12
                                    rightPadding: Tokens.space12
                                    maximumLength: 160
                                    font: Tokens.body
                                    color: Tokens.glassTextPrimary
                                    placeholderTextColor: Tokens.glassTextSecondary
                                    placeholderText: I18n.t("temporal.todo.placeholder")
                                    Accessible.name: placeholderText
                                    selectByMouse: true
                                    onAccepted: addTodo.clicked()
                                    background: Rectangle {
                                        radius: Tokens.radiusPill
                                        color: todoTitle.activeFocus ? root.glassHover : root.glassPill
                                        border.width: todoTitle.activeFocus ? 1.5 : 0
                                        border.color: Tokens.glassPrimary
                                    }
                                }

                                AbstractButton {
                                    id: addTodo
                                    objectName: "temporalAddTodo"
                                    leftPadding: Tokens.space16
                                    rightPadding: Tokens.space16
                                    implicitHeight: 36
                                    implicitWidth: Math.max(64, leftPadding + rightPadding + addLbl.implicitWidth)
                                    hoverEnabled: true
                                    enabled: todoTitle.text.trim().length > 0
                                    Accessible.name: addLbl.text
                                    onClicked: {
                                        if (Shell.todos.add(todoTitle.text, ""))
                                            todoTitle.clear();
                                    }
                                    background: Rectangle {
                                        radius: Tokens.radiusPill
                                        color: !addTodo.enabled ? root.glassPill : addTodo.down ? Qt.darker(Tokens.glassPrimary, 1.1) : Qt.alpha(Tokens.glassPrimary, 0.90)
                                        border.width: addTodo.visualFocus ? 2 : 0
                                        border.color: Tokens.glassTextPrimary
                                    }
                                    contentItem: Label {
                                        id: addLbl
                                        text: I18n.t("temporal.todo.add")
                                        font: Tokens.label
                                        color: addTodo.enabled ? Tokens.glassTextOnPrimary : Tokens.glassTextDisabled
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                    }
                                }
                            }

                            Label {
                                visible: !Shell.todos.writable || Shell.todos.entries.length === 0
                                text: I18n.t(Shell.todos.writable ? "temporal.todo.empty" : "temporal.todo.save-failed")
                                font: Tokens.caption
                                color: Tokens.glassTextSecondary
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                                topPadding: Tokens.space4
                                bottomPadding: Tokens.space4
                            }

                            Item {
                                visible: !todoScroll.visible
                                Layout.fillHeight: true
                            }

                            ScrollView {
                                id: todoScroll
                                visible: Shell.todos.entries.length > 0
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                Layout.preferredHeight: Math.min(todoListCol.implicitHeight, 152)
                                contentWidth: availableWidth
                                clip: true

                                ColumnLayout {
                                    id: todoListCol
                                    width: todoScroll.availableWidth
                                    spacing: Tokens.space4

                                    Repeater {
                                        model: Shell.todos.entries
                                        delegate: Rectangle {
                                            id: todoRowCard
                                            required property var modelData
                                            Layout.fillWidth: true
                                            implicitHeight: Math.max(32, todoRowLayout.implicitHeight + Tokens.space8)
                                            radius: Tokens.radiusM
                                            color: Qt.alpha(Tokens.surfaceElevated, Tokens.darkMode ? 0.14 : 0.26)
                                            border.width: 0

                                            RowLayout {
                                                id: todoRowLayout
                                                anchors.fill: parent
                                                anchors.leftMargin: Tokens.space8
                                                anchors.rightMargin: Tokens.space4
                                                spacing: Tokens.space6

                                                OwoCheckBox {
                                                    objectName: "temporalTodoComplete-" + todoRowCard.modelData.id
                                                    checked: todoRowCard.modelData.done
                                                    enabled: Shell.todos.writable
                                                    Accessible.name: todoRowCard.modelData.title
                                                    onToggled: {
                                                        Shell.todos.setDone(todoRowCard.modelData.id, checked);
                                                        checked = Qt.binding(() => todoRowCard.modelData.done);
                                                    }
                                                }
                                                Label {
                                                    Layout.fillWidth: true
                                                    text: todoRowCard.modelData.source ? todoRowCard.modelData.source + " · " + todoRowCard.modelData.title : todoRowCard.modelData.title
                                                    textFormat: Text.PlainText
                                                    font.family: Tokens.body.family
                                                    font.pixelSize: Tokens.body.pixelSize
                                                    elide: Text.ElideRight
                                                    font.strikeout: todoRowCard.modelData.done
                                                    color: todoRowCard.modelData.done ? Tokens.glassTextSecondary : Tokens.glassTextPrimary
                                                }
                                                ShellIconButton {
                                                    objectName: "temporalTodoRemove-" + todoRowCard.modelData.id
                                                    iconName: "close"
                                                    enabled: Shell.todos.writable
                                                    text: I18n.t("temporal.todo.remove").arg(todoRowCard.modelData.title)
                                                    onClicked: Shell.todos.remove(todoRowCard.modelData.id)
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Mock-Only Preview Bar (hidden in real sessions, zero extra height on live desktop)
            Rectangle {
                visible: Shell.time.reading.mock
                Layout.fillWidth: true
                implicitHeight: mockBar.implicitHeight + Tokens.space16
                radius: Tokens.radiusL
                color: root.glassTile
                border.width: 0

                RowLayout {
                    id: mockBar
                    anchors.fill: parent
                    anchors.margins: Tokens.space8
                    anchors.leftMargin: Tokens.space12
                    anchors.rightMargin: Tokens.space12
                    spacing: Tokens.space12

                    StateChoice {
                        Layout.fillWidth: true
                        label: I18n.t("temporal.phase")
                        path: "temporal.phase"
                        values: ["auto", "clear-morning", "cloudy-day", "sunset", "rainy-evening", "starry-night", "moonlit-night"]
                        labels: values.map(v => I18n.t("temporal.phase." + v))
                    }
                    OwoButton {
                        text: I18n.t("temporal.advance")
                        onClicked: Shell.state.advanceMinutes(1)
                    }
                }
            }
        }
    }
}
