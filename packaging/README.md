# owoDE prerelease packages

CNB builds Debian 13 packages with distribution Qt 6.8 and KWin 6.3. CircleCI
also maintains the Ubuntu and Fedora build paths.

| Package | Contents |
| --- | --- |
| `klde-shell-preview` | Native desktop shell, standalone visual preview, lock-screen presentation, session defaults and appearance settings portal |
| `owode-session` | Matching KWin Wayland login entry and session helpers |
| `owode-window-effects` | Rounded corners and accent-colored focus outline, built for the exact packaged KWin ABI |
| `owode-files`, `owode-calculator` | Independently installable applications |

The technical shell package name remains stable for upgrades. The installed UI
and login entry use the owoDE brand. Installation instructions are in
[`docs/development/cutefish-debian.md`](../docs/development/cutefish-debian.md).

The runtime job installs the matching packages with apt in a fresh container,
then checks native surfaces, window interactions, login/logout, both lock-screen
presentation paths, ordinary rendering and package removal. The runtime image
contains no Qt development packages. Native scale and shader rendering additionally
have a disposable DRM guest test.

Qt, KDE and GTK libraries come from the distribution. owoDE's QML and artwork
are embedded, with fonts, third-party notices and corresponding source alongside
the packages. Runtime QML modules and SVG decoders are explicit dependencies.

## Artifacts and source

The package artifact directory also contains the matching committed source
archive, full source commit, checksums and control/content listings. Snapshot
versions use the project version followed by a `0.git<commit-time>.<commit>`
Debian revision. The source archive includes KLDE source, assets, license texts
and build scripts; third-party runtime libraries come from Ubuntu repositories
and their corresponding source packages. Keep the binary and corresponding
source available together when redistributing GPL-covered artifacts. A passing
CI job is not a complete distribution/release compliance audit.

Run only in the authoritative cloud build:

```sh
bash tools/package-deb.sh build/ci
```

The CI package maintainer field identifies `KLDE contributors`, with project
contact via [GitHub](https://github.com/ColoMovo-Labs/klde/issues). No email address
is invented. Debian/Ubuntu archive submission requires a designated maintainer
and policy-compliant contact metadata. This experimental CPack artifact is not
represented as archive-ready, a signed release or an official stable package.
Upgrade/downgrade tests, full lintian review, reproducibility and release signing
remain packaging work.

Fedora 44 has an independent source build, CTest, offscreen startup job and
cloud-built packages under the CircleCI `fedora-build` job's
`artifacts/fedora-package/` directory. The preferred artifact is
`klde-shell-preview-*.rpm`, installable with `dnf`; the matching
`owode-shell-fedora44-*.tar.gz` is a rootless `~/.local` fallback. The separate `owode-session-*.noarch.rpm` registers an opt-in Wayland
login entry and depends on its exact matching shell version. The preview RPM
and rootless tarball still do not change the login manager. See
[the session guide](../docs/development/fedora-login-session.md). Installation and tested scope are documented in
[platforms.md](../docs/development/platforms.md).
