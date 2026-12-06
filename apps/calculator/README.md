# owoDE Calculator: Lingmo engine ports

An independent Qt 6 application, not a shell mock. It uses Lingmo Calculator's
arbitrary-precision engine and an owoDE frontend, with the shell's actual
`MonetPalette.qml`. Runtime is offline; no telemetry, session daemon, platform
theme plugin or LingmoUI installation is required. Use `--dark`, `--locale en`
or `--locale zh_CN`, and `--wallpaper snow|abstract|quiet|kemono` to override
the live shell appearance and language. Use Copy result or Ctrl+Shift+C to
copy the current result in either mode. Windowing uses ordinary Qt Wayland/XCB application roles.

Application icons default to the distribution's Papirus package, with the same
explicit user-theme and `OWODE_ICON_THEME` precedence as the shell and Files.
The matching source package includes `apps/common/IconTheme.h`.

Version 0.2 adds a programmer mode, adapted from the current Lingmo Calculator's
independent C++20 integer engine. Select **Programmer** in the mode picker or run
`owode-calculator --mode programmer` (also available as a desktop-file action).
The QML frontend is authored for owoDE, shares its Monet palette and has Chinese
and English labels. No Lingmo SDK or Cutefish Toolkit is required.

Programmer mode evaluates unsigned 64-bit words: arithmetic wraps modulo 2^64,
right shift is logical, and shift counts must be 0–63. Literal overflow is an
error rather than truncation. HEX/DEC/OCT/BIN select the input and output base;
`0x`, `0o`, `0b` prefixes override a literal's base. `& | ^ ~ << >>`, parentheses,
and integer arithmetic are supported. Conversion rows can be selected/copied,
including full-width 64-bit binary results. Invalid keypad digits are disabled;
invalid pasted/keyboard input produces an error. Changing base evaluates any
pending expression in the old base first, preserving input and base on failure.
In hexadecimal, **C** is a digit and **AC** clears. Escape clears in both modes.
Switching modes clears the expression; no expression history is persisted.
Basic mode continues to use the original arbitrary-precision decimal engine.

## Provenance and modifications

Adaptation and allocator corrections by owoDE contributors, 2026-10-24.
The patched engine file also carries a dated modification notice.

Programmer engine added on 2026-11-10 from Lingmo commit
`33d7ec8fa78181b02143aa63acea9326674722fd`. The three files in
`vendor/lingmo-programmer` are unchanged, retain their 2026 LingmoOS Contributors
GPL-3.0-or-later notices, and have hashes in `upstream.json`. Only
`programmer.cpp` is compiled. `calculator.h` supplies the shared error types;
the upstream floating-point implementation, SDK frontend and artwork are not
included. The complete reused source and GPL text ship inside the package.

Upstream: <https://github.com/LingmoOS/lingmo-calculator>, commit
`c2fdb5c80049ce6ffb02571e4bbc64fca1c2366e`.
Verified archive SHA256:
`9560a14d302e797ac0606ea79ced47c8da3bf25de1e00979b9a2b070093bc417`.

- CuteOS/revenmartin's application wrapper: GPL-3.0-or-later. Read for the port;
  the original wrapper is retained in the corresponding-source archive.
- `engine/*`: Ariya Hidayat/SpeedCrunch and GNU bc, Free Software Foundation,
  Philip A. Nelson; original per-file GPL-2.0-or-later notices are preserved.
  The combined adaptation is distributed under GPL-3.0-or-later.
- The fetch script changes two `delete[]` calls to `free` in `hmath.cpp` to match
  `formatFixed`'s allocator. Our wrapper evaluates once, owns its Evaluator with
  RAII, frees formatted results and limits input to bounded basic arithmetic.
- The independent frontend replaces LingmoUI, branding and icon-theme hooks;
  it does not inject a global Qt platform plugin. No Lingmo artwork was copied.

Packages contain the original upstream source archive, the complete port source,
the shared palette, reproducible fetch/patch script and GPL text under
`/usr/share/doc/owode-calculator/`. Cloud artifacts also provide corresponding
source archives next to each binary. Preserve all notices when redistributing.
The fetch script accepts `--archive /path/to/lingmo-calculator-source.tar.gz`
to reconstruct the patched engine offline. The cloud job also configures a new
build from the source installed with the package to check its completeness.

## Cloud validation

`tools/cloud-calculator.sh` fetches, verifies, patches, builds and tests this
optional app in an Ubuntu or Fedora cloud container. It does not run as part
of the default shell build. CMake never downloads dependencies on its own.

The cloud jobs check precedence, parentheses, decimals, Unicode operators,
invalid input and recovery; exercise keyboard entry, Return, keypad clicks and Escape in the real QML
window; render light/dark Chinese/English windows; build
and install a `.deb` or RPM; then start the installed executable. Headless
correctness does not establish interactive Wayland, screen-reader or long-term
daily-use acceptance. Those remain explicit target-host checks.

The same jobs now cover both modes, exact integer values above 2^53, 64-bit
wrapping/conversion, invalid shifts/digits/divisors, nesting limits, and error
recovery. The UI test exercises hexadecimal C, AC, base changes, invalid
conversion retention, disabled digits and keyboard input in binary mode.
The broader [app port status](../../docs/reuse/app-ports.md) records the next
Lingmo/Cutefish components and their current dependency boundaries.
