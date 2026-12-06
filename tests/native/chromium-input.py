# SPDX-License-Identifier: GPL-3.0-or-later
"""Cloud-only Chromium text-input-v3 stress using an empty synthetic profile."""
import json, os, subprocess as sp, time, urllib.request
from pathlib import Path
import websocket
assert Path('/.dockerenv').exists() and os.environ.get('OWODE_CLOUD_FCITX_TEST') == '1'
r = Path(os.environ['XDG_RUNTIME_DIR'])
assert str(r).startswith('/tmp/owode-input-ci-')
out = Path(os.environ['OWODE_INPUT_EVIDENCE'])
profile = r / 'browser'
xwayland = os.environ.get('OWODE_INPUT_PROTOCOL') == 'xwayland'
protocol_flags = ['--ozone-platform=x11'] if xwayland else ['--ozone-platform=wayland', '--enable-wayland-ime', '--wayland-text-input-version=3']
browser = sp.Popen(['chromium', '--no-sandbox', '--disable-gpu', '--no-first-run', '--disable-sync', '--disable-background-networking', '--disable-component-update', '--disable-extensions', *protocol_flags, '--remote-debugging-address=127.0.0.1', '--remote-debugging-port=0', '--user-data-dir=' + str(profile), Path(__file__).with_suffix('.html').resolve().as_uri()], stdout=(out / 'chromium.log').open('w'), stderr=sp.STDOUT)
try:
    for _ in range(200):
        if (profile / 'DevToolsActivePort').exists():
            break
        if browser.poll() is not None:
            raise RuntimeError('Chromium exited')
        time.sleep(0.1)
    port = (profile / 'DevToolsActivePort').read_text().splitlines()[0]
    for _ in range(100):
        pages = json.load(urllib.request.urlopen('http://127.0.0.1:' + port + '/json'))
        page = next((p for p in pages if p.get('type') == 'page' and 'chromium-input.html' in p.get('url', '')), None)
        if page:
            break
        time.sleep(0.1)
    ws = websocket.create_connection(page['webSocketDebuggerUrl'], timeout=10, suppress_origin=True)
    seq = 0

    def cdp(method, params):
        global seq
        seq += 1
        ident = seq
        ws.send(json.dumps({'id': ident, 'method': method, 'params': params}))
        while True:
            v = json.loads(ws.recv())
            if v.get('id') == ident:
                assert 'error' not in v, v
                return v.get('result', {})

    def read(expr):
        return cdp('Runtime.evaluate', {'expression': expr, 'returnByValue': True}).get('result', {}).get('value')
    for _ in range(100):
        if read('!!document.querySelector("#input")'):
            break
        time.sleep(0.1)
    cdp('Runtime.evaluate', {'expression': 'document.querySelector("#input").focus()'})
    keyenv = os.environ.copy()
    keyenv['DISPLAY'] = os.environ['OWODE_INPUT_PARENT_DISPLAY']
    keyenv['XAUTHORITY'] = os.environ.get('OWODE_INPUT_PARENT_XAUTHORITY', '')

    def key(*args):
        sp.run(['xdotool', *args], env=keyenv, check=True, timeout=15)

    def value():
        return read('document.querySelector("#input").value')

    def clear():
        key('key', 'Escape', 'ctrl+a', 'BackSpace')
        deadline = time.monotonic() + 3
        while (value() or read('window.imeComposing')) and time.monotonic() < deadline:
            time.sleep(0.02)
        assert value() == '' and (not read('window.imeComposing')), value()
        time.sleep(0.1)
    time.sleep(1.5)
    for _ in range(100):
        ready = sp.run(['dbus-send', '--session', '--print-reply', '--dest=org.fcitx.Fcitx5', '/controller', 'org.fcitx.Fcitx.Controller1.Activate'], capture_output=True).returncode == 0
        if ready:
            break
        time.sleep(0.1)
    sp.run(['dbus-send', '--session', '--print-reply', '--dest=org.fcitx.Fcitx5', '/controller', 'org.fcitx.Fcitx.Controller1.SetCurrentIM', 'string:wowtype'], check=True, stdout=sp.DEVNULL)
    deadline = time.monotonic() + 30
    while True:
        clear()
        key('type', '--clearmodifiers', '--delay', '80', 'nihao')
        key('key', 'space')
        time.sleep(0.3)
        if value() == '你好':
            break
        if time.monotonic() > deadline:
            raise AssertionError('Chinese readiness failed: ' + repr(value()))
        time.sleep(0.5)
    trials = []
    phrase = 'nihaoshijiezhegeshurufaceshihenshunli'
    for delay in [20, 5, 1, 0]:
        for attempt in range(12):
            clear()
            key('type', '--clearmodifiers', '--delay', str(delay), phrase)
            key('key', 'Return')
            deadline = time.monotonic() + 10
            while time.monotonic() < deadline:
                if not read('window.imeComposing') and value().rstrip('\n') == phrase:
                    break
                time.sleep(0.05)
            (out / 'chromium-events.json').write_text(json.dumps(read('window.imeEvents'), ensure_ascii=False, indent=2))
            observed = value().rstrip('\n')
            trial = {'delayMs': delay, 'attempt': attempt, 'expected': phrase, 'observed': observed, 'matched': observed == phrase}
            trials.append(trial)
            (out / 'chromium-rapid-input.json').write_text(json.dumps(trials, indent=2))
            assert trial['matched'], trial
    def rolling(text):
        # Press the next key before releasing its predecessor, as a physical
        # keyboard does during fluent typing. Adjacent equal keys need a release.
        symbols = ['space' if ch == ' ' else ch for ch in text]
        commands = ['keydown', '--delay', '0', symbols[0]]
        previous = symbols[0]
        for symbol in symbols[1:]:
            if symbol == previous:
                commands += ['keyup', '--delay', '0', previous, 'keydown', '--delay', '0', symbol]
            else:
                commands += ['keydown', '--delay', '0', symbol, 'keyup', '--delay', '0', previous]
            previous = symbol
        commands += ['keyup', '--delay', '0', previous]
        key(*commands)

    # Establish this dictionary/profile's actual top candidates at a slow pace.
    # Homophones (e.g. shijie -> 师姐/世界) are not dropped-key failures.
    clear()
    key('type', '--clearmodifiers', '--delay', '80', 'nihao shijie zhongguo ')
    deadline = time.monotonic() + 5
    while read('window.imeComposing') and time.monotonic() < deadline:
        time.sleep(0.02)
    slow_commits = value().rstrip('\n')
    assert len(slow_commits) == 6 and all('\u4e00' <= c <= '\u9fff' for c in slow_commits), slow_commits
    notification_count = 0
    with_shell = os.environ.get('OWODE_INPUT_WITH_SHELL') == '1'
    if with_shell:
        import dbus
        notification_bus = dbus.SessionBus(private=True)
        deadline = time.monotonic() + 10
        while not notification_bus.name_has_owner('org.freedesktop.Notifications'):
            if time.monotonic() >= deadline:
                raise RuntimeError('owoDE notification service did not start')
            time.sleep(0.05)
    natural = []
    for scenario, text, expected in [
        ('rollover-pinyin', phrase, phrase),
        ('rollover-candidate-commits', 'nihao shijie zhongguo ', slow_commits)
    ]:
        for attempt in range(12):
            clear()
            if with_shell:
                notification_bus.call_blocking('org.freedesktop.Notifications', '/org/freedesktop/Notifications',
                    'org.freedesktop.Notifications', 'Notify', 'susssasa{sv}i',
                    ('owoDE IME regression', 0, '', 'Synthetic notification', 'Input remains in the test field', [], {}, 1200))
                notification_count += 1
            rolling(text)
            if scenario == 'rollover-pinyin':
                key('key', 'Return')
            deadline = time.monotonic() + 5
            while time.monotonic() < deadline:
                if not read('window.imeComposing') and value().rstrip('\n') == expected:
                    break
                time.sleep(0.02)
            trial = {'scenario': scenario, 'attempt': attempt, 'expected': expected,
                     'observed': value().rstrip('\n')}
            trial['matched'] = trial['observed'] == expected
            natural.append(trial)
            (out / 'chromium-rollover.json').write_text(json.dumps(natural, ensure_ascii=False, indent=2))
            (out / 'chromium-events.json').write_text(json.dumps(read('window.imeEvents'), ensure_ascii=False, indent=2))
            assert trial['matched'], trial
    (out / 'chromium-events.json').write_text(json.dumps(read('window.imeEvents'), ensure_ascii=False, indent=2))
    (out / 'chromium-result.json').write_text(json.dumps({'trials': len(trials), 'matched': sum((x['matched'] for x in trials)), 'rolloverTrials': len(natural), 'rolloverMatched': sum(x['matched'] for x in natural), 'nativeWaylandRequested': not xwayland, 'requestedTextInputVersion': None if xwayland else 3, 'existingDaemon': os.environ.get('OWODE_INPUT_EXISTING_DAEMON') == '1', 'realShell': with_shell, 'notificationsDuringInput': notification_count, 'ownerProfileUsed': False, 'actualCodexTested': False}, indent=2))
    print('Chromium synthetic trials:', len(trials), 'all matched', flush=True)
finally:
    browser.terminate()
    try:
        browser.wait(10)
    except sp.TimeoutExpired:
        browser.kill()
        browser.wait()
