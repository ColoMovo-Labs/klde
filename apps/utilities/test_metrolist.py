# SPDX-License-Identifier: GPL-3.0-or-later
import hashlib
import os
from pathlib import Path
import platform
import subprocess
import sys
from tempfile import TemporaryDirectory

helper = Path(__file__).with_name("owode-metrolist")
architecture, machine = {"x86_64": ("x64", 62), "aarch64": ("arm64", 183)}[platform.machine()]

with TemporaryDirectory(prefix="owode-metrolist-test-") as directory:
    root = Path(directory)
    env = dict(os.environ, XDG_DATA_HOME=str(root / "data"))
    image = root / f"metrolist-desktop-linux-{architecture}-test.AppImage"
    checksums = root / "SHA256SUMS"
    expected = bytes(b"\x7fELF\x02\x01\x01\0AI\x02" + b"\0" * 7 + machine.to_bytes(2, "little"))
    # Header fixture only. Tests never execute the AppImage.
    image.write_bytes(expected)
    checksums.write_text(f"{hashlib.sha256(expected).hexdigest()}  {image.name}\n")
    run = lambda *args: subprocess.run([sys.executable, str(helper), *map(str, args)], env=env,
                                      text=True, capture_output=True)
    desktop = Path(env["XDG_DATA_HOME"]) / "applications/org.owode.MetroList.desktop"
    stored = Path(env["XDG_DATA_HOME"]) / "owode/metrolist/MetroList.AppImage"
    assert not desktop.exists()
    attempt = run("enable", image, checksums)
    assert attempt.returncode == 0, attempt.stderr
    assert stored.read_bytes() == expected and os.access(stored, os.X_OK)
    assert "Exec=owode-metrolist launch" in desktop.read_text()
    image.write_bytes(expected + b"checksum mismatch")
    assert run("enable", image, checksums).returncode != 0
    assert stored.read_bytes() == expected and desktop.is_file()
    assert run("disable").returncode == 0
    assert not desktop.exists() and stored.exists()
