#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Called only inside native-session-smoke.sh's private nested compositor.
set -euo pipefail
build_dir=${1:?}
out_dir=${2:?}
[[ "${OWODE_NATIVE_TEST_ISOLATED:-0}" == 1 && "${WAYLAND_DISPLAY:-}" == owode-ci ]]
[[ "$XDG_RUNTIME_DIR" == /tmp/owode-native-ci-* ]]
QT_QPA_PLATFORM=wayland QSG_RHI_BACKEND=opengl OWODE_RIBBON_DIAGNOSTICS=1 \
    QT_FORCE_STDERR_LOGGING=1 WAYLAND_DEBUG=client \
    "$build_dir/bin/klde-shell" --native-shell-surfaces > "$out_dir/multi-shell.log" 2>&1 &
shell_pid=$!
trap 'kill -TERM "$shell_pid" 2>/dev/null || true; wait "$shell_pid" || true' EXIT
python3 - "$out_dir" <<'PY'
import json
from pathlib import Path
import re
import subprocess
import sys
import time

out = Path(sys.argv[1])
log = out / 'multi-shell.log'
report = {'backend': 'isolated KWin nested X11 / Qt RHI OpenGL / llvmpipe',
          'hostConfigurationModified': False, 'phases': []}

def records():
    result = [json.loads(line.split('OWODE_RIBBON_CACHE ', 1)[1])
              for line in log.read_text(errors='replace').splitlines()
              if 'OWODE_RIBBON_CACHE {' in line]
    return [entry for entry in result if entry['cache'] == 'ribbonWallpaperCache']

def rendered_outputs():
    return {entry['output']: entry for entry in records() if entry.get('pixelWidth', 0) > 0}

def wait_for(predicate, description):
    deadline = time.monotonic() + 20
    while time.monotonic() < deadline:
        result = predicate()
        if result:
            return result
        time.sleep(.1)
    raise RuntimeError(description)

def outputs():
    result = subprocess.run(['kscreen-doctor', '-j'], check=True,
                            text=True, capture_output=True)
    return json.loads(result.stdout)

def configure(*arguments):
    result = subprocess.run(['kscreen-doctor', *arguments], check=True,
                            text=True, capture_output=True)
    with (out / 'kscreen-commands.log').open('a') as stream:
        stream.write(' '.join(arguments) + '\n' + result.stdout + result.stderr)

def checkpoint(name):
    time.sleep(.5)  # finite settling after an explicit output event, never a material refresh timer
    state = outputs()
    (out / (name + '-outputs.json')).write_text(json.dumps(state, indent=2) + '\n')
    frames = {}
    for surface in re.findall(r'-> wl_surface[#@](\d+)\.frame\(', log.read_text(errors='replace')):
        frames[surface] = frames.get(surface, 0) + 1
    report['phases'].append({'name': name, 'outputs': state, 'cacheRecords': records(),
                            'surfaceFrameRequests': frames})
    (out / 'ribbon-multi-output.json').write_text(json.dumps(report, indent=2) + '\n')

initial = outputs()
active = [item for item in initial['outputs'] if item['connected'] and item['enabled']]
assert len(active) == 2, initial
expected_outputs = {item['name'] for item in active}
wait_for(lambda: set(rendered_outputs()) == expected_outputs,
         'Both actual Ribbon surfaces must publish a cache')
second = str(active[1]['id'])
checkpoint('two-outputs-1x')
baseline = list(rendered_outputs().values())
assert len({r['key'] for r in baseline}) == 1, baseline
assert any(r['cacheHit'] for r in baseline), baseline

start = len(records())
configure(f'output.{second}.scale.1.5')
wait_for(lambda: any(r['output'] == active[1]['name'] and 'dpr' in r.get('lastReasons', [])
                     for r in records()[start:]), 'Fractional DPI must invalidate the strip')
checkpoint('mixed-dpi')
mixed = outputs()['outputs']
assert any(abs(item['scale'] - 1.5) < .01 for item in mixed), mixed
assert len({r['pixelHeight'] for r in rendered_outputs().values()}) == 2

start = len(records())
configure(f'output.{second}.position.0,1000')
checkpoint('rearranged')
# Each wallpaper fills its own output. Global position does not change its pixels.
assert len(records()) == start, records()[start:]

configure(f'output.{second}.disable')
wait_for(lambda: sum(item['enabled'] for item in outputs()['outputs']) == 1,
         'Second output did not disable')
checkpoint('one-output')
start = len(records())
configure(f'output.{second}.enable', f'output.{second}.scale.1.5')
wait_for(lambda: any(r['output'] == active[1]['name'] and r.get('cacheHit') and r.get('pixelWidth', 0) > 0
                     for r in records()[start:]), 'Re-enabled output must reuse the CPU cache')
checkpoint('re-enabled')
assert sum(item['enabled'] for item in outputs()['outputs']) == 2
checkpoint('idle-start')
start = len(records())
time.sleep(10)  # observe real telemetry/clock traffic, without refreshing the material
checkpoint('idle-end')
assert len(records()) == start, records()[start:]
begin, end = report['phases'][-2:]
report['idleObservation'] = {
    'seconds': 10,
    'additionalCacheRecords': len(end['cacheRecords']) - len(begin['cacheRecords']),
    'surfaceFrameRequests': {
        surface: count - begin['surfaceFrameRequests'].get(surface, 0)
        for surface, count in end['surfaceFrameRequests'].items()
    },
}
assert not re.search(r'(ReferenceError|TypeError|Shader compilation failed)',
                     log.read_text(errors='replace'))
(out / 'ribbon-multi-output.json').write_text(json.dumps(report, indent=2) + '\n')
print('Ribbon: shared cache, mixed DPI, rearrangement, disable/re-enable and 10-second idle passed')
PY
