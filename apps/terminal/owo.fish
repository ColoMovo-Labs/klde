# SPDX-License-Identifier: GPL-3.0-or-later

# Apply the owo prompt only over the stock Fish prompt.
set -l prompt_source (functions --details fish_prompt)
if test "$prompt_source" = "$__fish_data_dir/functions/fish_prompt.fish"
    function fish_prompt
        set -l command_status $status
        set_color --bold cyan
        printf 'owo '
        set_color blue
        printf '%s' (prompt_pwd)
        set_color normal
        fish_git_prompt ' (%s)'
        if test $command_status -ne 0
            set_color red
            printf ' [%s]' $command_status
        end
        set_color --bold cyan
        printf '\n❯ '
        set_color normal
    end
end

if status is-interactive; and test -x "$argv[1]"
    set -g __owode_history_helper "$argv[1]"

    function __owode_remember_directory --on-event fish_preexec
        set -g __owode_command_directory "$PWD"
    end

    function __owode_record_success --on-event fish_postexec
        set -l command_status $status
        test "$command_status" -eq 0; or return
        test -z "$fish_private_mode"; or return
        "$__owode_history_helper" record "$__owode_command_directory" "$argv[1]" >/dev/null 2>&1
    end

    function __owode_pick_command
        test -z "$fish_private_mode"; or return
        set -l candidates ("$__owode_history_helper" rank "$PWD")
        test (count $candidates) -gt 0; or return
        set -l prefix (commandline --cut-at-cursor | string collect)
        set -l selected (printf '%s\n' $candidates | command env -u FZF_DEFAULT_OPTS -u FZF_DEFAULT_OPTS_FILE fzf \
            --no-sort --no-extended --layout=reverse --height=55% --border=rounded --color=16 \
            --prompt='owo › ' --query="$prefix")
        if test (count $selected) -eq 1
            commandline --replace -- "$selected[1]"
            commandline --cursor (string length -- "$selected[1]")
        end
        commandline --function repaint
    end

    bind --user -M default \ej >/dev/null 2>&1; or bind -M default \ej __owode_pick_command
    bind --user -M insert \ej >/dev/null 2>&1; or bind -M insert \ej __owode_pick_command
end
