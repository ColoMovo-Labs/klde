#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
umask 022

out_dir="$(realpath -m "${1:-artifacts/expansion-packs}")"
mkdir -p "$out_dir"
repo_root="$(cd "$(dirname "$0")/.." && pwd)"
stage="$(mktemp -d)"
trap 'rm -rf "$stage"' EXIT

pack_version="1.0.0"
pack_release="1"

# 1. Build Universal User-Installable ZIP Bundles
build_zip() {
    local kind="$1" subdir="$2" archive_stem="$3" title="$4"
    local zroot="$stage/zip/$archive_stem"
    mkdir -p "$zroot/$subdir"
    cp -r "$repo_root/packs/$kind/$subdir/"* "$zroot/$subdir/"
    cat > "$zroot/install.sh" <<EOF
#!/usr/bin/env bash
set -euo pipefail
target="\${XDG_DATA_HOME:-\$HOME/.local/share}/owode/$kind/$subdir"
mkdir -p "\$target"
cp -r "\$(dirname "\$0")/$subdir/"* "\$target/"
echo "Installed $title to \$target"
EOF
    chmod 0755 "$zroot/install.sh"
    cat > "$zroot/uninstall.sh" <<EOF
#!/usr/bin/env bash
set -euo pipefail
target="\${XDG_DATA_HOME:-\$HOME/.local/share}/owode/$kind/$subdir"
rm -rf "\$target"
echo "Removed $title from \$target"
EOF
    chmod 0755 "$zroot/uninstall.sh"
    cat > "$zroot/README.txt" <<EOF
$title (v$pack_version)
====================================
User-level installation (no root required):
  ./install.sh
Or manually copy the '$subdir' folder into:
  ~/.local/share/owode/$kind/$subdir

Then open owoDE Settings (or click Rescan) to activate.
EOF
    (cd "$stage/zip" && zip -qr "$out_dir/${archive_stem}-${pack_version}.zip" "$archive_stem")
}

build_zip "themes" "newyear-2027" "owode-theme-newyear-2027" "owoDE 2027 New Year Theme Pack (2027 新春瑞雪)"
build_zip "languages" "zh-msft" "owode-lang-zh-msft" "owoDE Microsoft Chinese Voice Pack (微软中文 · 坐和放宽)"

# 2. Build Debian (.deb) Packages if dpkg-deb is available
if command -v dpkg-deb >/dev/null 2>&1; then
    build_deb() {
        local pkg="$1" kind="$2" subdir="$3" summary="$4" desc="$5"
        local droot="$stage/deb/$pkg"
        mkdir -p "$droot/DEBIAN" "$droot/usr/share/owode/$kind/$subdir" "$droot/usr/share/doc/$pkg"
        cp -r "$repo_root/packs/$kind/$subdir/"* "$droot/usr/share/owode/$kind/$subdir/"
        install -Dm644 "$repo_root/packaging/debian/copyright" "$droot/usr/share/doc/$pkg/copyright"
        cat > "$droot/DEBIAN/control" <<EOF
Package: $pkg
Version: ${pack_version}-${pack_release}
Section: x11
Priority: optional
Architecture: all
Maintainer: ColoMovo Labs <opensource@colomovo.dev>
Recommends: klde-shell-preview (>= 0.1.0)
Description: $summary
 $desc
Homepage: https://github.com/ColoMovo-Labs/klde
EOF
        dpkg-deb --build --root-owner-group "$droot" "$out_dir/${pkg}_${pack_version}-${pack_release}_all.deb" >/dev/null
    }

    build_deb "owode-theme-newyear-2027" "themes" "newyear-2027" \
        "owoDE 2027 New Year Crimson Snow theme pack" \
        "Festive 2027 New Year day and night alpine vector wallpapers, depth-clock mountain foregrounds, and vibrant vermilion-gold Material Expressive palette for owoDE."

    build_deb "owode-lang-zh-msft" "languages" "zh-msft" \
        "owoDE Microsoft Windows 'Sit Back and Relax' Chinese language pack" \
        "Playful Microsoft Windows localization-flavored Chinese voice pack ('Sit back and relax', 'Getting everything ready for you') for owoDE YunShuang."
fi

# 3. Build Fedora (.rpm) Packages if rpmbuild is available
if command -v rpmbuild >/dev/null 2>&1; then
    build_rpm() {
        local pkg="$1" kind="$2" subdir="$3" summary="$4" desc="$5"
        local rtop="$stage/rpm/$pkg"
        mkdir -p "$rtop/SPECS" "$rtop/SOURCES"
        cp "$repo_root/LICENSE" "$rtop/SOURCES/"
        cat > "$rtop/SPECS/$pkg.spec" <<EOF
Name: $pkg
Version: $pack_version
Release: $pack_release
Summary: $summary
License: GPL-3.0-or-later
URL: https://github.com/ColoMovo-Labs/klde
BuildArch: noarch
Recommends: klde-shell-preview >= 0.1.0

%description
$desc

%prep
%build

%install
mkdir -p %{buildroot}%{_datadir}/owode/$kind/$subdir
cp -pr "$repo_root/packs/$kind/$subdir/"* %{buildroot}%{_datadir}/owode/$kind/$subdir/
mkdir -p %{buildroot}%{_datadir}/licenses/$pkg
install -m 0644 "$repo_root/LICENSE" %{buildroot}%{_datadir}/licenses/$pkg/LICENSE

%files
%license %{_datadir}/licenses/$pkg/LICENSE
%{_datadir}/owode/$kind/$subdir
EOF
        rpmbuild -bb --define "_topdir $rtop" "$rtop/SPECS/$pkg.spec" >/dev/null
        cp "$rtop/RPMS/noarch/${pkg}-"*.rpm "$out_dir/"
    }

    build_rpm "owode-theme-newyear-2027" "themes" "newyear-2027" \
        "owoDE 2027 New Year Crimson Snow theme pack" \
        "Festive 2027 New Year day and night alpine vector wallpapers, depth-clock mountain foregrounds, and vibrant vermilion-gold Material Expressive palette for owoDE."

    build_rpm "owode-lang-zh-msft" "languages" "zh-msft" \
        "owoDE Microsoft Windows Sit Back and Relax Chinese language pack" \
        "Playful Microsoft Windows localization-flavored Chinese voice pack for owoDE YunShuang."
fi

(cd "$out_dir" && sha256sum *.zip *.deb *.rpm 2>/dev/null > SHA256SUMS || true)
ls -lh "$out_dir"
