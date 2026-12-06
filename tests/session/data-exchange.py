#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise the clipboard and drag-and-drop of the owned KWin viewport."""
import json
import os
import re
import subprocess
import sys
import time
from pathlib import Path


def wait_for(description, probe):
    deadline = time.monotonic() + 4
    while time.monotonic() < deadline:
        result = probe()
        if result:
            return result
        time.sleep(0.05)
    raise RuntimeError(f"Timed out waiting for {description}")


def composited_windows(log_path, pids):
    for line in reversed(log_path.read_text(errors="replace").splitlines()):
        marker = "OWODE_EXCHANGE_WINDOWS:"
        if marker not in line:
            continue
        try:
            windows = {window["pid"]: window for window in json.loads(line.split(marker, 1)[1])}
        except json.JSONDecodeError:
            continue
        if all(pid in windows and windows[pid]["width"] > 0 and windows[pid]["height"] > 0
               for pid in pids):
            return windows
    return None


def main():
    runtime = Path(os.environ["XDG_RUNTIME_DIR"])
    assert os.environ.get("OWODE_NATIVE_TEST_ISOLATED") == "1"
    assert str(runtime).startswith("/tmp/owode-login-ci-")
    assert os.environ["WAYLAND_DISPLAY"] == "owode-login-ci"
    assert os.environ["OWODE_SESSION_PARENT_DISPLAY"] != os.environ["DISPLAY"]
    out = Path(os.environ["OWODE_SESSION_EVIDENCE"])
    pids = tuple(map(int, sys.argv[1:3]))
    paths = tuple(map(Path, sys.argv[3:5]))
    assert all(path.parent == runtime and path.is_file() for path in paths)
    client_states = ("wayland-client.json", "x11-client.json")
    platforms = ("wayland", "xcb")
    windows = wait_for("both positioned fixture windows", lambda: composited_windows(out / "kwin.log", pids))
    env = {**os.environ, "DISPLAY": os.environ["OWODE_SESSION_PARENT_DISPLAY"],
           "XAUTHORITY": os.environ["OWODE_SESSION_PARENT_XAUTHORITY"]}

    def xdo(*args):
        return subprocess.check_output(["xdotool", *map(str, args)], env=env, text=True, timeout=5)

    owner = subprocess.check_output([
        "dbus-send", "--session", "--print-reply", "--dest=org.freedesktop.DBus",
        "/org/freedesktop/DBus", "org.freedesktop.DBus.GetConnectionUnixProcessID",
        "string:org.kde.KWin",
    ], text=True, timeout=5)
    kwin_pid = int(re.search(r"uint32\s+(\d+)", owner).group(1))
    viewports = [
        window for window in xdo("search", "--onlyvisible", "--pid", kwin_pid).split()
        if {"WIDTH=1600", "HEIGHT=1000"} <= set(xdo("getwindowgeometry", "--shell", window).splitlines())
    ]
    assert len(viewports) == 1, viewports
    viewport, = viewports
    xdo("windowfocus", viewport)

    def state(index):
        data = json.loads((out / client_states[index]).read_text())
        assert data["pid"] == pids[index] and data["platform"] == platforms[index], data
        return data

    def position(index, control):
        x, y = state(index)["exchange"][control]
        frame = windows[pids[index]]
        point = round(frame["x"] + x), round(frame["y"] + y)
        assert 0 < point[0] < 1600 and 0 < point[1] < 1000, point
        return point

    def click(index, control):
        xdo("mousemove", "--window", viewport, *position(index, control), "click", 1)
        wait_for(f"{platforms[index]} window focus", lambda: state(index)["active"])

    results = []
    failures = []
    for source, target in ((0, 1), (1, 0)):
        source_platform, target_platform = platforms[source], platforms[target]
        direction = source_platform + " → " + target_platform
        text = source_platform + " | owoDE 剪贴板 é"
        uri = paths[source].as_uri()
        evidence = {"source": source_platform, "target": target_platform}
        results.append(evidence)
        try:
            click(source, "sourceText")
            xdo("key", "ctrl+a", "ctrl+c")
            click(target, "targetText")
            xdo("key", "ctrl+v")
            wait_for(f"{direction} text clipboard", lambda: state(target)["text"] == text)
            evidence["clipboardText"] = text

            click(source, "sourceFile")
            xdo("key", "ctrl+c")
            click(target, "targetFile")
            xdo("key", "ctrl+v")
            wait_for(f"{direction} file clipboard", lambda: state(target)["exchange"]["pasted"] == [uri])
            evidence["clipboardFile"] = uri

            click(source, "sourceFile")
            x, y = position(source, "sourceFile")
            tx, ty = position(target, "targetFile")
            xdo("mousemove", "--window", viewport, x, y, "mousedown", 1, "sleep", 0.15,
                "mousemove", "--window", viewport, x + 30, y, "sleep", 0.25,
                "mousemove", "--window", viewport, (x + tx) // 2, ty, "sleep", 0.15,
                "mousemove", "--window", viewport, tx + 25, ty, "sleep", 0.2,
                "mousemove", "--window", viewport, tx, ty, "sleep", 0.2, "mouseup", 1)
            wait_for(f"{direction} file drag and drop", lambda: state(target)["exchange"]["dropped"] == [uri])
            evidence["droppedFile"] = uri
            print(f"{direction}: Unicode text, file clipboard and file drag passed.", flush=True)
        except RuntimeError as error:
            evidence["error"] = str(error)
            failures.append(str(error))

    (out / "data-exchange.json").write_text(json.dumps(results, ensure_ascii=False, indent=2) + "\n")
    if failures:
        raise SystemExit("\n".join(failures))


if __name__ == "__main__":
    main()
