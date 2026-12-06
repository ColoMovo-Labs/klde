# Icon library and application icon lookup

## Preferred design source

The user-designated 水生New / Oasis Glass library contains 83 SVGs from a Pixso
export in the internal worktree. With internal access, inspect the catalog and
manifest when choosing a design. In a public checkout, use existing interface
glyphs or installed icon themes. See the
[asset provenance](../legal/third-party.md#user-provided-oasis-glass-icon-library).

Preserve all variants and the artwork's gradients, masks and filters. Some
source layer names describe a different icon; select by visual appearance as
well as metadata. Register selected files in the consuming Qt resource bundle
and verify renderer support before using them in a real page. Keep the existing
butterfly branding and the intended size and purpose of small interface glyphs.

## Runtime application and file icon lookup

The current runtime icon-theme lookup defaults to [Papirus](https://github.com/PapirusDevelopmentTeam/papirus-icon-theme),
provided by the distribution's `papirus-icon-theme` package. Its flat, colorful
application and folder icons accompany the existing Material presentation.
The shell, Files and Calculator select the same default before creating QML
windows. SVG icon support and the theme are explicit runtime dependencies.

`apps/common/IconTheme.h` chooses, in order:

1. An explicit `OWODE_ICON_THEME` environment value.
2. A theme saved in the user's `kdeglobals`, GTK4 settings, or GTK3 settings.
3. Papirus when the user has not chosen a theme.

The previous platform theme remains a fallback, together with Qt's normal
inheritance/hicolor lookup. Running a source checkout without Papirus therefore
still has the host's fallback icons. `OWODE_ICON_THEME=Papirus-Dark owode-files`
can select another installed theme. Selection is currently made at process
startup; restart the app after changing the icon preference.

Managed owoDE login sessions add `/usr/share/owode/defaults` to
`XDG_CONFIG_DIRS`. Read-only KDE/GTK defaults there select Papirus while
per-user configuration retains precedence. GTK's session-local GSettings
schema default is also Papirus; a value stored by the user still wins. An
explicit pre-existing `GSETTINGS_SCHEMA_DIR` is preserved. The session client
passes the scoped defaults to D-Bus activation so newly activated apps can
read them. The nested runner uses the equivalent repository defaults.
No `gsettings set`, user config rewrite or global Qt platform plugin is used.
External applications can retain their own theme preferences or toolkit policy.

Papirus artwork is not vendored or relicensed by owoDE. Distribution packages
retain their own copyright/license notices and updates. The inspected Fedora 44
package is recorded in the build validation artifacts. Existing owoDE branding
and authored interface glyphs are separate from application/file icon lookup.
