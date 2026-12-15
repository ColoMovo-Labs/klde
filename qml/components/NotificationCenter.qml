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
    objectName: "notificationCenter"
    heading: I18n.t("lab.center.notifications")
    subtitle: I18n.date(Shell.state.snapshot.time, false)
    property string focusedNotificationId: ""
    readonly property var snapshot: Shell.state.snapshot

    ColumnLayout {
        Layout.fillWidth: true
        spacing: Tokens.space16
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Label {
                    text: I18n.t("lab.center.count").arg(Shell.notifications.count)
                    font: Tokens.label
                    color: Tokens.glassTextPrimary
                    Layout.fillWidth: true
                }
                Label {
                    visible: root.snapshot.notifications.dnd
                    text: I18n.t("lab.dnd")
                    font: Tokens.caption
                    color: Tokens.warning
                }
            }
            ShellIconButton {
                id: dndBellButton
                objectName: "notificationDndToggle"
                iconName: root.snapshot.notifications.dnd ? "bell-off" : "bell"
                toggle: true
                selected: root.snapshot.notifications.dnd
                text: I18n.t("yunshuang.notification.dnd-hint")
                onClicked: Shell.state.requestValue("notifications.dnd", !root.snapshot.notifications.dnd)
            }
        }
        Label {
            visible: Shell.notifications.native && !Shell.notifications.available
            text: I18n.t("notification.service.readonly")
            font: Tokens.body
            color: Tokens.glassTextSecondary
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        Label {
            visible: Shell.notifications.count === 0
            text: I18n.t("friendly.notifications.empty")
            font: Tokens.body
            color: Tokens.glassTextSecondary
        }
        Repeater {
            model: Shell.notifications
            delegate: ColumnLayout {
                id: record
                required property string notificationId
                required property string sourceName
                required property string titleId
                required property string bodyId
                required property string titleText
                required property string bodyMarkup
                required property string notificationIcon
                required property var notificationActions
                required property int notificationProgress
                required property int severity
                required property bool demo
                required property bool groupStart
                Layout.fillWidth: true
                spacing: Tokens.space8
                Label {
                    visible: !record.demo && record.groupStart
                    text: record.sourceName
                    textFormat: Text.PlainText
                    font: Tokens.label
                    color: Tokens.textSecondary
                }
                NotificationCardForm {
                    id: card
                    Layout.fillWidth: true
                    sourceName: record.sourceName
                    showSource: record.demo
                    heading: record.demo ? I18n.t(record.titleId) : record.titleText
                    body: record.demo ? I18n.t(record.bodyId) : record.bodyMarkup
                    bodyFormat: record.demo ? Text.PlainText : Text.RichText
                    iconName: record.notificationIcon
                    severity: record.severity
                    highlighted: root.focusedNotificationId === record.notificationId
                    onHighlightedChanged: if (highlighted)
                        Qt.callLater(() => root.ensureVisible(record))
                    Connections {
                        target: card.dismissButton
                        function onClicked(): void {
                            Shell.notifications.dismiss(record.notificationId);
                        }
                    }
                    Connections {
                        target: card.bodyLabel
                        function onLinkActivated(link: string): void {
                            if (/^(https?:|mailto:)/i.test(link))
                                Qt.openUrlExternally(link);
                        }
                    }
                }
                RowLayout {
                    visible: record.notificationProgress >= 0
                    Layout.fillWidth: true
                    ProgressBar {
                        objectName: "notificationProgress"
                        Layout.fillWidth: true
                        from: 0
                        to: 100
                        value: record.notificationProgress
                        Accessible.name: card.heading
                    }
                    Label {
                        text: I18n.number(record.notificationProgress, 0) + "%"
                        font: Tokens.label
                        color: Tokens.textSecondary
                    }
                }
                Flow {
                    Layout.fillWidth: true
                    spacing: Tokens.space8
                    Repeater {
                        model: record.notificationActions
                        delegate: OwoButton {
                            required property var modelData
                            text: modelData.label
                            onClicked: Shell.notifications.invokeAction(record.notificationId, modelData.key)
                        }
                    }
                    OwoButton {
                        objectName: "notificationTodo-" + record.notificationId
                        enabled: Shell.todos.writable && card.heading.trim().length > 0
                        text: I18n.t("temporal.todo.pin")
                        onClicked: {
                            if (Shell.todos.add(card.heading, record.sourceName))
                                Shell.showNotice(I18n.t("temporal.todo.pinned"));
                        }
                    }
                }
            }
        }
    }

    footer: ColumnLayout {
        visible: Shell.notifications.count > 0
        spacing: Tokens.space8
        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.space8
            OwoButton {
                objectName: "pinTopNotificationTodo"
                text: I18n.t("temporal.todo.pin")
                enabled: Shell.todos.writable && Shell.notifications.count > 0
                onClicked: {
                    const entry = Shell.notifications.entryAt(0);
                    if (!entry || !entry.id)
                        return;
                    const source = entry.source || "owoDE";
                    const demo = Boolean(entry.demo);
                    const heading = demo ? I18n.t(entry.titleId) : (entry.title || source);
                    if (Shell.todos.add(heading, source))
                        Shell.showNotice(I18n.t("temporal.todo.pinned"));
                }
            }
            OwoButton {
                objectName: "clearNotifications"
                Layout.fillWidth: true
                text: I18n.t("lab.center.clear")
                enabled: Shell.notifications.count > 0
                onClicked: Shell.notifications.clearAll()
            }
        }
    }
}
