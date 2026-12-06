#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail

build_dir=build/terminal
out_dir="$PWD/artifacts/terminal"
mkdir -p "$out_dir"
cmake -S apps/terminal -B "$build_dir" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build "$build_dir" --parallel 4
cpack --config "$build_dir/CPackConfig.cmake" -G DEB -B "$out_dir"
version="$(sed -n 's/^CMAKE_PROJECT_VERSION:STATIC=//p' "$build_dir/CMakeCache.txt")"
package="$out_dir/owode-terminal_${version}_$(dpkg --print-architecture).deb"
apt-get install -y --no-install-recommends --reinstall "$package"
desktop-file-validate /usr/share/applications/org.owode.Terminal.desktop

runtime="$(mktemp -d)"
trap 'rm -rf -- "$runtime"' EXIT
mkdir -p "$runtime/config/owode" "$runtime/home/project dir/child" "$runtime/home/project dir/release notes"
printf '[Appearance]\ndarkMode=false\n' > "$runtime/config/owode/lockscreen.conf"
printf '[language]\nlocale=zh_CN\n' > "$runtime/config/owode/shell.conf"
printf '[shell]\nprofile=system\n' > "$runtime/config/owode/terminal.conf"
git -C "$runtime/home/project dir" init -q -b main
git -C "$runtime/home/project dir" -c commit.gpgSign=false \
    -c user.name='owoDE test' -c user.email=terminal@example.invalid \
    commit -q --allow-empty -m 'Test worktree'
install -m 0700 "$(command -v kwin_wayland)" "$runtime/kwin_wayland"
cat > "$runtime/home/.bashrc" <<'BASHRC'
PS1='\w \$ '
BASHRC
cat > "$runtime/home/show-colors" <<'COLORS'
clear
printf '\n\033[34mowoDE Terminal\033[0m  /  KWin Wayland\n\n'
printf '  \033[31mred\033[0m  \033[32mgreen\033[0m  \033[33myellow\033[0m  \033[34mblue\033[0m  \033[35mmagenta\033[0m  \033[36mcyan\033[0m\n\n'
COLORS
cat > "$runtime/verify.sh" <<'BASH'
#!/usr/bin/env bash
set -euo pipefail
at_nested_display() {
    env DISPLAY="$OWODE_TEST_DISPLAY" XAUTHORITY="$OWODE_TEST_XAUTHORITY" "$@"
}
type_command() {
    at_nested_display xdotool type --clearmodifiers "$1"
    at_nested_display xdotool key Return
}
wait_for_text() {
    for _ in {1..80}; do
        if [[ -f "$2" ]] && grep -Fxq "$1" "$2"; then
            return
        fi
        sleep .1
    done
    printf 'Expected %s in %s\n' "$1" "$2" >&2
    return 1
}
capture() {
    at_nested_display import -window root "$OWODE_TERM_OUT/terminal-$1.png"
    local histogram
    histogram=$(magick "$OWODE_TERM_OUT/terminal-$1.png" -depth 8 -format '%c' histogram:info:-)
    if ! grep -iqF "$2" <<< "$histogram"; then
        printf 'Expected the owoDE %s background, %s\n' "$1" "$2" >&2
        return 1
    fi
}
start_terminal() {
    local log="$OWODE_TERM_OUT/terminal-$1-wayland.log"
    env -u QT_QPA_PLATFORMTHEME QT_QPA_PLATFORM=wayland WAYLAND_DEBUG=client SHELL=/bin/bash \
        HOME="$XDG_RUNTIME_DIR/home" /usr/bin/owode-terminal \
        --working-directory "$XDG_RUNTIME_DIR/home/project dir" > "$log" 2>&1 &
    terminal_pid=$!
    for _ in {1..80}; do
        kill -0 "$terminal_pid"
        if grep -Eq 'xdg_toplevel#[0-9]+\.set_app_id\("org\.owode\.Terminal"\)' "$log" &&
            grep -Eq 'wl_keyboard#[0-9]+\.enter' "$log"; then
            sleep .25
            return
        fi
        sleep .1
    done
    printf 'The Wayland terminal did not receive keyboard focus.\n' >&2
    return 1
}
terminal_pid=
trap 'if [[ -n "$terminal_pid" ]]; then kill "$terminal_pid" 2>/dev/null || true; fi' EXIT
start_terminal system
type_command "test -t 0 && test -t 1 && test \"\$TERM\" = xterm-256color && pwd > '$XDG_RUNTIME_DIR/pty-cwd'"
wait_for_text "$XDG_RUNTIME_DIR/home/project dir" "$XDG_RUNTIME_DIR/pty-cwd"
type_command "test -n \"\$BASH_VERSION\" && echo bash > '$XDG_RUNTIME_DIR/system-shell'"
wait_for_text bash "$XDG_RUNTIME_DIR/system-shell"

type_command "cd child && pwd > '$XDG_RUNTIME_DIR/first-tab-cwd'"
wait_for_text "$XDG_RUNTIME_DIR/home/project dir/child" "$XDG_RUNTIME_DIR/first-tab-cwd"
at_nested_display xdotool key ctrl+shift+t
sleep .25
type_command "pwd > '$XDG_RUNTIME_DIR/second-tab-cwd'"
wait_for_text "$XDG_RUNTIME_DIR/home/project dir/child" "$XDG_RUNTIME_DIR/second-tab-cwd"
type_command 'source ~/show-colors'
sleep .3
capture light '#FAF8FF'

printf '[Appearance]\ndarkMode=true\n' > "$XDG_CONFIG_HOME/owode/next.conf"
mv "$XDG_CONFIG_HOME/owode/next.conf" "$XDG_CONFIG_HOME/owode/lockscreen.conf"
at_nested_display xdotool key ctrl+equal
wait_for_text 'pointSize=12' "$XDG_CONFIG_HOME/owode/terminal.conf"
sleep .3
capture dark '#161625'
# Ctrl+C still reaches the foreground program from a focused shell.
type_command "sleep 120 & pid=\$!; echo \$pid > '$XDG_RUNTIME_DIR/sleeper'; wait \$pid"
for _ in {1..40}; do
    [[ ! -s "$XDG_RUNTIME_DIR/sleeper" ]] || break
    sleep .1
done
test -s "$XDG_RUNTIME_DIR/sleeper"
at_nested_display xdotool key ctrl+c
type_command "kill \$pid 2>/dev/null; echo ready > '$XDG_RUNTIME_DIR/after-interrupt'"
wait_for_text ready "$XDG_RUNTIME_DIR/after-interrupt"
type_command 'exit'
sleep .3
type_command "echo first > '$XDG_RUNTIME_DIR/returned'"
wait_for_text first "$XDG_RUNTIME_DIR/returned"
type_command 'exit'
wait "$terminal_pid"

# The default profile is Fish even when the login-shell environment says Bash.
printf '[appearance]\ntheme=snow-night\n' > "$XDG_CONFIG_HOME/owode/terminal.conf"
start_terminal fish
type_command "test -n \"\$FISH_VERSION\"; and echo fish > '$XDG_RUNTIME_DIR/smart-shell'"
wait_for_text fish "$XDG_RUNTIME_DIR/smart-shell"
type_command "functions --details fish_prompt > '$XDG_RUNTIME_DIR/owo-prompt'"
wait_for_text /usr/share/owode-terminal/owo.fish "$XDG_RUNTIME_DIR/owo-prompt"

# Git rejects --vers. This command can only succeed if Tab expands the option.
at_nested_display xdotool type --clearmodifiers 'git --vers'
at_nested_display xdotool key Tab
sleep .25
type_command " > '$XDG_RUNTIME_DIR/completed-option'"
if ! wait_for_text "$(git --version)" "$XDG_RUNTIME_DIR/completed-option"; then
    capture option-failure '#111C30'
    exit 1
fi

at_nested_display xdotool type --clearmodifiers 'cd rele'
at_nested_display xdotool key Tab Return
type_command "pwd > '$XDG_RUNTIME_DIR/smart-cwd'"
wait_for_text "$XDG_RUNTIME_DIR/home/project dir/release notes" "$XDG_RUNTIME_DIR/smart-cwd"

type_command "echo owo-history-ready > '$XDG_RUNTIME_DIR/history-result'"
wait_for_text owo-history-ready "$XDG_RUNTIME_DIR/history-result"
rm "$XDG_RUNTIME_DIR/history-result"
at_nested_display xdotool type --clearmodifiers 'echo owo-his'
sleep .35
at_nested_display xdotool key Right Return
wait_for_text owo-history-ready "$XDG_RUNTIME_DIR/history-result"

rm "$XDG_RUNTIME_DIR/history-result"
at_nested_display xdotool key ctrl+r
at_nested_display xdotool type --clearmodifiers 'owo-history-ready'
sleep .35
capture history '#111C30'
at_nested_display xdotool key Return
sleep .2
if [[ ! -s "$XDG_RUNTIME_DIR/history-result" ]]; then
    at_nested_display xdotool key Return
fi
wait_for_text owo-history-ready "$XDG_RUNTIME_DIR/history-result"

# Train the real session with two commands sharing a prefix. The older one
# wins because it ran more often, and selecting it must leave it unexecuted.
for _ in {1..3}; do
    type_command 'echo owo-adaptive-common > $XDG_RUNTIME_DIR/learned-result'
done
type_command 'echo owo-adaptive-recent > $XDG_RUNTIME_DIR/learned-result'
wait_for_text owo-adaptive-recent "$XDG_RUNTIME_DIR/learned-result"
rm "$XDG_RUNTIME_DIR/learned-result"
at_nested_display xdotool type --clearmodifiers 'echo owo-adaptive'
at_nested_display xdotool key alt+j
sleep .45
capture adaptive '#111C30'
at_nested_display xdotool key Return
sleep .25
test ! -e "$XDG_RUNTIME_DIR/learned-result"
at_nested_display xdotool key Return
wait_for_text owo-adaptive-common "$XDG_RUNTIME_DIR/learned-result"

at_nested_display xdotool type --clearmodifiers 'echo owo-cancel-kept-input > $XDG_RUNTIME_DIR/cancel-result'
at_nested_display xdotool key alt+j
sleep .35
at_nested_display xdotool key Escape
sleep .25
test ! -e "$XDG_RUNTIME_DIR/cancel-result"
at_nested_display xdotool key Return
wait_for_text owo-cancel-kept-input "$XDG_RUNTIME_DIR/cancel-result"

helper=/usr/libexec/owode-terminal-history
directory="$XDG_RUNTIME_DIR/home/project dir/release notes"
type_command ' echo owo-unlearned-private-line'
type_command 'set -g fish_private_mode 1'
type_command 'echo owo-unlearned-private-shell'
type_command 'set -e fish_private_mode'
type_command 'false owo-unlearned-failed'
type_command "echo ready > '$XDG_RUNTIME_DIR/learner-tested'"
wait_for_text ready "$XDG_RUNTIME_DIR/learner-tested"
"$helper" rank "$directory" > "$OWODE_TERM_OUT/terminal-rank-test.txt"
grep -Fxq 'echo owo-adaptive-common > $XDG_RUNTIME_DIR/learned-result' "$OWODE_TERM_OUT/terminal-rank-test.txt"
if grep -q 'owo-unlearned-' "$OWODE_TERM_OUT/terminal-rank-test.txt"; then
    printf 'A private or unsuccessful command was learned.\n' >&2
    exit 1
fi

at_nested_display xdotool type --clearmodifiers 'git che'
at_nested_display xdotool key Tab
sleep .35
capture completions '#111C30'
at_nested_display xdotool key Escape
sleep .2
at_nested_display xdotool key ctrl+shift+w
wait "$terminal_pid"

mkdir -p "$XDG_CONFIG_HOME/fish/functions"
printf 'function fish_prompt\n    printf "Custom prompt > "\nend\n' > "$XDG_CONFIG_HOME/fish/functions/fish_prompt.fish"
start_terminal custom
type_command "functions --details fish_prompt > '$XDG_RUNTIME_DIR/custom-prompt'"
wait_for_text "$XDG_CONFIG_HOME/fish/functions/fish_prompt.fish" "$XDG_RUNTIME_DIR/custom-prompt"
type_command 'exit'
wait "$terminal_pid"
terminal_pid=

# Isolate the ranking fixture from the interactive session's learned commands.
rank_helper() {
    XDG_STATE_HOME="$XDG_RUNTIME_DIR/rank-test" "$helper" "$@"
}
rank_helper record /elsewhere 'git status --short'
rank_helper record /elsewhere 'git status --short'
rank_helper record /project 'git status --branch'
mapfile -t local_rank < <(rank_helper rank /project)
mapfile -t global_rank < <(rank_helper rank /unseen)
test "${local_rank[0]}" = 'git status --branch'
test "${global_rank[0]}" = 'git status --short'
printf '[shell]\nlearnHistory=false\n' > "$XDG_CONFIG_HOME/owode/terminal.conf"
rank_helper record /project 'command while learning was paused'
test -z "$(rank_helper rank /project)"
printf '[shell]\nlearnHistory=true\n' > "$XDG_CONFIG_HOME/owode/terminal.conf"
mapfile -t resumed_rank < <(rank_helper rank /project)
test "${#resumed_rank[@]}" = 2
rank_helper clear
test -z "$(rank_helper rank /project)"

printf '%s\n' 'Installed desktop entry validated.' \
    'Native KWin Wayland toplevel and real xterm-256color PTY confirmed.' \
    'Two tabs ran independently and inherited the current directory, including a space in the path.' \
    'The desktop light/dark setting updated the open terminal and screenshots contain both theme backgrounds.' \
    'Keyboard zoom persisted and Ctrl+C interrupted the shell wait.' \
    'Exiting the second session returned focus to the first. Exiting the last session closed the app.' \
    'System-shell mode opened Bash. The default smart profile opened Fish with the owo prompt.' \
    'Fish completed a command option and a path with spaces, replayed an autosuggestion and used Ctrl+R.' \
    'Alt+J ranked real repeated commands ahead of more recent commands. Selection only filled the line, and Esc preserved input.' \
    'Ranking followed the directory context, respected private history, skipped failed commands, and supported pause and clear.' \
    'The Snow Night palette rendered and an existing Fish prompt was preserved.' \
    > "$OWODE_TERM_OUT/terminal-result.txt"
BASH

export OWODE_TERM_OUT="$out_dir"
xvfb-run -a -s '-screen 0 1440x900x24 -nolisten tcp' \
    env -u WAYLAND_DISPLAY -u QT_QPA_PLATFORM \
    XDG_RUNTIME_DIR="$runtime" XDG_CONFIG_HOME="$runtime/config" XDG_CACHE_HOME="$runtime/cache" \
    XDG_DATA_HOME="$runtime/data" XDG_STATE_HOME="$runtime/state" XDG_CURRENT_DESKTOP=owoDE XDG_SESSION_TYPE=wayland \
    LIBGL_ALWAYS_SOFTWARE=1 dbus-run-session -- bash -c '
        export OWODE_TEST_DISPLAY="$DISPLAY" OWODE_TEST_XAUTHORITY="${XAUTHORITY:-}"
        export QT_QPA_PLATFORMTHEME=generic QT_NO_XDG_DESKTOP_PORTAL=1
        timeout 80s "$XDG_RUNTIME_DIR/kwin_wayland" --x11-display "$OWODE_TEST_DISPLAY" \
            --width 1440 --height 900 --socket owode-terminal-ci --xwayland \
            --exit-with-session "bash $XDG_RUNTIME_DIR/verify.sh"
    ' > "$out_dir/terminal-kwin.log" 2>&1
test -s "$out_dir/terminal-result.txt"
(cd "$out_dir" && sha256sum "$(basename "$package")" > terminal-SHA256SUMS.txt)
cat "$out_dir/terminal-result.txt"
