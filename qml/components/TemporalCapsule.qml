// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import QtQuick.Controls
import KLDE.Backends

Button {
    id: root
    // Compatibility for existing preview callers; sizeMode is the public sizing contract.
    property bool compact: true
    property bool showTime: true
    property string sizeMode: compact ? "standard" : "expanded"
    property var readingOverride: null
    readonly property var reading: readingOverride || Shell.time.reading
    readonly property bool rainy: reading.phase === "rainy-evening"
    readonly property bool expanded: sizeMode === "expanded"
    readonly property int contentInset: expanded ? Tokens.temporalExpandedInset : sizeMode === "compact" ? Tokens.temporalCompactInset : Tokens.temporalInset
    readonly property Item debugContentItem: temporalText.textColumn
    readonly property Item debugTextItem: temporalText.timeLabel
    implicitWidth: expanded ? Tokens.temporalExpandedWidth : sizeMode === "compact" ? Tokens.temporalCompactWidth : Tokens.temporalWidth
    implicitHeight: expanded ? Tokens.temporalExpandedHeight : sizeMode === "compact" ? Tokens.temporalCompactHeight : Tokens.temporalHeight
    // Layout owns these dimensions. Animating them races native input regions
    // and leaves the landscape temporarily at the preceding geometry.
    padding: 0
    topInset: 0
    bottomInset: 0
    leftInset: 0
    rightInset: 0
    Accessible.name: reading.timeText + ", " + I18n.t("temporal.phase." + reading.phase) + ", " + I18n.t("temporal.season." + reading.season) + ", " + I18n.t(reading.mock ? "temporal.mock" : "temporal.system")
    HoverHint {
        control: root
        hovering: root.hovered
        pressed: root.down
        text: root.Accessible.name
    }
    background: TemporalLandscape {
        anchors.fill: parent
        sizeMode: root.sizeMode
        reading: root.reading
    }
    contentItem: Item {
        TemporalTextForm {
            id: temporalText
            anchors.fill: parent
            expanded: root.expanded
            showTime: root.showTime
            inset: root.contentInset
            timePixelSize: root.expanded ? Tokens.temporalExpandedFont : root.sizeMode === "compact" ? Tokens.temporalCompactFont : Tokens.temporalFont
            timeText: root.reading.timeText
            phaseText: I18n.t("temporal.phase." + root.reading.phase)
        }
        Rectangle {
            anchors.fill: parent
            radius: height / 2
            color: "transparent"
            border.width: root.visualFocus ? Tokens.space2 : Tokens.space1
            border.color: root.visualFocus ? Tokens.primary : root.hovered ? Tokens.temporalText : Tokens.temporalEdge
        }
        GeometryDebugOverlay {
            anchors.fill: parent
            debugEnabled: Tokens.debugGeometry
            targetItems: [root]
            contentItems: [temporalText.textColumn]
            textItems: [temporalText.timeLabel, temporalText.phaseLabel]
        }
    }
}
