#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
[[ "${OWODE_CLOUD_FCITX_TEST:-0}" == 1 && -f /.dockerenv ]] || exit 2
build_dir=$(realpath "${1:?Cloud build tree}")
out_dir=$(realpath -m "${2:-artifacts/fcitx-native}")
mkdir -p "$out_dir"
runtime_dir=$(mktemp -d /tmp/owode-input-ci-XXXXXX)
chmod 700 "$runtime_dir"
trap 'rm -rf "$runtime_dir"' EXIT
mkdir -p "$runtime_dir/config/fcitx5" "$runtime_dir/data" "$runtime_dir/cache"
method=${OWODE_INPUT_METHOD:-pinyin}
client=${OWODE_INPUT_CLIENT:-qt}
[[ "$client" == qt || "$client" == chromium ]] || exit 2
if [[ "$client" == chromium ]]; then chromium --version > "$out_dir/chromium-version.txt"; fi
[[ "$method" == pinyin || "$method" == wowtype ]] || exit 2
[[ "$client" != chromium || "$method" == wowtype ]] || exit 2
# Synthetic test preferences only. Never overwrite the owner's Fcitx profile.
cat > "$runtime_dir/config/fcitx5/profile" <<PROFILE
[Groups/0]
Name=Default
Default Layout=us
DefaultIM=$method
[Groups/0/Items/0]
Name=keyboard-us
Layout=
[Groups/0/Items/1]
Name=$method
Layout=
[GroupOrder]
0=Default
PROFILE
cp "$(command -v kwin_wayland)" "$runtime_dir/kwin_wayland"
cp packaging/session/owode-input-method "$runtime_dir/input-method"
chmod 700 "$runtime_dir/kwin_wayland" "$runtime_dir/input-method"
"$runtime_dir/input-method" --check > "$out_dir/launcher.txt"
if command -v rpm >/dev/null; then
    rpm -q kwin fcitx5 qt6-qtbase layer-shell-qt > "$out_dir/versions.txt"
else
    dpkg-query -W -f='${Package} ${Version}\n' kwin-wayland fcitx5 libqt6core6t64 layer-shell-qt > "$out_dir/versions.txt"
fi
if [[ "$method" == wowtype ]]; then
    dpkg-query -W -f='${Package} ${Version}\n' wowtype >> "$out_dir/versions.txt"
fi
cat > "$runtime_dir/client" <<'CLIENT'
#!/usr/bin/env bash
set -euo pipefail
dbus-update-activation-environment "DISPLAY=${DISPLAY:-}" "WAYLAND_DISPLAY=$WAYLAND_DISPLAY" \
    XDG_CURRENT_DESKTOP=owoDE XDG_SESSION_TYPE=wayland XMODIFIERS=@im=fcitx
if [[ "$OWODE_INPUT_CLIENT" == chromium ]]; then
    shell_pid=
    if [[ "${OWODE_INPUT_WITH_SHELL:-0}" == 1 ]]; then
        env QT_QPA_PLATFORM=wayland QT_QUICK_BACKEND=software \
            "$OWODE_INPUT_BUILD/bin/klde-shell" --native-shell-surfaces --applications system \
            > "$OWODE_INPUT_EVIDENCE/shell.log" 2>&1 &
        shell_pid=$!
        trap 'kill -TERM "$shell_pid" 2>/dev/null || true; wait "$shell_pid" 2>/dev/null || true' EXIT
    fi
    env WAYLAND_DEBUG=client python3 "$OWODE_INPUT_SOURCE/tests/native/chromium-input.py" \
        > "$OWODE_INPUT_EVIDENCE/test.log" 2>&1
    exit $?
fi
exec env QT_QPA_PLATFORM=wayland QT_QUICK_BACKEND=software WAYLAND_DEBUG=client \
    "$OWODE_INPUT_BUILD/bin/owode-fcitx-native-test" \
    -o "$OWODE_INPUT_EVIDENCE/test-results.xml,junitxml" -o -,txt \
    > "$OWODE_INPUT_EVIDENCE/test.log" 2>&1
CLIENT
chmod 700 "$runtime_dir/client"
# KWin's X11 nested keyboard is unnamed; an unset skip list contains an empty
# name, unintentionally bypassing its input-method grab. Test-only sentinel:
# never set this in the production DRM login entry.
xvfb-run -a -s '-screen 0 1640x1080x24 -nolisten tcp' \
 env -u WAYLAND_DISPLAY -u GTK_IM_MODULE -u QT_IM_MODULE -u QT_IM_MODULES -u SDL_IM_MODULE \
 XDG_RUNTIME_DIR="$runtime_dir" XDG_CONFIG_HOME="$runtime_dir/config" XDG_DATA_HOME="$runtime_dir/data" \
 XDG_CACHE_HOME="$runtime_dir/cache" LIBGL_ALWAYS_SOFTWARE=1 OWODE_MANAGED_SESSION=1 \
 KWIN_DEVICE_SKIPS_INPUT_METHOD=owode-cloud-no-such-device \
 OWODE_INPUT_BUILD="$build_dir" OWODE_INPUT_EVIDENCE="$out_dir" OWODE_CLOUD_FCITX_TEST=1 \
 OWODE_INPUT_METHOD="$method" OWODE_INPUT_CLIENT="$client" OWODE_INPUT_SOURCE="$PWD" WOWTYPE_NO_UPDATE_CHECK=1 \
 XDG_CURRENT_DESKTOP=owoDE XDG_SESSION_TYPE=wayland XMODIFIERS=@im=fcitx WAYLAND_DEBUG=client \
 dbus-run-session -- bash -c '
    set -euo pipefail
    export OWODE_INPUT_PARENT_DISPLAY="$DISPLAY"
    export OWODE_INPUT_PARENT_XAUTHORITY="${XAUTHORITY:-}"
    if [[ "${OWODE_INPUT_EXISTING_DAEMON:-0}" == 1 ]]; then
        # Private synthetic daemon deliberately retains a retired session name.
        # Reusing it must not require terminating the owner input service.
        env WAYLAND_DISPLAY=owode-retired-session XDG_CURRENT_DESKTOP=Lingmo fcitx5 -d > "$OWODE_INPUT_EVIDENCE/existing-fcitx.log" 2>&1
        for _ in $(seq 1 100); do
            owner=$(dbus-send --session --print-reply --dest=org.freedesktop.DBus /org/freedesktop/DBus org.freedesktop.DBus.NameHasOwner string:org.fcitx.Fcitx5)
            [[ "$owner" == *"boolean true"* ]] && break
            sleep .1
        done
        [[ "$owner" == *"boolean true"* ]]
    fi
    cleanup_input() {
        # A unique owner cannot accidentally activate a new daemon during cleanup.
        fcitx_owner=$(dbus-send --session --print-reply --dest=org.freedesktop.DBus \
            /org/freedesktop/DBus org.freedesktop.DBus.GetNameOwner string:org.fcitx.Fcitx5 \
            2>/dev/null | awk '\''/string/ {gsub(/"/, "", $2); print $2}'\'' || true)
        if [[ "$fcitx_owner" == :* ]]; then
            dbus-send --session --print-reply --dest="$fcitx_owner" /controller \
                org.fcitx.Fcitx.Controller1.Exit >/dev/null 2>&1 || true
        fi
        for _ in $(seq 1 30); do
            owner=$(dbus-send --session --print-reply --dest=org.freedesktop.DBus \
                /org/freedesktop/DBus org.freedesktop.DBus.NameHasOwner string:org.fcitx.Fcitx5)
            [[ "$owner" == *"boolean true"* ]] || break
            sleep .1
        done
    }
    trap cleanup_input EXIT
    timeout --signal=TERM --kill-after=5s 180s "$XDG_RUNTIME_DIR/kwin_wayland" \
        --xwayland --x11-display "$DISPLAY" --socket owode-input-ci --width 1600 --height 1000 \
        --inputmethod "$XDG_RUNTIME_DIR/input-method" --no-global-shortcuts \
        --exit-with-session "$XDG_RUNTIME_DIR/client" > "$OWODE_INPUT_EVIDENCE/kwin.log" 2>&1
    test ! -S "$XDG_RUNTIME_DIR/owode-input-ci"
 ' > "$out_dir/session.log" 2>&1
python3 - "$out_dir" "$client" <<'PY'
import json, sys
from pathlib import Path
root = Path(sys.argv[1])
if sys.argv[2] == 'chromium':
    state = json.loads((root / 'chromium-result.json').read_text())
    assert state['trials'] == state['matched'] == 48, state
    assert state['rolloverTrials'] == state['rolloverMatched'] == 24, state
    if not state['nativeWaylandRequested']:
        print('XWayland Chromium: 48 sequential + 24 rollover/candidate-commit trials matched')
        sys.exit(0)
    lines = [line for name in ('kwin.log', 'chromium.log', 'session.log')
             for line in (root / name).read_text(errors='replace').splitlines()
             if 'zwp_text_input_v3' in line]
    assert lines, 'No actual Chromium text-input-v3 evidence'
    (root / 'protocol-v3.txt').write_text('\n'.join(lines) + '\n')
    print('Chromium native Wayland text-input-v3: 48 synthetic WowType trials matched')
    sys.exit(0)
state = json.loads((root / 'input-result.json').read_text())
assert state['text'] == '你好' and state['preedit'], state
assert state['methodAfterShortcut'] == 'keyboard-us', state
protocol = '\n'.join(p.read_text(errors='replace') for p in root.glob('*.log'))
assert 'zwp_input_method_v1' in protocol, 'No KWin input-method-v1 evidence'
assert 'zwp_text_input_v' in protocol, 'No native Qt text-input evidence'
print('Real KWin-launched Fcitx, Qt Wayland Pinyin commit, shortcut status update and tray verified')
PY
