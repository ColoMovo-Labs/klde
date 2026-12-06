// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import QtQuick.Controls
import QtQuick.Layouts
import KLDE.Backends

TelemetryCellForm {
    id: root
    required property string moduleId
    objectName: "telemetryCell-" + moduleId
    readonly property var cells: Shell.telemetry.cells
    readonly property var reading: cells.find(c => c.id === moduleId) || ({
            value: "—",
            severity: 0,
            available: false
        })
    iconName: moduleId === "temperature" ? "thermometer" : moduleId
    valueText: Shell.windowManager.capabilities.mock || live ? reading.value : "—"
    severity: live || Shell.windowManager.capabilities.mock ? reading.severity : 0
    readonly property bool live: Shell.state.livePaths.some(path => path.startsWith(moduleId === "temperature" ? "cpu.temperature" : moduleId + "."))
    Accessible.name: (live ? "" : I18n.t("settings.mock.badge") + ", ") + I18n.t("lab.module." + moduleId) + ", " + valueText + (valueText !== "—" ? "" : ", " + I18n.t("lab.unavailable"))
    HoverHint {
        control: root
        hovering: root.hovered
        pressed: root.down
        text: root.Accessible.name
    }
}
