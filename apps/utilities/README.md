# owoDE Utilities

The optional `owode-utilities` package adds two Qt Quick applications to the
system launcher. Both follow owoDE's published colors, language and window
layout through the same read-only appearance bridge used by Files and Calculator.

- **Text Editor** opens and saves UTF-8 plain text. It supports word wrap,
  Save As and a discard prompt for unsaved edits. It uses atomic replacement
  and refuses to overwrite a file that changed on disk since opening.
  Text files can be up to 4 MiB.
- **Image Viewer** opens local images with Qt's image plugins. It fits, zooms
  and rotates the view without modifying the source file.

## Optional MetroList

Open **MetroList Integration** in the launcher and choose a matching Linux
AppImage and SHA256SUMS from the [official releases](https://github.com/MetrolistGroup/Metrolist/releases).
Select **Enable MetroList** to copy the verified AppImage to your XDG data
directory and add a MetroList launcher for your account. x86-64 and ARM64 AppImages
are supported. MetroList uses X11 or XWayland and retains its own settings and
playback. **Remove launcher** removes the owoDE launcher entry. The AppImage
and MetroList's data remain available for future use. See the
[upstream Linux instructions](https://github.com/MetrolistGroup/Metrolist/blob/main/docs/install/linux.md)
for AppImage and login requirements.

```sh
cmake -S apps/utilities -B build/utilities -G Ninja
cmake --build build/utilities
ctest --test-dir build/utilities --output-on-failure
```
