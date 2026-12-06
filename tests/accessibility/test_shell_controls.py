#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Inspect and activate only our newly launched real Shell's Quick Settings."""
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


def wait_for(function, label):
    deadline = time.monotonic() + 15
    while time.monotonic() < deadline:
        context = GLib.MainContext.default()
        while context.pending():
            context.iteration(False)
        value = function()
        if value:
            return value
        time.sleep(0.1)
    raise AssertionError(label)


with tempfile.TemporaryDirectory(prefix="owode-shell-atspi-") as directory:
    isolated = Path(directory)
    environment = os.environ.copy()
    environment.update({"XDG_CONFIG_HOME": str(isolated / "config"),
                        "XDG_CACHE_HOME": str(isolated / "cache"),
                        "XDG_DATA_HOME": str(isolated / "data"),
                        "QT_LINUX_ACCESSIBILITY_ALWAYS_ON": "1"})
    with (isolated / "shell.log").open("w+") as log:
        process = subprocess.Popen([sys.argv[1], "--view", "quick-settings", "--locale", "en"],
                                   env=environment, stdout=log, stderr=log)
        try:
            desktop = pyatspi.Registry.getDesktop(0)
            app = wait_for(lambda: next((node for node in desktop if node.get_process_id() == process.pid), None), "Shell did not register")
            def named(name, role):
                return next((node for node in walk(app) if node.name == name and node.getRoleName() == role), None)
            dnd = wait_for(lambda: named("Do Not Disturb", "check box"), "Named DND check box missing")
            volume = wait_for(lambda: named("Volume", "slider"), "Named volume slider missing")
            profile = wait_for(lambda: named("电源模式 / Power profile", "combo box"), "Named scene select missing")
            before = dnd.getState().contains(pyatspi.STATE_CHECKED)
            action = dnd.queryAction()
            actions = [action.getName(index) for index in range(action.nActions)]
            index = next(i for i, name in enumerate(actions) if name.lower() in ("press", "click", "toggle"))
            assert action.doAction(index)
            wait_for(lambda: dnd.getState().contains(pyatspi.STATE_CHECKED) != before, "DND action did not update state")
            assert volume.getState().contains(pyatspi.STATE_FOCUSABLE)
            assert volume.queryComponent().grabFocus()
            wait_for(lambda: volume.getState().contains(pyatspi.STATE_FOCUSED), "Volume focus missing")
            value = volume.queryValue()
            assert value.minimumValue == 0 and value.maximumValue == 100
            assert profile.getState().contains(pyatspi.STATE_FOCUSABLE)
            result = {"applicationPid": process.pid, "scope": "New isolated real Shell; preview backend explicitly simulated",
                      "dndRole": dnd.getRoleName(), "dndActions": actions, "dndStateUpdated": True,
                      "volumeRole": volume.getRoleName(), "volumeValue": value.currentValue,
                      "volumeRange": [value.minimumValue, value.maximumValue], "volumeFocused": True,
                      "profileRole": profile.getRoleName()}
            Path(sys.argv[2]).write_text(json.dumps(result, indent=2) + "\n")
            print(json.dumps(result, indent=2))
        finally:
            process.terminate()
            process.wait(timeout=10)
            log.seek(0)
            output = log.read()
            if output:
                print(output, file=sys.stderr)
