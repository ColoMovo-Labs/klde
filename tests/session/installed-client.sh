#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Executed by the isolated CI KWin through the same exit-with-session contract.
set -euo pipefail
[[ "${OWODE_NATIVE_TEST_ISOLATED:-}" == 1 && "$XDG_RUNTIME_DIR" == /tmp/owode-login-ci-* ]] || exit 2
shell_pid=; wayland_pid=; x11_pid=; gnome_pid=; kde_pid=; activation_pid=
cleanup() {
    for pid in "$shell_pid" "$wayland_pid" "$x11_pid" "$gnome_pid" "$kde_pid" "$activation_pid"; do
        [[ -z "$pid" ]] || kill -TERM "$pid" 2>/dev/null || true
    done
    wait || true
}
trap cleanup EXIT
trap 'exit 143' TERM
/usr/libexec/owode-session-client > "$OWODE_SESSION_EVIDENCE/shell.log" 2>&1 &
shell_pid=$!
for _ in $(seq 1 150); do
    if dbus-send --session --print-reply --dest=org.owode.Session /org/owode/Session \
        org.freedesktop.DBus.Introspectable.Introspect > "$OWODE_SESSION_EVIDENCE/session-interface.xml" 2>/dev/null; then break; fi
    kill -0 "$shell_pid"
    sleep 0.1
done
grep -q org.owode.Session1 "$OWODE_SESSION_EVIDENCE/session-interface.xml"
python3 tools/wait-native-buffers.py "$OWODE_SESSION_EVIDENCE/shell.log" "$OWODE_SESSION_EVIDENCE/first-buffers.json" --roles wallpaper ribbon dock
# KIO can launch a desktop entry directly from this real Shell process.
# An exported QPA override here bypasses the child's normal backend fallback.
managed_pid=$(dbus-send --session --print-reply --dest=org.freedesktop.DBus \
    /org/freedesktop/DBus org.freedesktop.DBus.GetConnectionUnixProcessID \
    string:org.owode.Session | awk '/uint32/ {print $2}')
[[ "$managed_pid" =~ ^[0-9]+$ && -r "/proc/$managed_pid/environ" ]]
if grep -zEq '^QT_(QPA_PLATFORM|NO_XDG_DESKTOP_PORTAL)=' "/proc/$managed_pid/environ"; then
    echo 'The managed Shell exports a compositor-only Qt override to applications.' >&2
    exit 1
fi
echo 'Native Shell mapped without exporting compositor-only Qt overrides.' > "$OWODE_SESSION_EVIDENCE/launcher-platform.txt"
# These are genuine toolkit clients. Xwayland's DISPLAY is supplied by KWin,
# rather than inherited from the Xvfb parent used only for the nested viewport.
[[ -n "${DISPLAY:-}" && "$DISPLAY" != "$OWODE_SESSION_PARENT_DISPLAY" ]]
if [[ ${OWODE_DEB_NATIVE_SESSION:-0} == 1 ]]; then
    gdbus call --session --timeout 10 --dest org.freedesktop.portal.Desktop \
        --object-path /org/freedesktop/portal/desktop \
        --method org.freedesktop.DBus.Properties.Get org.freedesktop.portal.FileChooser version \
        > "$OWODE_SESSION_EVIDENCE/file-chooser-portal.txt"
    grep -Eq '<uint32 [1-9][0-9]*>' "$OWODE_SESSION_EVIDENCE/file-chooser-portal.txt"
fi
# The private bus started before KWin and initially had only the Xvfb parent
# DISPLAY. This client must obtain its environment via real D-Bus activation,
# with no Wayland/platform overrides in its service Exec line.
dbus-send --session --print-reply --dest=org.freedesktop.DBus /org/freedesktop/DBus \
    org.freedesktop.DBus.StartServiceByName string:org.owode.ActivationProbe uint32:0 \
    > "$OWODE_SESSION_EVIDENCE/activation-start.txt"
activation_pid=$(dbus-send --session --print-reply --dest=org.freedesktop.DBus /org/freedesktop/DBus \
    org.freedesktop.DBus.GetConnectionUnixProcessID string:org.owode.ActivationProbe | awk '/uint32/ {print $2}')
[[ "$activation_pid" =~ ^[0-9]+$ && "$activation_pid" -gt 1 ]]
for _ in $(seq 1 100); do
    [[ ! -s "$OWODE_SESSION_EVIDENCE/activation-client.json" ]] || break
    kill -0 "$activation_pid"
    sleep 0.1
done
python3 - "$OWODE_SESSION_EVIDENCE/activation-client.json" "$activation_pid" <<'PY'
import json, os, sys
state = json.load(open(sys.argv[1]))
assert state['pid'] == int(sys.argv[2]), state
assert state['platform'] == 'wayland', state
for field, variable in [('waylandDisplay', 'WAYLAND_DISPLAY'), ('x11Display', 'DISPLAY'),
                        ('sessionDesktop', 'XDG_SESSION_DESKTOP'), ('currentDesktop', 'XDG_CURRENT_DESKTOP'),
                        ('sessionType', 'XDG_SESSION_TYPE')]:
    assert state[field] == os.environ[variable], (field, state)
assert state['width'] > 0 and state['height'] > 0, state
print('D-Bus-activated real Qt client inherited the owned compositor environment.')
PY
kill -TERM "$activation_pid"
activation_pid=
wayland_options=() x11_options=()
if [[ ${OWODE_TEST_DATA_EXCHANGE:-0} == 1 ]]; then
    wayland_file="$XDG_RUNTIME_DIR/Wayland 文件.txt"
    x11_file="$XDG_RUNTIME_DIR/XWayland 文件.txt"
    printf '%s\n' 'owoDE Wayland file payload' > "$wayland_file"
    printf '%s\n' 'owoDE XWayland file payload' > "$x11_file"
    wayland_options=(--exchange-file "$wayland_file")
    x11_options=(--exchange-file "$x11_file")
fi
env QT_QPA_PLATFORM=wayland "$OWODE_SESSION_BUILD/bin/owode-native-test-client" \
    --state "$OWODE_SESSION_EVIDENCE/wayland-client.json" "${wayland_options[@]}" \
    > "$OWODE_SESSION_EVIDENCE/wayland-client.log" 2>&1 &
wayland_pid=$!
env QT_QPA_PLATFORM=xcb "$OWODE_SESSION_BUILD/bin/owode-native-test-client" \
    --state "$OWODE_SESSION_EVIDENCE/x11-client.json" "${x11_options[@]}" \
    > "$OWODE_SESSION_EVIDENCE/x11-client.log" 2>&1 &
x11_pid=$!
for _ in $(seq 1 100); do
    [[ ! -s "$OWODE_SESSION_EVIDENCE/wayland-client.json" || ! -s "$OWODE_SESSION_EVIDENCE/x11-client.json" ]] || break
    kill -0 "$wayland_pid"; kill -0 "$x11_pid"
    sleep 0.1
done
python3 - "$OWODE_SESSION_EVIDENCE" <<'PY'
import json, sys
from pathlib import Path
root = Path(sys.argv[1])
for name, platform in [('wayland', 'wayland'), ('x11', 'xcb')]:
    state = json.loads((root / f'{name}-client.json').read_text())
    assert state['platform'] == platform, state
    assert state['width'] > 0 and state['height'] > 0, state
print('Installed native shell + real Wayland and Xwayland clients started.')
PY
# Check actual distribution GTK/libadwaita and KDE/Qt apps, not just a Qt fixture.
script_id=$(dbus-send --session --print-reply --dest=org.kde.KWin /Scripting \
    org.kde.kwin.Scripting.loadScript "string:$PWD/tests/session/compatibility.js" \
    string:owode-session-compatibility | awk '/int32/ { print $2 }')
[[ "$script_id" =~ ^[0-9]+$ ]]
dbus-send --session --print-reply --dest=org.kde.KWin \
    "/Scripting/Script$script_id" org.kde.kwin.Script.run > "$OWODE_SESSION_EVIDENCE/script.txt"
if [[ ${OWODE_TEST_DATA_EXCHANGE:-0} == 1 ]]; then
    python3 tests/session/data-exchange.py "$wayland_pid" "$x11_pid" "$wayland_file" "$x11_file"
fi
env GDK_BACKEND=wayland /usr/bin/owode-run --gnome -- gnome-calculator \
    > "$OWODE_SESSION_EVIDENCE/gnome-calculator.log" 2>&1 &
gnome_pid=$!
env QT_QPA_PLATFORM=wayland /usr/bin/owode-run --kde -- kcalc \
    > "$OWODE_SESSION_EVIDENCE/kcalc.log" 2>&1 &
kde_pid=$!
python3 - "$OWODE_SESSION_EVIDENCE" <<'PY'
import json, sys, time
from pathlib import Path
root = Path(sys.argv[1])
deadline = time.monotonic() + 20
while time.monotonic() < deadline:
    for line in (root / 'kwin.log').read_text(errors='replace').splitlines():
        if 'OWODE_COMPAT_WINDOWS:' not in line:
            continue
        try:
            windows = json.loads(line.split('OWODE_COMPAT_WINDOWS:', 1)[1])
        except json.JSONDecodeError:
            continue  # The last log line may still be being written.
        apps = [w for w in windows if w['normal']]
        names = [w['appId'].lower() for w in apps]
        if (any('gnome.calculator' in n or 'gnome-calculator' in n for n in names)
                and any('kcalc' in n for n in names)):
            (root / 'compatibility-windows.json').write_text(json.dumps(windows, indent=2) + '\n')
            sys.exit(0)
    time.sleep(.1)
raise SystemExit('KWin did not report both actual GNOME Calculator and KCalc windows')
PY
if [[ ${OWODE_DEB_NATIVE_SESSION:-0} == 1 ]]; then
    dpkg-query -W kwin-wayland layer-shell-qt gnome-calculator kcalc fcitx5 > "$OWODE_SESSION_EVIDENCE/packages.txt"
    timeout 8s gdbus wait --session org.fcitx.Fcitx5
    dbus-send --session --print-reply --dest=org.fcitx.Fcitx5 /controller         org.fcitx.Fcitx.Controller1.CurrentInputMethodGroup > "$OWODE_SESSION_EVIDENCE/fcitx-group.txt"
    grep -q 'string "' "$OWODE_SESSION_EVIDENCE/fcitx-group.txt"
else
    kwin_pid=$(dbus-send --session --print-reply --dest=org.freedesktop.DBus /org/freedesktop/DBus \
        org.freedesktop.DBus.GetConnectionUnixProcessID string:org.kde.KWin | awk '/uint32/ {print $2}')
    viewport=$(DISPLAY="$OWODE_SESSION_PARENT_DISPLAY" xdotool search --onlyvisible --pid "$kwin_pid" | head -1)
    [[ -n "$viewport" ]]
    env DISPLAY="$OWODE_SESSION_PARENT_DISPLAY" OWODE_NATIVE_CAPTURE_WINDOW="$viewport" \
        "$OWODE_SESSION_BUILD/bin/owode-native-capture" "$OWODE_SESSION_EVIDENCE/installed-session-apps.png"
    rpm -q kwin layer-shell-qt gnome-calculator kcalc > "$OWODE_SESSION_EVIDENCE/packages.txt"
fi
# Kill only the owned Shell, not the supervisor or compositor. Recover the
# native surfaces and live window feed while both existing clients stay alive.
service_pid() {
    dbus-send --session --print-reply --reply-timeout=1500 --dest=org.freedesktop.DBus \
        /org/freedesktop/DBus org.freedesktop.DBus.GetConnectionUnixProcessID "string:$1" |
        awk '/uint32/ { print $2 }'
}
original_kwin_pid=$(service_pid org.kde.KWin)
crash_and_wait_for_shell() {
    local previous replacement=
    previous=$(service_pid org.owode.Session)
    [[ "$previous" =~ ^[0-9]+$ && "$previous" -gt 1 ]]
    [[ $(awk '/^PPid:/ { print $2 }' "/proc/$previous/status") == "$shell_pid" ]]
    touch "$OWODE_SESSION_EVIDENCE/shell-crash-marker"
    kill -KILL "$previous"
    for _ in $(seq 1 150); do
        replacement=$(service_pid org.owode.Session 2>/dev/null || true)
        if [[ "$replacement" =~ ^[0-9]+$ && "$replacement" != "$previous" &&
              "$XDG_CONFIG_HOME/owode/window-state.json" -nt "$OWODE_SESSION_EVIDENCE/shell-crash-marker" ]]; then
            break
        fi
        kill -0 "$shell_pid"
        sleep 0.1
    done
    [[ "$replacement" =~ ^[0-9]+$ && "$replacement" != "$previous" ]]
    [[ $(service_pid org.kde.KWin) == "$original_kwin_pid" ]]
    kill -0 "$wayland_pid" "$x11_pid"
    python3 - "$XDG_CONFIG_HOME/owode/window-state.json" "$wayland_pid" "$x11_pid" <<'PY_CHECK'
import json, sys
from pathlib import Path
windows = json.loads(Path(sys.argv[1]).read_text())['windows']
assert set(map(int, sys.argv[2:])) <= {w['pid'] for w in windows}, windows
PY_CHECK
    printf 'KWin PID %s, Shell PID %s -> %s, same Wayland/XWayland client PIDs %s/%s\n' \
        "$original_kwin_pid" "$previous" "$replacement" "$wayland_pid" "$x11_pid" \
        >> "$OWODE_SESSION_EVIDENCE/recovery.txt"
}
crash_and_wait_for_shell
if [[ ${OWODE_TEST_CRASH_LIMIT:-0} == 1 ]]; then
    crash_and_wait_for_shell
    crash_pid=$(service_pid org.owode.Session)
    [[ $(awk '/^PPid:/ { print $2 }' "/proc/$crash_pid/status") == "$shell_pid" ]]
    kill -KILL "$crash_pid"
    final_status=0
    wait "$shell_pid" || final_status=$?
    shell_pid=
    [[ "$final_status" == 137 ]]
    grep -q 'recovery limit reached' "$OWODE_SESSION_EVIDENCE/shell.log"
    printf '%s\n' 'Two retries exhausted; supervisor ended without a restart loop.' \
        > "$OWODE_SESSION_EVIDENCE/lifecycle.txt"
    exit 0
fi
# Logout must be handled by our session service, not loginctl/system shutdown.
dbus-send --session --print-reply --dest=org.owode.Session /org/owode/Session \
    org.owode.Session1.logout > "$OWODE_SESSION_EVIDENCE/logout.txt"
grep -q 'boolean true' "$OWODE_SESSION_EVIDENCE/logout.txt"
wait "$shell_pid"
shell_pid=
printf '%s\n' 'Installed shell exited normally after owned-session logout.' > "$OWODE_SESSION_EVIDENCE/lifecycle.txt"
