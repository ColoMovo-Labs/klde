// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Owo.Visuals
import Owo.Controls
import KLDE.Backends

RowLayout {
    id: root
    required property string outputName
    property var controller: Shell.displayScale
    readonly property var percentages: [75, 100, 125, 150, 175, 200, 225, 250, 275, 300]
    readonly property var output: controller.outputs.find(item => item.name === outputName)
    readonly property int actualPercent: output ? Math.round(output.scale * 100) : 0
    property int selectedPercent: actualPercent || 100
    spacing: Tokens.space8
    Label {
        text: I18n.t("settings.displays.scale")
        font: Tokens.body
        color: Tokens.textPrimary
        Layout.fillWidth: true
    }
    OwoSelect {
        id: scaleChoice
        objectName: "displayScaleChoice-" + root.outputName
        Accessible.name: I18n.t("settings.displays.scale") + " · " + root.outputName
        model: root.percentages.map(percent => percent + "%")
        currentIndex: root.percentages.indexOf(root.selectedPercent)
        enabled: root.output !== undefined && root.controller.available && !root.controller.busy && !root.controller.pendingConfirmation
        Layout.preferredWidth: 112
        onActivated: index => root.selectedPercent = root.percentages[index]
    }
    OwoButton {
        objectName: "displayScaleApply-" + root.outputName
        text: I18n.t("settings.displays.scale.apply")
        emphasized: true
        enabled: scaleChoice.enabled && root.selectedPercent !== root.actualPercent
        onClicked: root.controller.apply(root.outputName, root.selectedPercent)
    }
    Connections {
        target: root.controller
        function onChanged(): void {
            if (!root.controller.busy && root.actualPercent > 0)
                root.selectedPercent = root.actualPercent;
        }
    }
}
