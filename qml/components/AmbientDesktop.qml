// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

Item {
    id: root
    property bool mediaControls: true
    readonly property rect clockBounds: Qt.rect(x + composition.x + clock.x, y + composition.y + clock.y, clock.width, clock.height)
    readonly property var snapshot: Shell.state.snapshot
    readonly property bool focusMode: snapshot.appearance.focus
    readonly property bool detailsVisible: !focusMode && height >= Tokens.ambientMediaThreshold && height >= Tokens.ambientMediaMinimumHeight
    ColumnLayout {
        id: composition
        objectName: "ambientComposition"
        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.max(0, (root.height - height) / 2 - (root.detailsVisible ? Tokens.space32 : 0))
        width: Math.min(parent.width - Tokens.space32, Tokens.settingsWidth)
        spacing: Tokens.space16
        DisplayClock {
            id: clock
            pixelSize: Math.max(Tokens.workingClockSize, Math.min((root.width - Tokens.space32) / (Tokens.displayClockDigitWidth * 4 + Tokens.displayClockColonWidth), Tokens.ambientClockSize * Tokens.textScale, root.height * 0.48))
            Layout.preferredWidth: implicitWidth
            Layout.preferredHeight: implicitHeight
            Layout.alignment: Qt.AlignHCenter
        }
        Label {
            text: I18n.date(root.snapshot.time, false)
            font: Tokens.title
            color: Tokens.textPrimary
            Layout.alignment: Qt.AlignHCenter
        }
    }
    Label {
        objectName: "ambientWeather"
        visible: root.detailsVisible
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.margins: Tokens.space16
        width: parent.width * 0.42
        text: Shell.weather.available ? Shell.weather.location + " · " + I18n.t(Shell.weather.conditionId) + "  " + I18n.number(Shell.weather.temperature, 0) + "°" : I18n.t("friendly.weather.unavailable")
        font: Tokens.label
        color: Tokens.textSecondary
        wrapMode: Text.WordWrap
    }
    Rectangle {
        objectName: "ambientMediaCard"
        visible: root.detailsVisible && root.snapshot.media.available
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: Tokens.space16
        width: Math.min(Tokens.temporalExpandedWidth, parent.width * 0.48)
        height: media.implicitHeight + Tokens.space24
        color: Tokens.primaryContainer
        radius: Tokens.radiusL
        ColumnLayout {
            id: media
            anchors.centerIn: parent
            width: parent.width - Tokens.space24
            spacing: Tokens.space8
            Label {
                // Player metadata is untrusted: never interpret it as markup.
                textFormat: Text.PlainText
                text: {
                    const media = root.snapshot.media;
                    const title = media.title.length > 0 ? media.title : I18n.t("lab.media.track");
                    return media.artist.length > 0 ? title + " · " + media.artist : title;
                }
                color: Tokens.textPrimary
                font: Tokens.label
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                visible: root.mediaControls
                ActionButton {
                    text: "◀"
                    Accessible.name: I18n.t("lab.media.previous")
                    onClicked: Shell.previewAction("shell.media.previous")
                }
                ActionButton {
                    text: I18n.t(root.snapshot.media.playing ? "lab.media.pause" : "lab.media.play")
                    emphasized: true
                    onClicked: Shell.previewAction("shell.media")
                }
                ActionButton {
                    text: "▶"
                    Accessible.name: I18n.t("lab.media.next")
                    onClicked: Shell.previewAction("shell.media.next")
                }
            }
        }
    }
}
