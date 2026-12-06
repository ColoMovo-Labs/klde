// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Window
import Owo.Visuals
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

Item {
    id: root
    readonly property bool nativeInputSurface: true
    property Item backdropSource: null
    property string stateName: "idle"
    property string sizeMode: "standard"
    property bool expanded: false
    property var readingOverride: null
    property var notificationSource: Shell.notifications
    property bool notificationsEnabled: true
    property bool showMigrationFeedback: false
    property var migration: null
    property real maximumWidth: Tokens.settingsWidth
    property bool displayingNotification: false
    readonly property var incomingNotification: notificationSource ? notificationSource.popup : ({})
    property var notification: ({})
    readonly property bool gentleMotion: Tokens.reducedMotion || !Shell.blur.renderingAllowed
    readonly property real restingWidth: capsule.implicitWidth
    readonly property real restingHeight: capsule.implicitHeight
    readonly property real minNotificationWidth: Math.min(maximumWidth, Math.max(restingWidth, 276))
    readonly property real maxNotificationWidth: Math.min(maximumWidth, Math.max(minNotificationWidth, Tokens.panelWidth + Tokens.space32))
    readonly property real maxNotificationHeight: Window.window ? Math.min(340, Math.max(176, Math.round(Window.window.height * 0.42))) : 280
    readonly property string notificationHeadingText: notification.demo ? I18n.t(notification.titleId) : (notification.title || "")
    readonly property string notificationPlainBody: notification.demo ? I18n.t(notification.bodyId) : (notification.body || "")
    readonly property real notificationTextWidth: Math.max(sourceMetrics.advanceWidth, headingMetrics.advanceWidth, bodyMetrics.advanceWidth)
    readonly property real cardDesiredWidth: notificationTextWidth + Tokens.iconM + notificationCard.dismissButton.implicitWidth + Tokens.space12 * 2 + Tokens.space8 * 2 + Tokens.space24 + notificationSurface.padding * 2
    readonly property real adaptiveNotificationWidth: Math.round(Math.max(minNotificationWidth, Math.min(maxNotificationWidth, Math.max(cardDesiredWidth, actionsFlow.implicitWidth + notificationSurface.padding * 2))))
    readonly property real adaptiveNotificationHeight: Math.round(Math.min(maxNotificationHeight, Math.max(restingHeight, notificationContent.implicitHeight + notificationSurface.padding * 2)))
    readonly property real cornerRadius: displayingNotification ? Tokens.radiusXL : height / 2
    readonly property bool idle: stateName === "idle"
    readonly property int eventPriority: ({
            "critical": 8,
            "authorization": 7,
            "privacy": 6,
            "media": 5,
            "device": 4,
            "progress": 3,
            "notification": 2,
            "idle": 0
        })[stateName] || 0
    readonly property Item debugContentItem: capsule.debugContentItem
    readonly property Item debugTextItem: capsule.debugTextItem
    readonly property var reading: readingOverride || Shell.time.reading
    signal clicked
    signal notificationActivated(string notificationId)
    function syncNotification(): void {
        if (!notificationsEnabled || !incomingNotification.id) {
            if (notificationSource && notificationSource.locked)
                notification = ({});
            if (displayingNotification)
                returnToIdle();
            return;
        }
        const priority = incomingNotification.severity === 2 ? 8 : 2;
        if (!displayingNotification && eventPriority > priority) {
            notificationSource.pausePopup(true);
            return;
        }
        notification = incomingNotification;
        if (!displayingNotification)
            requestState(notification.severity === 2 ? "critical" : "notification", priority);
        else
            stateName = notification.severity === 2 ? "critical" : "notification";
        displayingNotification = true;
        expanded = true;
        notificationSource.pausePopup(notificationHover.hovered);
    }
    onIncomingNotificationChanged: Qt.callLater(syncNotification)
    onNotificationsEnabledChanged: Qt.callLater(syncNotification)
    onStateNameChanged: Qt.callLater(syncNotification)
    Component.onCompleted: syncNotification()

    function requestState(nextState: string, priority: int): bool {
        if (priority < eventPriority)
            return false;
        displayingNotification = false;
        stateName = nextState;
        expanded = false;
        return true;
    }

    function returnToIdle(): void {
        displayingNotification = false;
        stateName = "idle";
        expanded = false;
    }

    onXChanged: if (displayingNotification)
        Qt.callLater(notificationSurface.refreshCapture)
    onYChanged: if (displayingNotification)
        Qt.callLater(notificationSurface.refreshCapture)
    onDisplayingNotificationChanged: Qt.callLater(notificationSurface.refreshCapture)

    TextMetrics {
        id: sourceMetrics
        font: Tokens.caption
        text: notificationCard.showSource ? notificationCard.sourceName : ""
    }
    TextMetrics {
        id: headingMetrics
        font: Tokens.notificationHeading
        text: root.notificationHeadingText
    }
    TextMetrics {
        id: bodyMetrics
        font: Tokens.body
        text: root.notificationPlainBody
    }

    implicitWidth: displayingNotification ? adaptiveNotificationWidth : idle ? capsule.implicitWidth : expanded ? 320 : 236
    implicitHeight: displayingNotification ? adaptiveNotificationHeight : idle ? capsule.implicitHeight : expanded ? 80 : 48
    width: implicitWidth
    height: implicitHeight
    clip: displayingNotification || width > restingWidth + 1 || height > restingHeight + 1
    Behavior on width {
        enabled: !root.gentleMotion
        NumberAnimation {
            duration: Tokens.springSpatial.duration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Tokens.springSpatial.curve
        }
    }
    Behavior on height {
        enabled: !root.gentleMotion
        NumberAnimation {
            duration: Tokens.springSpatial.duration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Tokens.springSpatial.curve
        }
    }

    TemporalCapsule {
        id: capsule
        visible: root.idle
        anchors.centerIn: parent
        readingOverride: root.reading
        sizeMode: root.sizeMode
        showTime: !migrationSurface.visible
        onClicked: root.clicked()
    }

    // Reuse the resting capsule footprint: migration must not move the Ribbon
    // or take precedence over a live notification, privacy or system prompt.
    Rectangle {
        id: migrationSurface
        objectName: "temporalMigrationFeedback"
        anchors.fill: parent
        visible: root.idle && !root.displayingNotification && root.migration !== null
        radius: height / 2
        color: Tokens.surfaceContainerHigh
        border.width: Tokens.capsuleBorderWidth
        border.color: Tokens.outline
        Accessible.role: Accessible.AlertMessage
        Accessible.ignored: !visible
        Accessible.name: root.migration ? I18n.t("shell.workspace.migrated").arg(root.migration.application).arg(root.migration.destination) : ""
        readonly property real gutter: Tokens.space12
        Column {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: migrationSurface.gutter
            anchors.right: badge.left
            anchors.rightMargin: migrationIcon.width + Tokens.space8
            Text {
                width: parent.width
                text: root.migration ? root.migration.application : ""
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: Tokens.textPrimary
                font: Tokens.label
            }
            Text {
                width: parent.width
                text: I18n.t("shell.workspace.moved")
                elide: Text.ElideRight
                color: Tokens.textSecondary
                font: Tokens.caption
            }
            opacity: root.gentleMotion ? 1 : 0.2 + migrationIcon.travel * 0.8
        }
        Rectangle {
            id: badge
            anchors.verticalCenter: parent.verticalCenter
            anchors.right: parent.right
            anchors.rightMargin: migrationSurface.gutter
            width: Math.max(Tokens.space32, targetLabel.implicitWidth + Tokens.space12)
            height: Tokens.space24
            radius: height / 2
            color: Tokens.primary
            Text {
                id: targetLabel
                anchors.centerIn: parent
                text: root.migration ? root.migration.destination : ""
                color: Tokens.textOnPrimary
                font: Tokens.label
            }
        }
        Image {
            id: migrationIcon
            property real travel: 1
            anchors.verticalCenter: parent.verticalCenter
            x: migrationSurface.gutter + (badge.x - width - Tokens.space8 - migrationSurface.gutter) * travel
            width: Tokens.iconM
            height: width
            sourceSize.width: width
            sourceSize.height: height
            source: root.migration ? root.migration.icon : ""
            fillMode: Image.PreserveAspectFit
            visible: !root.gentleMotion
        }
        NumberAnimation {
            id: iconTravel
            target: migrationIcon
            property: "travel"
            from: 0
            to: 1
            duration: Tokens.springSpatial.duration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Tokens.springSpatial.curve
        }
    }
    Connections {
        target: root.showMigrationFeedback ? Shell.windowManager : null
        function onWindowMigrated(window: var, workspace: var): void {
            const app = Shell.desktopApplications.presentationForWindow(window);
            const marker = workspace.layout === WindowManagerBackend.ClassicTiling ? " T" : " F";
            root.migration = {
                application: app.name,
                icon: app.icon,
                destination: workspace.name + marker
            };
            if (root.gentleMotion) {
                iconTravel.stop();
                migrationIcon.travel = 1;
            } else if (migrationSurface.visible) {
                iconTravel.restart();
            }
            migrationExpiry.restart();
        }
    }
    Timer {
        id: migrationExpiry
        interval: 3000
        onTriggered: root.migration = null
    }

    Rectangle {
        id: islandSurface
        visible: !root.idle && !root.displayingNotification
        anchors.centerIn: parent
        width: parent.width
        height: parent.height
        radius: height / 2
        color: Tokens.surfaceContainerHigh
        border.width: Tokens.capsuleBorderWidth
        border.color: Qt.rgba(Tokens.outline.r, Tokens.outline.g, Tokens.outline.b, Tokens.outlineOpacity)
        Behavior on color {
            ColorAnimation {
                duration: Tokens.springEffectsFast.duration
                easing.type: Easing.BezierSpline
                easing.bezierCurve: Tokens.springEffectsFast.curve
            }
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Tokens.space12
            anchors.rightMargin: Tokens.space12
            spacing: Tokens.space8
            Icon {
                name: root.stateName === "authorization" ? "settings" : root.stateName === "privacy" ? "microphone" : root.stateName === "media" ? "music" : root.stateName === "critical" ? "power" : root.stateName === "progress" ? "overview" : root.stateName === "device" ? "bluetooth" : "bell"
                Layout.preferredWidth: Tokens.iconM
                Layout.preferredHeight: Tokens.iconM
                lightInk: Tokens.darkMode
                tintColor: root.stateName === "critical" ? Tokens.error : root.stateName === "authorization" || root.stateName === "privacy" ? Tokens.warning : Tokens.primary
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                Label {
                    text: root.stateName === "authorization" ? I18n.t("island.authorization") : root.stateName === "privacy" ? I18n.t("island.privacy") : root.stateName === "media" ? I18n.t("island.media") : root.stateName === "critical" ? I18n.t("island.critical") : root.stateName === "progress" ? I18n.t("island.progress") : root.stateName === "device" ? I18n.t("island.device") : I18n.t("island.notification")
                    color: Tokens.textPrimary
                    font: Tokens.label
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
                Label {
                    visible: root.expanded
                    text: root.stateName === "authorization" ? I18n.t("island.authorization.detail") : root.stateName === "privacy" ? I18n.t("island.privacy.detail") : root.stateName === "media" ? I18n.t("island.media.detail") : root.stateName === "critical" ? I18n.t("island.critical.detail") : root.stateName === "progress" ? I18n.t("island.progress.detail") : root.stateName === "device" ? I18n.t("island.device.detail") : I18n.t("island.notification.detail")
                    color: Tokens.textSecondary
                    font: Tokens.caption
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }
            Label {
                visible: root.stateName === "progress"
                text: "64%"
                color: Tokens.primary
                font: Tokens.label
            }
            IconButton {
                iconName: root.expanded ? "close" : "overview"
                text: I18n.t(root.expanded ? "island.collapse" : "island.expand")
                onClicked: root.expanded = !root.expanded
            }
        }
        MouseArea {
            anchors.fill: parent
            z: -1
            onClicked: root.clicked()
        }
    }

    Surface {
        id: notificationSurface
        objectName: "notificationIsland"
        Accessible.role: Accessible.AlertMessage
        Accessible.ignored: !root.displayingNotification
        Accessible.name: root.notificationHeadingText
        Accessible.description: root.notificationPlainBody
        visible: root.displayingNotification || opacity > 0
        opacity: root.displayingNotification ? 1 : 0
        anchors.fill: parent
        clip: true
        padding: Tokens.space12
        cornerRadius: root.cornerRadius
        backdropSource: root.backdropSource
        allowWallpaperCacheFallback: false
        material: "acrylic"
        Behavior on opacity {
            NumberAnimation {
                duration: root.gentleMotion ? 0 : Tokens.motionFade
            }
        }
        HoverHandler {
            id: notificationHover
            onHoveredChanged: if (root.displayingNotification)
                root.notificationSource.pausePopup(hovered)
        }
        ColumnLayout {
            id: notificationContent
            x: 0
            y: 0
            width: Math.max(1, (root.displayingNotification ? root.adaptiveNotificationWidth : root.width) - notificationSurface.padding * 2)
            spacing: Tokens.space8
            NotificationCardForm {
                id: notificationCard
                Layout.fillWidth: true
                decorationVisible: false
                iconName: root.notification.icon || "bell"
                sourceName: root.notification.source || ""
                heading: root.notificationHeadingText
                body: (!root.notification.demo && root.notification.markup) ? root.notification.markup : root.notificationPlainBody
                bodyFormat: (!root.notification.demo && root.notification.markup) ? Text.RichText : Text.PlainText
                bodyMaximumLines: (root.notification.actions || []).length > 0 ? 4 : 6
                headingMaximumLines: 2
                showSource: Boolean(root.notification.source)
                severity: root.notification.severity || 0
                MouseArea {
                    anchors.fill: parent
                    anchors.rightMargin: notificationCard.dismissButton.width + Tokens.space16
                    onClicked: {
                        const id = root.notification.id;
                        root.notificationActivated(id);
                        root.notificationSource.advancePopup();
                    }
                }
                Connections {
                    target: notificationCard.dismissButton
                    function onClicked(): void {
                        root.notificationSource.dismiss(root.notification.id);
                    }
                }
            }
            ProgressBar {
                visible: (root.notification.progress ?? -1) >= 0
                Layout.fillWidth: true
                from: 0
                to: 100
                value: Math.max(0, Math.min(100, root.notification.progress || 0))
                Accessible.name: root.notificationHeadingText
            }
            Flow {
                id: actionsFlow
                visible: (root.notification.actions || []).length > 0
                Layout.fillWidth: true
                spacing: Tokens.space8
                Repeater {
                    model: (root.notification.actions || []).slice(0, 3)
                    delegate: ActionButton {
                        required property var modelData
                        text: modelData.label
                        onClicked: root.notificationSource.invokeAction(root.notification.id, modelData.key)
                    }
                }
            }
        }
    }

    Timer {
        interval: root.eventPriority >= 6 ? 7000 : 4500
        running: !root.idle && !root.expanded && !root.displayingNotification && !Tokens.reducedMotion
        repeat: false
        onTriggered: root.returnToIdle()
    }
}
