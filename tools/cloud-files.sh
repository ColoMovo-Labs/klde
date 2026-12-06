#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
# Isolated cloud job. This optional app does not change the shell build.
build_dir=build/files
out_dir=artifacts/files
mkdir -p "$out_dir"
cmake -S apps/files -B "$build_dir" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build "$build_dir" --parallel 2
ctest --test-dir "$build_dir" --output-on-failure --output-junit "$PWD/$out_dir/tests.xml"
cmake --build "$build_dir" --target all_qmllint --parallel 2
desktop-file-validate apps/files/org.owode.Files.desktop
state_dir="$(mktemp -d)"
trap 'python3 -c "import shutil,sys; shutil.rmtree(sys.argv[1])" "$state_dir"' EXIT
mkdir -p "$state_dir/runtime" "$state_dir/config" "$state_dir/data" "$state_dir/fixture/Documents" "$state_dir/fixture/Pictures"
chmod 700 "$state_dir/runtime"
printf '%s\n' 'owoDE file browser fixture' > "$state_dir/fixture/Welcome.txt"
printf '%s\n' '中文文件名与空格' > "$state_dir/fixture/中文笔记.txt"
export XDG_RUNTIME_DIR="$state_dir/runtime"
export XDG_CONFIG_HOME="$state_dir/config"
export XDG_DATA_HOME="$state_dir/data"
export QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software
for locale in en zh_CN; do
    for mode in light dark; do
        dbus-run-session -- "$build_dir/bin/owode-files" "$state_dir/fixture" \
            --smoke-test --locale "$locale" "--$mode" \
            --capture "$PWD/$out_dir/files-$locale-$mode.png" \
            > "$out_dir/files-$locale-$mode.log" 2>&1
    done
done
dbus-run-session -- "$build_dir/bin/owode-files" "$state_dir/fixture" --smoke-test --compact \
    --locale zh_CN --light --capture "$PWD/$out_dir/compact.png"
if command -v dnf >/dev/null; then
    cpack --config "$build_dir/CPackConfig.cmake" -G RPM -B "$out_dir"
    dnf install -y --setopt=tsflags= --setopt=install_weak_deps=False \
        --disablerepo=fedora-cisco-openh264 "$PWD/$out_dir/"*.rpm
else
    cpack --config "$build_dir/CPackConfig.cmake" -G DEB -B "$out_dir"
    mkdir -p /etc/dpkg/dpkg.cfg.d
    printf '%s\n' 'path-include=/usr/share/doc/owode-files' 'path-include=/usr/share/doc/owode-files/*' > /etc/dpkg/dpkg.cfg.d/zz-owode-files-docs
    apt-get install -y "$PWD/$out_dir/"*.deb
fi
dbus-run-session -- /usr/bin/owode-files "$state_dir/fixture" --smoke-test \
    --locale zh_CN --dark --capture "$PWD/$out_dir/installed.png"
source_root=/usr/share/doc/owode-files/source
cmake -S "$source_root/apps/files" -B build/files-installed-source -G Ninja
cmake --build build/files-installed-source --parallel 2
ctest --test-dir build/files-installed-source --output-on-failure
git archive --format=tar.gz --prefix=owode/ HEAD > "$out_dir/owode-source.tar.gz"
git rev-parse HEAD > "$out_dir/source-commit.txt"
python3 - "$out_dir" <<'PY'
import hashlib
from pathlib import Path
import sys
root = Path(sys.argv[1])
files = sorted(p for p in root.iterdir() if p.is_file() and p.suffix in (".rpm", ".deb", ".gz"))
(root / "SHA256SUMS").write_text("".join(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n" for p in files))
PY
