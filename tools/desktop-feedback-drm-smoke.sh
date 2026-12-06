#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Strict rendering acceptance in an explicitly prepared disposable cloud guest.
set -euo pipefail
[[ "${OWODE_FEEDBACK_VM_CLOUD:-0}" == 1 && $EUID != 0 ]]
[[ $(cat /etc/owode-feedback-vm) == cloud-only-disposable-feedback ]]
[[ $(hostname) == owode-feedback-vm && $(tty) == /dev/tty1 ]]
case $(systemd-detect-virt) in qemu|kvm) ;; *) exit 2;; esac
bin=$(realpath "${1:?Directory containing matching cloud-built test binaries}")
out=$(realpath -m "${2:?Evidence directory}")
[[ ${OWODE_NATIVE_BINARY_REVISION:-} =~ ^[0-9a-f]{40}$ ]]
test -x "$bin/owode-desktop-feedback-test"
test -x "$bin/owode-native-capture"
mkdir -p "$out"
runtime=$(mktemp -d /tmp/owode-native-ci-XXXXXX)
chmod 700 "$runtime"
trap 'rm -rf "$runtime"' EXIT
export XDG_RUNTIME_DIR="$runtime" XDG_CONFIG_HOME="$runtime/config"
export XDG_DATA_HOME="$runtime/data" XDG_CACHE_HOME="$runtime/cache"
export XDG_CURRENT_DESKTOP=owoDE XDG_SESSION_TYPE=wayland
export QT_QPA_PLATFORMTHEME=generic
export LIBGL_ALWAYS_SOFTWARE=1 GBM_ALWAYS_SOFTWARE=1
export OWODE_NATIVE_TEST_ISOLATED=1 OWODE_NATIVE_EVIDENCE="$out" OWODE_NATIVE_BIN="$bin"
mkdir -p "$runtime/config/xdg-desktop-portal" "$runtime/data/applications" "$runtime/config/menus"
cat > "$runtime/config/xdg-desktop-portal/owode-portals.conf" <<'EOF'
[preferred]
default=kde;gtk;
org.freedesktop.impl.portal.Settings=owode;
EOF
cat > "$runtime/data/applications/org.owode.NativeCapture.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=owoDE isolated compositor capture
Exec=$bin/owode-native-capture
NoDisplay=true
X-KDE-DBUS-Restricted-Interfaces=org.kde.KWin.ScreenShot2
EOF
cat > "$runtime/config/menus/applications.menu" <<EOF
<Menu><Name>Applications</Name><DefaultAppDirs/><DefaultDirectoryDirs/><AppDir>$runtime/data/applications</AppDir><Include><All/></Include></Menu>
EOF
printf '%s\n' "$OWODE_NATIVE_BINARY_REVISION" > "$out/source-commit.txt"
loginctl show-session "$XDG_SESSION_ID" > "$out/seat-session.txt"
ls -l /dev/dri > "$out/dri.txt"
cat > "$runtime/client" <<'CLIENT'
#!/usr/bin/env bash
set -euo pipefail
export QT_QPA_PLATFORM=wayland QT_QPA_PLATFORMTHEME=kde
[[ $WAYLAND_DISPLAY == owode-ci ]]
dbus-update-activation-environment WAYLAND_DISPLAY XDG_CURRENT_DESKTOP XDG_SESSION_TYPE \
    XDG_CONFIG_HOME XDG_DATA_HOME XDG_CACHE_HOME QT_QPA_PLATFORMTHEME
for _ in $(seq 1 150); do
    owner=$(dbus-send --session --print-reply --dest=org.freedesktop.DBus \
        /org/freedesktop/DBus org.freedesktop.DBus.NameHasOwner string:org.kde.KWin)
    [[ "$owner" == *'boolean true'* ]] && break
    sleep 0.1
done
[[ "$owner" == *'boolean true'* ]]
qdbus6 org.kde.KWin /KWin supportInformation > "$OWODE_NATIVE_EVIDENCE/kwin-support.txt"
kscreen-doctor -j > "$OWODE_NATIVE_EVIDENCE/kscreen-initial.json" 2> "$OWODE_NATIVE_EVIDENCE/kscreen.log"
status=0
"$OWODE_NATIVE_BIN/owode-desktop-feedback-test" \
    -o "$OWODE_NATIVE_EVIDENCE/desktop-feedback.xml,junitxml" -o -,txt \
    > "$OWODE_NATIVE_EVIDENCE/desktop-feedback.log" 2>&1 || status=$?
printf '%s\n' "$status" > "$OWODE_NATIVE_EVIDENCE/status.txt"
exit "$status"
CLIENT
chmod 700 "$runtime/client"
dbus-run-session -- bash -c '
    set -euo pipefail
    kbuildsycoca6 --noincremental > "$OWODE_NATIVE_EVIDENCE/desktop-cache.log" 2>&1
    timeout --signal=TERM --kill-after=5s 180s kwin_wayland --drm --socket owode-ci \
        --no-global-shortcuts --exit-with-session "$XDG_RUNTIME_DIR/client" \
        > "$OWODE_NATIVE_EVIDENCE/kwin.log" 2>&1
'
test "$(cat "$out/status.txt")" = 0
