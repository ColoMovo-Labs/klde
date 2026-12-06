#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail

# Preserve the audited upstream integer files byte for byte. Their hashes are
# checked by the calculator's CMake configure step instead of reformatting them.
git ls-files -z -- '*.cpp' '*.h' ':!apps/calculator/vendor/lingmo-programmer/*' ':!apps/files/vendor/lingmo-filemanager/*' ':!third_party/material-color-utilities/*' | xargs -0 -r clang-format --dry-run --Werror
if [[ "${CHECK_CPP_ONLY:-0}" == 1 ]]; then
    exit 0
fi
qt_tools="$(qtpaths6 --query QT_HOST_BINS)"
qmlformat="${QMLFORMAT:-$qt_tools/qmlformat}"
scratch="$(mktemp --suffix=.qml)"
trap 'rm -f "$scratch"' EXIT
while IFS= read -r -d '' source; do
    # Preserve upstream formatting, including Greeter's documented compatibility
    # patch. Installed hashes and provenance are checked by the source contract.
    case "$source" in
        third_party/dux-qml-common/*) continue ;;
        design/Owo/Vendor/Dux/Common/Fonts.qml) ;;
        design/Owo/Vendor/Dux/*) continue ;;
        packaging/lockscreen/org.owode.shell/contents/lockscreen/Greeter.qml|packaging/lockscreen/org.owode.shell/contents/lockscreen/PasswordSync.qml) continue ;;
    esac
    "$qmlformat" "$source" > "$scratch"
    diff -u "$source" "$scratch"
done < <(git ls-files -z -- '*.qml')
