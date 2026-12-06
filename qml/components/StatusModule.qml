// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import Owo.Visuals
import KLDE.Backends

StatusCapsule {
    id: root
    objectName: "statusModule-" + module.id
    required property var module
    property bool condensed: false
    property real ribbonAnchorX: -1
    readonly property var snapshot: Shell.state.snapshot
    readonly property var alerts: Shell.state.alerts
    readonly property var weather: Shell.weather
    readonly property string moduleId: module.id
    readonly property var currentMethod: moduleId === "input" && !Shell.input.simulated
                                         ? Shell.input.methods.find(method => method.id === Shell.input.currentId) : null
    readonly property var appSummaries: Shell.notifications.appCounts || []
    property int appCycleIndex: 0
    readonly property var currentAppEntry: (Shell.notifications.count >= 0 && appSummaries.length > 0)
                                           ? Shell.notifications.appCountAt(appCycleIndex) : ({})
    readonly property int highestTaskProgress: {
        let best = -1;
        for (const item of appSummaries) {
            if (item.progress !== undefined && item.progress >= 0)
                best = Math.max(best, item.progress);
        }
        return best;
    }
    signal invoked(string moduleId)
    label: {
        if (moduleId === "notifications" && !snapshot.notifications.dnd && appSummaries.length > 0) {
            const parts = appSummaries.map(a => a.progress >= 0 ? a.source + " " + a.progress + "%" : a.source + " " + a.count);
            return parts.join(" · ");
        }
        return currentMethod && currentMethod.name
               ? I18n.t(module.titleId) + " · " + currentMethod.name : I18n.t(module.titleId);
    }
    iconName: {
        switch (moduleId) {
        case "context":
            return Shell.applications.activeIcon;
        case "weather":
            return weather.available && weather.conditionId !== "weather.condition.unknown"
                   ? "weather-" + weather.conditionId.split(".").pop() : "weather";
        case "network":
            if (!snapshot.network.enabled)
                return "wifi-off";
            if (!snapshot.network.connected || !snapshot.network.internet)
                return "wifi-alert";
            return "wifi";
        case "bluetooth":
            return snapshot.bluetooth.enabled ? "bluetooth" : "bluetooth-off";
        case "audio":
            return snapshot.audio.muted ? "volume-off" : "volume";
        case "microphone":
            return (snapshot.capabilities.microphone && snapshot.audio.microphoneMuted) ? "microphone-off" : "microphone";
        case "notifications":
            return snapshot.notifications.dnd ? "bell-off" : "bell";
        case "battery":
            return (snapshot.capabilities.battery && snapshot.battery.charging) ? "battery-charging" : "battery";
        default:
            return module.icon === "klde" ? Branding.iconName : module.icon;
        }
    }
    prominent: moduleId === "time"
    detailed: !condensed && !Shell.ribbon.compact && Tokens.densityMode === 0
    taskProgress: moduleId === "notifications" && !snapshot.notifications.dnd ? highestTaskProgress : -1
    valueText: {
        switch (moduleId) {
        case "weather":
            return weather.available ? I18n.number(weather.temperature, 0) + "°" : "—";
        case "context":
            if (!Shell.windowManager.capabilities.mock && !Shell.windowManager.capabilities.available)
                return "—";
            return Shell.applications.activeApplication === "desktop" ? I18n.t("lab.desktop") : Shell.applications.preview ? I18n.s(Shell.applications.activeName) : Shell.applications.activeName;
        case "date":
            return I18n.date(Shell.time.reading.dateTime, true);
        case "time":
            return Shell.time.reading.timeText;
        case "cpu":
            return I18n.number(snapshot.cpu.usage, 0);
        case "memory":
            return I18n.number(snapshot.memory.usedPercent, 0);
        case "temperature":
            return snapshot.capabilities.sensors ? I18n.number(snapshot.cpu.temperature, 0) + "°" : "—";
        case "battery":
            return snapshot.capabilities.battery ? I18n.number(snapshot.battery.percent, 0) + "%" : "—";
        case "scene":
            return Tokens.densityMode === 0 ? I18n.t("lab.scene." + snapshot.powerScene) : "";
        case "network":
            return snapshot.network.connected && snapshot.network.internet && snapshot.network.strength < 30
                   ? I18n.number(snapshot.network.strength, 0) + "%" : "";
        case "bluetooth":
            return snapshot.bluetooth.enabled && snapshot.bluetooth.connectedDevices > 0
                   ? snapshot.bluetooth.connectedDevices.toString() : "";
        case "audio":
            return snapshot.audio.muted || condensed || Tokens.densityMode === 2 ? "" : I18n.number(snapshot.audio.volume, 0);
        case "microphone":
            return snapshot.capabilities.microphone ? "" : "—";
        case "input":
            if (Shell.input.simulated)
                return !snapshot.input.available ? "!" : snapshot.input.currentId === "pinyin" ? snapshot.input.simplified ? "拼" : "繁" : "EN";
            return !condensed && currentMethod && currentMethod.name && !Shell.input.currentId.startsWith("keyboard-")
                   ? currentMethod.name + " · " + Shell.input.indicator : Shell.input.indicator;
        case "notifications":
            if (Shell.notifications.native && !Shell.notifications.available)
                return "—";
            if (snapshot.notifications.dnd)
                return "";
            if (!condensed && !hovered && Tokens.densityMode < 2 && currentAppEntry && currentAppEntry.source) {
                if (currentAppEntry.progress !== undefined && currentAppEntry.progress >= 0)
                    return currentAppEntry.progress + "%";
                const shortName = currentAppEntry.source.length <= 4 ? currentAppEntry.source : currentAppEntry.source.slice(0, 3);
                return shortName + " " + currentAppEntry.count;
            }
            return Shell.notifications.unreadCount.toString();
        default:
            return "";
        }
    }
    Accessible.name: moduleId === "notifications" && (!Shell.notifications.native || Shell.notifications.available)
                     ? I18n.t("notification.unread-count").arg(Shell.notifications.unreadCount.toString())
                     : label + (valueText.length > 0 ? ", " + valueText : "") + (unavailable ? ", " + unavailableText : "")
    severity: alerts[moduleId] || 0
    active: moduleId === "notifications" && Shell.notifications.unreadCount > 0 || moduleId === "input" && (!Shell.input.simulated ? Shell.input.currentId.length > 0 && !Shell.input.currentId.startsWith("keyboard-") : snapshot.input.currentId === "pinyin") || moduleId === "network" && snapshot.network.connected || moduleId === "scene"
    unavailable: moduleId === "bluetooth" && !snapshot.capabilities.bluetooth || moduleId === "temperature" && !snapshot.capabilities.sensors || moduleId === "input" && (!Shell.input.simulated ? !Shell.input.engineAvailable : !snapshot.input.available)
    meter: moduleId === "cpu" ? snapshot.cpu.usage : moduleId === "memory" ? snapshot.memory.usedPercent : -1
    onClicked: invoked(moduleId)
    Timer {
        interval: 3400
        repeat: true
        running: root.moduleId === "notifications" && !root.hovered && !root.snapshot.notifications.dnd && root.appSummaries.length > 1 && !Tokens.reducedMotion && !Shell.smokeTest && root.visible
        onTriggered: root.appCycleIndex = (root.appCycleIndex + 1) % root.appSummaries.length
    }
}
