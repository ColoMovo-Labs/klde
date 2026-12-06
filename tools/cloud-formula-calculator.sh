#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
out="$PWD/artifacts/formula-calculator"
python="${OWODE_FORMULA_PYTHON:-python3}"
"$python" -c 'import sys; assert (3,10) <= sys.version_info[:2] < (3,13), "Use Python 3.10–3.12"'
mkdir -p "$out"
"$python" -m venv build/formula-python
python="$PWD/build/formula-python/bin/python"
"$python" -m pip install -r apps/formula-calculator/backend/requirements.txt
"$python" apps/formula-calculator/backend/prepare_models.py --output "$PWD/build/formula-models"
"$python" -m unittest discover -s apps/formula-calculator/tests -p test_backend.py -v 2>&1 | tee "$out/backend-tests.log"
export OWODE_TEST_PYTHON="$python" OWODE_TEST_MODELS="$PWD/build/formula-models"
for major in 5 6; do
    build="build/formula-qt$major"
    cmake -S apps/formula-calculator -B "$build" -G Ninja -DOWODE_QT_MAJOR="$major" -DBUILD_TESTING=ON -DOWODE_FORMULA_TEST_PLATFORM=xcb
    cmake --build "$build" --parallel 2
    mkdir -p "$out/qt$major"
    OWODE_TEST_CAPTURE_DIR="$out/qt$major" xvfb-run -a ctest --test-dir "$build" --output-on-failure --output-junit "$out/qt$major/tests.xml"
done
git rev-parse HEAD > "$out/source-commit.txt"
