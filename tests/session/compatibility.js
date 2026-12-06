// SPDX-License-Identifier: GPL-3.0-or-later
// Loaded only into the private cloud KWin by installed-client.sh.
function reportCompatibility() {
    const windows = workspace.windowList();
    for (const window of windows) {
        const name = String(window.resourceClass).toLowerCase();
        if (name.includes("gnome.calculator") || name.includes("gnome-calculator"))
            window.frameGeometry = {x: 120, y: 150, width: 480, height: 600};
        else if (name.includes("kcalc"))
            window.frameGeometry = {x: 760, y: 150, width: 480, height: 600};
    }
    print("OWODE_COMPAT_WINDOWS:" + JSON.stringify(windows.map(window => ({
        caption: window.caption, appId: String(window.resourceClass), pid: window.pid,
        normal: window.normalWindow, desktop: window.desktopWindow, dock: window.dock
    }))));
}
workspace.windowAdded.connect(reportCompatibility);
reportCompatibility();

function reportExchange() {
    const windows = workspace.windowList().filter(window =>
        window.caption.startsWith("owoDE Data Exchange ("));
    print("OWODE_EXCHANGE_WINDOWS:" + JSON.stringify(windows.map(window => ({
        pid: window.pid, x: window.clientGeometry.x, y: window.clientGeometry.y,
        width: window.clientGeometry.width, height: window.clientGeometry.height
    }))));
}

function placeExchange(window) {
    if (!window.caption.startsWith("owoDE Data Exchange ("))
        return;
    window.frameGeometry = {x: window.caption.includes("(wayland)") ? 120 : 860,
        y: 200, width: 500, height: 380};
    window.frameGeometryChanged.connect(reportExchange);
    reportExchange();
}

workspace.windowAdded.connect(placeExchange);
workspace.windowList().forEach(placeExchange);
