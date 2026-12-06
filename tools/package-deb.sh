#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
umask 022

test "${CIRCLECI:-}" = true

build_dir="$(realpath "${1:?Usage: package-deb.sh BUILD_DIR [--release]}")"
if (( $# > 2 )); then
    echo 'Usage: package-deb.sh BUILD_DIR [--release]' >&2
    exit 2
fi
revision="$(git rev-parse HEAD)"
short_revision="${revision:0:12}"
source_epoch="$(git show -s --format=%ct HEAD)"
export SOURCE_DATE_EPOCH="$source_epoch"
case "${2:-}" in
    '')
        package_dir="$PWD/artifacts/packages"
        deb_revision="0.git$source_epoch.$short_revision"
        ;;
    --release)
        test "${OWODE_DEB_NATIVE_SESSION:-0}" = 1
        git diff-index --quiet HEAD --
        grep -Fxq 'OWODE_REQUIRE_NATIVE_SURFACES:BOOL=ON' "$build_dir/CMakeCache.txt"
        grep -Fxq 'OWODE_REQUIRE_SYSTEM_APPLICATIONS:BOOL=ON' "$build_dir/CMakeCache.txt"
        if ! grep -Fxq "OWODE_RELEASE_REVISION:STRING=$revision" "$build_dir/CMakeCache.txt"; then
            echo "Configure the release build with -DOWODE_RELEASE_REVISION=$revision." >&2
            exit 2
        fi
        package_dir="$PWD/artifacts/release/$short_revision"
        deb_revision=1
        ;;
    *)
        echo 'Usage: package-deb.sh BUILD_DIR [--release]' >&2
        exit 2
        ;;
esac
mkdir -p "$package_dir"
find "$package_dir" -maxdepth 1 -type f \( -name "*.deb" -o -name "*.control.txt" -o -name "*.contents.txt" \) -delete

# Archive the same committed sources from which CircleCI built this binary.
git archive --format=tar --prefix=klde-source/ HEAD | gzip -n > "$package_dir/klde-source-$short_revision.tar.gz"
cpack --config "$build_dir/CPackConfig.cmake" -G DEB -B "$package_dir" \
    -D "CPACK_DEBIAN_PACKAGE_RELEASE=$deb_revision"
rm -rf "$package_dir/_CPack_Packages"
preview_package="$(find "$package_dir" -maxdepth 1 -name 'klde-shell-preview_*.deb' -type f -print -quit)"
test -n "$preview_package"
package_version="$(dpkg-deb --field "$preview_package" Version)"

session_root="$(mktemp -d)"
trap 'rm -rf "$session_root"' EXIT
if [[ ${OWODE_DEB_NATIVE_SESSION:-0} == 1 ]]; then
    grep -Fxq "OWODE_REQUIRE_NATIVE_SURFACES:BOOL=ON" "$build_dir/CMakeCache.txt"
    bash tools/package-deb-native-session.sh "$session_root" "$package_version"
else
    mkdir -p "$session_root/DEBIAN" "$session_root/usr/bin" "$session_root/usr/share/wayland-sessions"
    cat > "$session_root/DEBIAN/control" <<EOF2
Package: owode-session
Version: $package_version
Section: x11
Priority: optional
Architecture: all
Maintainer: KLDE contributors
Depends: klde-shell-preview (>= ${package_version%%-*})
Description: owoDE experimental Wayland session registration
 Installs the display-manager entry and wrapper for the experimental owoDE
 session. The preview shell remains an ordinary compositor client by default;
 set OWODE_NATIVE_SHELL_SURFACES=1 only on a verified LayerShellQt target.
Homepage: https://github.com/ColoMovo-Labs/klde
EOF2
    install -m 0755 "$PWD/packaging/owode-session" "$session_root/usr/bin/owode-session"
    install -m 0644 "$PWD/packaging/owode-session.desktop" "$session_root/usr/share/wayland-sessions/owode.desktop"
fi
session_package="$package_dir/owode-session_${package_version}_all.deb"
dpkg-deb --build --root-owner-group "$session_root" "$session_package" >/dev/null

mapfile -t packages < <(find "$package_dir" -maxdepth 1 -name '*.deb' -type f | sort)
test "${#packages[@]}" -eq 2
for package in "${packages[@]}"; do
    stem="$(basename "$package" .deb)"
    dpkg-deb --info "$package" > "$package_dir/$stem.control.txt"
    dpkg-deb --contents "$package" > "$package_dir/$stem.contents.txt"
done
printf '%s\n' "$revision" > "$package_dir/source-commit.txt"
(cd "$package_dir" && sha256sum *.deb "klde-source-$short_revision.tar.gz" > SHA256SUMS)
