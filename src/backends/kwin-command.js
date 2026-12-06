// SPDX-License-Identifier: GPL-3.0-or-later
"use strict";
const command = @COMMAND@;
let accepted = false;
let deferred = false;
const window = workspace.windowList().find(w => String(w.internalId) === command.window);
const desktop = workspace.desktops.find(d => String(d.id) === command.desktop);
function canMigrate() {
    return window && window.normalWindow && !window.dialog && !window.transient &&
        !window.deleted && !window.hidden && !window.skipTaskbar && window.resizeable !== false &&
        window.desktops.length === 1 && String(window.desktops[0].id) === command.source &&
        (command.layout === 0 || command.layout === 1);
}
function moveForLayout(target) {
    if (!target || !canMigrate()) return false;
    const follow = workspace.activeWindow === window && !window.minimized;
    window.desktops = [target];
    const moved = window.desktops.length === 1 && window.desktops[0] === target;
    if (moved && follow) {
        workspace.currentDesktop = target;
        workspace.activeWindow = window;
    }
    return moved;
}
function finish(result) {
    callDBus(@DESTINATION@, @OBJECT_PATH@, "org.owode.KWinBridge1", "commandFinished",
        @TOKEN@, command.id, result);
}
if (command.operation === "create-workspace" && workspace.desktops.length < 20) {
    workspace.createDesktop(workspace.desktops.length, command.name);
    accepted = true;
} else if (command.operation === "rename-workspace" && desktop) {
    desktop.name = command.name;
    accepted = true;
} else if (command.operation === "remove-workspace" && desktop && workspace.desktops.length > 1) {
    workspace.removeDesktop(desktop);
    accepted = true;
} else if (command.operation === "workspace" && desktop) {
    workspace.currentDesktop = desktop;
    accepted = true;
} else if (window && (window.normalWindow || window.dialog) && !window.skipTaskbar) {
    if (command.operation === "activate") {
        if (window.desktops.length && !window.desktops.includes(workspace.currentDesktop))
            workspace.currentDesktop = window.desktops[0];
        window.minimized = false;
        workspace.activeWindow = window;
        // Reassert stacking for an instance which already held keyboard focus.
        // This is a normal raise, never a persistent keep-above window rule.
        if (workspace.activeWindow === window)
            workspace.slotWindowRaise();
        accepted = true;
    } else if (command.operation === "close" && window.closeable) {
        window.closeWindow();
        accepted = true;
    } else if (command.operation === "move" && desktop) {
        window.desktops = [desktop];
        accepted = true;
    } else if (command.operation === "migrate") {
        accepted = moveForLayout(desktop);
    } else if (command.operation === "migrate-new" && canMigrate() && workspace.desktops.length < 20) {
        const previous = new Set(workspace.desktops.map(d => String(d.id)));
        workspace.createDesktop(workspace.desktops.length, "");
        const added = workspace.desktops.filter(d => !previous.has(String(d.id)));
        if (added.length === 1) {
            const id = String(added[0].id);
            deferred = true;
            // The bridge moves the window only after the reporter confirms this layout.
            callDBus(@DESTINATION@, @OBJECT_PATH@, "org.owode.KWinBridge1", "migrationWorkspaceCreated",
                @TOKEN@, command.id, id, function (saved) {
                    finish(saved === true);
                });
        }
    }
}
if (!deferred) finish(accepted);
