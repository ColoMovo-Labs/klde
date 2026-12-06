#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise only a newly launched isolated gallery through the Linux AT-SPI bus."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

import pyatspi
from gi.repository import GLib


def walk(node):
    yield node
    for child in node:
        if child is not None:
            yield from walk(child)


def wait_for(function, label, timeout=15):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        context = GLib.MainContext.default()
        while context.pending():
            context.iteration(False)
        result = function()
        if result:
            return result
        time.sleep(0.1)
    raise AssertionError(label)


def find(root, name, role):
    return next((node for node in walk(root) if node.name == name and node.getRoleName() == role), None)


def invoke(node):
    actions = node.queryAction()
    assert actions.nActions > 0, node.name
    names = [actions.getName(index) for index in range(actions.nActions)]
    index = next((i for i, name in enumerate(names) if name.lower() in ("press", "click", "toggle")), 0)
    actions.doAction(index)
    return names


with tempfile.TemporaryDirectory(prefix="owode-gallery-atspi-") as directory:
    isolated = Path(directory)
    environment = os.environ.copy()
    environment.update({"XDG_CONFIG_HOME": str(isolated / "config"),
                        "XDG_CACHE_HOME": str(isolated / "cache"),
                        "QT_LINUX_ACCESSIBILITY_ALWAYS_ON": "1"})
    with (isolated / "gallery.log").open("w+") as log:
        process = subprocess.Popen([sys.argv[1], "--english"], env=environment, stdout=log, stderr=log)
        try:
            desktop = pyatspi.Registry.getDesktop(0)
            app = wait_for(lambda: next((node for node in desktop if node.get_process_id() == process.pid), None), "Gallery did not register on AT-SPI")
            # Tree diagnostics stay scoped to this newly launched process.
            print(json.dumps([{"name": node.name, "role": node.getRoleName(), "attributes": node.getAttributes()} for node in walk(app)], ensure_ascii=False), flush=True)
            button = wait_for(lambda: find(app, "filled", "button"), "Named filled button missing")
            toggle = wait_for(lambda: find(app, "Enable sample", "check box"), "Named switch missing")
            disabled = wait_for(lambda: find(app, "Disabled", "button"), "Disabled button missing")
            assert button.getState().contains(pyatspi.STATE_FOCUSABLE)
            button.queryComponent().grabFocus()
            wait_for(lambda: button.getState().contains(pyatspi.STATE_FOCUSED), "Keyboard focus not exposed")
            actions = invoke(button)
            wait_for(lambda: any(node.name == "Actions: 1" for node in walk(app)), "Accessible button action did not reach the real click handler")
            assert toggle.getState().contains(pyatspi.STATE_CHECKED)
            toggle_actions = invoke(toggle)
            wait_for(lambda: not toggle.getState().contains(pyatspi.STATE_CHECKED), "Switch state did not update on AT-SPI")
            assert not disabled.getState().contains(pyatspi.STATE_ENABLED)
            invoke(disabled)
            time.sleep(0.2)
            assert not any(node.name == "Actions: 2" for node in walk(app)), "Disabled accessible button fired"
            combo = wait_for(lambda: find(app, "Palette sample", "combo box"), "Named combo box missing")
            assert combo.getState().contains(pyatspi.STATE_FOCUSABLE)
            print(json.dumps({"applicationPid": process.pid, "buttonRole": button.getRoleName(),
                              "buttonActions": actions, "buttonAttributes": button.getAttributes(),
                              "switchRole": toggle.getRoleName(), "switchActions": toggle_actions,
                              "switchCheckedAfterToggle": False, "disabledActionBlocked": True,
                              "selectRole": combo.getRoleName()}, ensure_ascii=False, indent=2))
        finally:
            process.terminate()
            process.wait(timeout=10)
            log.seek(0)
            output = log.read()
            if output:
                print(output, file=sys.stderr)
