#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail

root=${1:?Pass the session package staging directory}
version=${2:?Pass the matching shell package version}
mkdir -p "$root/DEBIAN"
cat > "$root/DEBIAN/control" <<EOF
Package: owode-session
Version: $version
Section: x11
Priority: optional
Architecture: all
Maintainer: owoDE contributors
Depends: klde-shell-preview (= $version), kwin-wayland (>= 4:6.3), layer-shell-qt (>= 6.3), xwayland, x11-xserver-utils, libkscreen-bin, plasma-integration, kde-style-breeze, gsettings-desktop-schemas, libglib2.0-bin, dconf-gsettings-backend, dconf-service, xdg-desktop-portal, xdg-desktop-portal-gtk, libkscreenlocker6, kde-spectacle, libkf6service-bin, qml6-module-org-kde-kirigami, plasma-desktoptheme, milou, qml6-module-org-kde-kcmutils, dbus-bin, dbus-daemon, fcitx5 (>= 5.1.12)
Recommends: owode-kde-integration, fcitx5-chinese-addons, fcitx5-config-qt, owode-window-effects, dolphin, konsole, kate, gwenview, okular, ark, bluedevil, libkf6kcmutils-bin, pipewire-pulse | pulseaudio
Description: owoDE KWin Wayland login session
 Adds owoDE as an opt-in Wayland session alongside existing desktops.
 Launches the native shell and system applications in a KWin session.
Homepage: https://github.com/ColoMovo-Labs/klde
EOF
install -Dm755 packaging/session/start-owode "$root/usr/bin/start-owode"
install -Dm755 packaging/session/owode-session-client "$root/usr/libexec/owode-session-client"
install -Dm755 packaging/session/owode-input-method "$root/usr/libexec/owode-input-method"
install -Dm644 packaging/session/owode.desktop "$root/usr/share/wayland-sessions/owode.desktop"
install -Dm644 packaging/session/kcminputrc "$root/usr/share/owode/xdg/kcminputrc"
install -Dm644 packaging/session/applications.menu "$root/usr/share/owode/xdg/menus/applications.menu"
install -Dm644 packaging/debian/copyright "$root/usr/share/doc/owode-session/copyright"

install -Dm644 packaging/session/owode-portals.conf "$root/usr/share/xdg-desktop-portal/owode-portals.conf"
