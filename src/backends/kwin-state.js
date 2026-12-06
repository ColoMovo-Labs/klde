// SPDX-License-Identifier: GPL-3.0-or-later
// Original owoDE adapter. Placeholders are serialized JSON strings, never code
// obtained from an application. This script runs only in the selected KWin.
"use strict";
const destination = @DESTINATION@;
const objectPath = @OBJECT_PATH@;
const token = @TOKEN@;
// KWin 6.1+ treats modifier-only keys as regular global shortcuts.
registerShortcut("owode-launcher-meta", "owoDE Applications (Super)", "Meta", function () {
    callDBus(destination, objectPath, "org.owode.KWinBridge1", "shortcutActivated", token, "launcher");
});
registerShortcut("owode-launcher", "owoDE Applications", "Meta+Space", function () {
    callDBus(destination, objectPath, "org.owode.KWinBridge1", "shortcutActivated", token, "launcher");
});
// Workspace shortcuts are populated only by the owned owoDE login session.
for (const binding of @WORKSPACE_SHORTCUTS@) {
    registerShortcut("owode-" + binding.id.replace(".", "-"), "owoDE: " + binding.label,
        binding.sequence, function () {
            callDBus(destination, objectPath, "org.owode.KWinBridge1", "shortcutActivated", token, binding.id);
        });
}
const timer = new QTimer();
timer.singleShot = true;
timer.interval = 0;
let sequence = 0;
let sending = false;
let dirty = false;
const watchedDesktops = new Set();
let policy = {layouts: {}};
let policyReady = false;
let refreshingPolicy = false;
const originalFrames = new Map();
const interactive = new Set();
let layoutState = new Map();
// Geometry feeds only the dock's overlap test. Coalesce move/resize bursts so
// dragging a window sends a few snapshots per second, not one per frame.
const geometryTimer = new QTimer();
geometryTimer.singleShot = true;
geometryTimer.interval = 150;

function desktopId(desktop) { return desktop ? String(desktop.id) : ""; }
function modeFor(desktop) {
    const mode = Number(policy.layouts[desktopId(desktop)] || 0);
    return mode === 1 ? 1 : 0;
}
function desktopFor(window) {
    return window.desktops.includes(workspace.currentDesktop) ? workspace.currentDesktop :
        window.desktops.length ? window.desktops[0] : workspace.currentDesktop;
}
function isLayoutManaged(window) {
    return window.normalWindow && !window.dialog && !window.transient &&
        !window.skipTaskbar && !window.deleted && !window.hidden &&
        window.resizeable !== false && window.desktops.length === 1;
}
function frameCopy(rect) {
    return {x: rect.x, y: rect.y, width: rect.width, height: rect.height};
}
function sameFrame(first, second) {
    return Math.abs(first.x - second.x) < 1 && Math.abs(first.y - second.y) < 1 &&
        Math.abs(first.width - second.width) < 1 && Math.abs(first.height - second.height) < 1;
}
function setFrame(window, frame) {
    if (sameFrame(window.frameGeometry, frame))
        return;
    // Maximization belongs to the user/client, never clear it during a reflow.
    if (Number(window.maximizeMode || 0) !== 0 || window.fullScreen)
        return;
    window.frameGeometry = frame;
}
function floatingFrame(window, saved) {
    const area = workspace.clientArea(KWin.WorkArea, window);
    const minimum = window.minSize || {width: 1, height: 1};
    const frame = {width: Math.max(minimum.width, Math.min(saved.width, area.width)),
        height: Math.max(minimum.height, Math.min(saved.height, area.height))};
    frame.x = Math.max(area.x, Math.min(saved.x, area.x + area.width - Math.min(frame.width, area.width)));
    frame.y = Math.max(area.y, Math.min(saved.y, area.y + area.height - Math.min(frame.height, area.height)));
    return frame;
}
function fitTracks(minimums, start, extent, gap) {
    let remaining = Math.floor(extent - (minimums.length - 1) * gap);
    if (minimums.reduce((sum, size) => sum + size, 0) > remaining)
        return null;

    // Reserve the largest minimums first, then divide the remaining space as
    // evenly as possible. Keep the original track order for placement.
    const order = minimums.map((_, index) => index)
        .sort((a, b) => minimums[b] - minimums[a]);
    const sizes = Array(minimums.length);
    order.forEach((index, position) => {
        sizes[index] = Math.max(minimums[index], Math.floor(remaining / (order.length - position)));
        remaining -= sizes[index];
    });
    return sizes.map(size => {
        const track = {start, size};
        start += size + gap;
        return track;
    });
}
function classicGrid(windows, area, gap) {
    const minimums = windows.map(window => window.minSize || {width: 1, height: 1});
    for (let columns = windows.length; columns > 0; --columns) {
        const widths = Array(columns).fill(1);
        const heights = Array(Math.ceil(windows.length / columns)).fill(1);
        minimums.forEach((size, index) => {
            const column = index % columns;
            const row = Math.floor(index / columns);
            widths[column] = Math.max(widths[column], Math.ceil(size.width));
            heights[row] = Math.max(heights[row], Math.ceil(size.height));
        });
        const horizontal = fitTracks(widths, area.x, area.width, gap);
        if (!horizontal)
            continue;
        const vertical = fitTracks(heights, area.y, area.height, gap);
        if (vertical)
            return {horizontal, vertical};
    }
    return null;
}
function reflow() {
    layoutState = new Map();
    const groups = new Map();
    const windows = workspace.windowList();
    const alive = new Set(windows.map(w => String(w.internalId)));
    for (const id of originalFrames.keys()) {
        if (!alive.has(id)) originalFrames.delete(id);
    }
    for (const window of windows) {
        const id = String(window.internalId);
        const desktop = desktopFor(window);
        const mode = modeFor(desktop);
        const eligible = isLayoutManaged(window);
        const original = originalFrames.get(id);
        if (window.fullScreen || Number(window.maximizeMode || 0) !== 0) {
            // Retain pre-tiling geometry while the client owns fullscreen. It
            // can be restored after leaving fullscreen, not overwritten now.
            layoutState.set(id, eligible ? {floating: mode === 0, layout: mode}
                                         : {floating: true, layout: 0});
            continue;
        }
        if (!mode || !eligible) {
            if (original && !interactive.has(id) && !window.minimized && !window.hidden) {
                // A Wayland client can still have its tiled size while it applies
                // the restore request. Keep the original across a rapid retile.
                if (!original.requested) {
                    original.requested = floatingFrame(window, original.frame);
                    setFrame(window, original.requested);
                }
                if (sameFrame(window.frameGeometry, original.requested))
                    originalFrames.delete(id);
            }
            // KWin snapping may change geometry in F, but does not turn the
            // workspace into T or take away the application's window controls.
            layoutState.set(id, {floating: true, layout: 0});
            continue;
        }
        layoutState.set(id, {floating: false, layout: mode});
        if (window.minimized || interactive.has(id) || !window.output)
            continue;
        if (original)
            original.requested = null;
        else
            originalFrames.set(id, {frame: frameCopy(window.frameGeometry), requested: null});
        const key = desktopId(desktop) + "/" + String(window.output.name);
        if (!groups.has(key)) groups.set(key, []);
        groups.get(key).push(window);
    }
    for (const group of groups.values()) {
        const first = group[0];
        const area = workspace.clientArea(KWin.WorkArea, first);
        const gap = 12;
        const usable = {x: area.x + gap, y: area.y + gap,
            width: Math.max(1, area.width - gap * 2), height: Math.max(1, area.height - gap * 2)};
        const minimum = window => ({width: window.minSize ? window.minSize.width : 1,
            height: window.minSize ? window.minSize.height : 1});
        // Prefer one full-height row. Try more rows before leaving any
        // window that cannot fit out of the grid.
        const pending = [...group];
        let grid = classicGrid(pending, usable, gap);
        while (!grid && pending.length > 0) {
            const oversized = pending.reduce((a, b) =>
                minimum(a).width * minimum(a).height >= minimum(b).width * minimum(b).height ? a : b);
            pending.splice(pending.indexOf(oversized), 1);
            layoutState.set(String(oversized.internalId), {floating: true, layout: 0});
            grid = classicGrid(pending, usable, gap);
        }
        if (grid) pending.forEach((window, index) => {
            const column = grid.horizontal[index % grid.horizontal.length];
            const row = grid.vertical[Math.floor(index / grid.horizontal.length)];
            setFrame(window, {x: column.start, y: row.start, width: column.size, height: row.size});
        });
    }
}
function refreshPolicy() {
    if (refreshingPolicy) return;
    refreshingPolicy = true;
    callDBus(destination, objectPath, "org.owode.KWinBridge1", "layoutPolicy", token, function (json) {
        refreshingPolicy = false;
        try {
            const next = JSON.parse(json);
            if (next.layouts) policy = next;
        } catch (error) { print("owoDE layout policy: " + error); }
        policyReady = true;
        schedule();
    });
}
function schedule() {
    dirty = true;
    if (!sending && !timer.active) timer.start();
}
function publish() {
    if (!policyReady) { refreshPolicy(); return; }
    dirty = false;
    sending = true;
    reflow();
    const desktops = workspace.desktops.map(d => ({id: desktopId(d), name: String(d.name), layout: modeFor(d)}));
    const order = workspace.stackingOrder;
    const windows = workspace.windowList().filter(w =>
        (w.normalWindow || w.dialog) && !w.skipTaskbar && !w.deleted
    ).sort((a, b) => order.indexOf(a) - order.indexOf(b)).map(w => ({
        id: String(w.internalId), applicationId: String(w.desktopFileName),
        resourceClass: String(w.resourceClass), resourceName: String(w.resourceName),
        title: String(w.caption).slice(0, 2048), active: w === workspace.activeWindow,
        minimized: w.minimized, desktops: w.desktops.map(desktopId),
        pid: Number(w.pid), floating: (layoutState.get(String(w.internalId)) || {floating: true}).floating,
        layout: (layoutState.get(String(w.internalId)) || {layout: 0}).layout,
        closeable: w.closeable, fullScreen: w.fullScreen, canMigrate: isLayoutManaged(w),
        output: w.output ? String(w.output.name) : "",
        geometry: {x: w.frameGeometry.x, y: w.frameGeometry.y,
                   width: w.frameGeometry.width, height: w.frameGeometry.height}
    }));
    callDBus(destination, objectPath, "org.owode.KWinBridge1", "snapshot", token,
        JSON.stringify({schema: 1, sequence: ++sequence, desktops: desktops,
            currentDesktop: desktopId(workspace.currentDesktop), windows: windows}),
        function () {
            sending = false;
            if (dirty) schedule();
        });
}
function scheduleGeometry() {
    if (!geometryTimer.active) geometryTimer.start();
}
function watch(window) {
    // Only state that feeds shell models is observed. Paint/cursor changes are
    // ignored; geometry changes are coalesced by geometryTimer.
    for (const name of ["captionChanged", "desktopFileNameChanged", "windowClassChanged", "activeChanged", "desktopsChanged",
                        "minimizedChanged", "skipTaskbarChanged", "stackingOrderChanged",
                        "closeableChanged", "fullScreenChanged", "maximizedChanged", "transientChanged", "hiddenChanged", "outputChanged"]) {
        if (window[name]) window[name].connect(schedule);
    }
    if (window.frameGeometryChanged) window.frameGeometryChanged.connect(scheduleGeometry);
    if (window.interactiveMoveResizeStarted) window.interactiveMoveResizeStarted.connect(function () {
        const id = String(window.internalId);
        if (originalFrames.get(id)?.requested)
            originalFrames.delete(id);
        interactive.add(id);
    });
    if (window.interactiveMoveResizeFinished) window.interactiveMoveResizeFinished.connect(function () {
        interactive.delete(String(window.internalId));
        schedule();
    });
    schedule();
}
function watchDesktops() {
    for (const desktop of workspace.desktops) {
        const id = desktopId(desktop);
        if (!watchedDesktops.has(id)) {
            watchedDesktops.add(id);
            desktop.nameChanged.connect(schedule);
        }
    }
    schedule();
}
timer.timeout.connect(publish);
geometryTimer.timeout.connect(schedule);
workspace.windowAdded.connect(watch);
workspace.windowRemoved.connect(schedule);
workspace.windowActivated.connect(schedule);
workspace.currentDesktopChanged.connect(schedule);
workspace.desktopsChanged.connect(watchDesktops);
workspace.screensChanged.connect(schedule);
options.configChanged.connect(refreshPolicy);
workspace.windowList().forEach(watch);
watchDesktops();
refreshPolicy();
