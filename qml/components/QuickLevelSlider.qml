// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Owo.Visuals
import Owo.Controls

// The value and moved signal are the real Qt Slider API used by the backend.
OwoSlider {
    id: control
    property string label: ""
    property string glyph: "volume"
    property string unavailableLabel: ""
    from: 0
    to: 100
    stepSize: 1
    implicitHeight: Math.max(Math.round(48 * Tokens.densityScale), caption.implicitHeight + 34)
    topPadding: caption.implicitHeight + 4
    bottomPadding: 0
    Accessible.name: !enabled && unavailableLabel ? label + ", " + unavailableLabel : label
    SmoothWheelHandler {
        enabled: control.enabled
        onStepY: delta => {
            const next = Math.max(control.from, Math.min(control.to, Math.round(control.value) + delta));
            if (next !== control.value) {
                control.value = next;
                control.moved();
            }
        }
    }
    RowLayout {
        id: caption
        x: control.leftPadding
        width: control.availableWidth
        spacing: 8
        Glyph {
            name: control.glyph
            lightInk: Tokens.glassDark
            tintColor: control.enabled ? Tokens.glassPrimary : Tokens.glassTextDisabled
            Layout.preferredWidth: 16
            Layout.preferredHeight: 16
            Accessible.ignored: true
        }
        Label {
            Layout.fillWidth: true
            text: control.label
            font: Tokens.caption
            color: control.enabled ? Tokens.glassTextPrimary : Tokens.glassTextDisabled
            elide: Text.ElideRight
            Accessible.ignored: true
        }
        Label {
            text: !control.enabled && control.unavailableLabel ? control.unavailableLabel : Math.round(control.value) + "%"
            font: Tokens.label
            color: control.enabled ? Tokens.glassTextPrimary : Tokens.glassTextDisabled
            Accessible.ignored: true
        }
    }
}
