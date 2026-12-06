# owoDE Terminal

A standalone Qt 6 terminal for owoDE. Select **owoDE Terminal** in the
application launcher or run `owode-terminal --working-directory /path`.

The terminal follows owoDE's current light or dark appearance by default.
Use **⋯ → Theme** to choose Light, Dark, Snow Night, or Follow desktop.
Snow Night includes a blue terminal palette with matching tabs and menus.
The theme and text size are saved in `owode/terminal.conf` in the user's XDG
configuration directory.

New tabs default to **Smart completion (Fish)**. Fish offers history suggestions,
contextual completions, and searchable history on the local machine.

| Key | Action |
| --- | --- |
| Tab | Complete the command, option, argument or path |
| Right arrow | Accept the inline suggestion |
| Alt+Right | Accept one word of the suggestion |
| Alt+J | Search commands ranked by usage |
| Ctrl+R | Search command history |

**Alt+J** starts a live filter with the text already typed at the prompt.
It puts frequently used commands from the current directory first, then ranks
across directories by frequency and most recent successful use. Enter copies
the selection into the prompt for editing. Escape returns to the original input.
Only successful single-line commands in the smart shell contribute. A leading
space and Fish private mode both skip learning. The database stays on-device
under the user's XDG state directory. Use the shell menu to pause learning or
clear the terminal's learned commands.

The owo prompt uses the selected terminal palette and displays the current
directory, Git branch when available, and the exit code for a failed command.
An existing custom Fish prompt takes precedence. Select **⋯ → Shell for new
tabs → System shell** to use your login shell and its own startup files.
This preference applies to new tabs and is stored in `owode/terminal.conf`.
Fish is installed as a package dependency independently of the login shell.

Use Ctrl+Shift+T to open a tab in the current tab's working directory,
Ctrl+Shift+W to close it, Ctrl+Shift+C and Ctrl+Shift+V for copy and paste,
and Ctrl+Shift+F to search the current session. Ctrl++, Ctrl+−, and Ctrl+0
adjust and reset text size.

The app links to the distribution's [QTermWidget](https://github.com/lxqt/qtermwidget)
library for terminal rendering and PTY sessions. On Debian 13 the build
dependencies include `libqtermwidget-dev`, `libutf8proc-dev`, and `libsqlite3-dev`. The terminal
is built and packaged separately from the desktop shell with
`tools/cloud-terminal.sh`. It reuses the Material Symbols terminal and close
glyphs already present in the owoDE assets.
