#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Build a separate, ABI-matched third-party KWin effect in the cloud only.
set -euo pipefail
umask 022
[[ "${OWODE_CLOUD_EFFECTS_BUILD:-0}" == 1 && -f /.dockerenv ]] || {
    echo 'Use an isolated cloud build container with OWODE_CLOUD_EFFECTS_BUILD=1.' >&2
    exit 2
}
revision=66d7ce91a4f26062bba91bc7274ba85b6211391f
source_dir="$PWD/build/rounded-corners-source"
build_dir="$PWD/build/rounded-corners"
output="$PWD/artifacts/window-effects"
mkdir -p "$source_dir" "$output"
if [[ ! -d "$source_dir/.git" ]]; then
    git -C "$source_dir" init -q
    git -C "$source_dir" fetch --depth=1 https://github.com/matinlotfali/KDE-Rounded-Corners.git "$revision"
    git -C "$source_dir" checkout --detach FETCH_HEAD
fi
test "$(git -C "$source_dir" rev-parse HEAD)" = "$revision"
# Upstream changes Breeze's own border/shadow preferences when loading and
# unloading. Preserve those preferences; owoDE owns only this effect's settings.
python3 - "$source_dir" <<'PY'
from pathlib import Path
import sys
root = Path(sys.argv[1])
p = root / 'src/Effect.cpp'
s = p.read_text()
for argument in ('true', 'false'):
    old = f'WriteBreezeConfig({argument});'
    new = f'/* owoDE: preserve Breeze configuration on {argument} transition. */'
    if old in s:
        s = s.replace(old, new)
    else:
        assert new in s, 'Unexpected upstream call site'
p.write_text(s)
(root / 'OWODE-PATCHES.md').write_text('owoDE build: preserve Breeze configuration; install upstream license and modification notice with CPack.\n')
p = root / 'CMakeLists.txt'
s = p.read_text()
marker = '# owoDE: package notices in the initial CPack install'
if marker not in s:
    s += '\n' + marker + '\ninstall(FILES "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE" DESTINATION share/doc/owode-window-effects RENAME copyright)\ninstall(FILES "${CMAKE_CURRENT_SOURCE_DIR}/OWODE-PATCHES.md" DESTINATION share/doc/owode-window-effects)\n'
p.write_text(s)
PY
cmake -S "$source_dir" -B "$build_dir" -G Ninja -DCMAKE_INSTALL_PREFIX=/usr
cmake --build "$build_dir" --parallel 4
kwin_package=$(dpkg-query -W -f='${Version}' kwin-wayland)
kwin_version=$(dpkg-query -W -f='${Version}' kwin-wayland | sed 's/^[0-9]*://;s/-.*//')
version="0.7.2+kwin${kwin_version}.g${revision:0:8}"
cpack --config "$build_dir/CPackConfig.cmake" -G DEB -B "$output" \
    -D CPACK_DEBIAN_PACKAGE_NAME=owode-window-effects \
    -D CPACK_DEBIAN_FILE_NAME=DEB-DEFAULT \
    -D CPACK_THREADS=2 \
    -D "CPACK_PACKAGE_VERSION=$version" \
    -D "CPACK_DEBIAN_PACKAGE_VERSION=$version" \
    -D 'CPACK_DEBIAN_PACKAGE_MAINTAINER=owoDE contributors' \
    -D "CPACK_DEBIAN_PACKAGE_DEPENDS=kwin-wayland (= $kwin_package)" \
    -D 'CPACK_DEBIAN_PACKAGE_CONFLICTS=kwin4-effect-shapecorners, kwin-effect-roundcorners, kwin-effect-rounded-corners' \
    -D CPACK_RESOURCE_FILE_LICENSE="$source_dir/LICENSE"
package=$(find "$output" -maxdepth 1 -name 'owode-window-effects_*.deb' -print -quit)
test -n "$package"
# CPack installs notices and directory modes in one pass. Rebuilding the same
# archive with dpkg-deb crashes on CNB's runner; validate the produced package.
dpkg-deb --info "$package" >/dev/null
dpkg-deb --contents "$package" | grep 'share/doc/owode-window-effects/copyright' >/dev/null
rm -rf "$output/_CPack_Packages"
git -C "$source_dir" diff --binary > "$output/preserve-breeze.patch"
tar --exclude=.git -czf "$output/rounded-corners-source-${revision:0:12}.tar.gz" -C "$source_dir" .
cp "$source_dir/LICENSE" "$output/COPYING"
printf 'upstream=%s\nkwin_package=%s\n' "$revision" "$kwin_package" > "$output/source-versions.txt"
(cd "$output" && sha256sum *.deb *.tar.gz COPYING preserve-breeze.patch source-versions.txt > SHA256SUMS)
