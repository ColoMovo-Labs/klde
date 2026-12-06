#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise real Shell/SNI/DBusMenu in the native runner's private compositor."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time
import traceback
import dbus
import dbus.mainloop.glib
import dbus.service
import pyatspi
from gi.repository import GLib

dbus.mainloop.glib.DBusGMainLoop(set_as_default=True)


class Fixture(dbus.service.Object):
    def __init__(self, bus, icon):
        self.bus_name = dbus.service.BusName('org.owode.PopupAudit', bus=bus)
        super().__init__(self.bus_name, '/StatusNotifierItem')
        self.icon = icon

    @dbus.service.method('org.freedesktop.DBus.Properties', in_signature='s', out_signature='a{sv}')
    def GetAll(self, interface):
        return {'Id': 'owode-popup-audit', 'Title': 'owoDE menu fixture',
                'Status': 'Active', 'IconName': self.icon, 'ItemIsMenu': True,
                'Menu': dbus.ObjectPath('/Menu')}


class Menu(dbus.service.Object):
    def __init__(self, name):
        super().__init__(name, '/Menu')
        self.events = []

    @dbus.service.method('com.canonical.dbusmenu', in_signature='i', out_signature='b')
    def AboutToShow(self, parent):
        return False

    @dbus.service.method('com.canonical.dbusmenu', in_signature='iias', out_signature='u(ia{sv}av)')
    def GetLayout(self, parent, depth, properties):
        def node(identifier, values):
            return dbus.Struct((dbus.Int32(identifier), dbus.Dictionary(values, signature='sv'),
                                dbus.Array([], signature='v')), signature='ia{sv}av', variant_level=1)
        children = ([node(1, {'label': 'Fixture Open'}),
                     node(2, {'label': 'Fixture Disabled', 'enabled': False}),
                     node(3, {'type': 'separator'}),
                     node(4, {'label': 'Fixture More', 'children-display': 'submenu'})]
                    + [node(i, {'label': 'Fixture extra ' + str(i)}) for i in range(10, 22)]
                    + [node(99, {'label': 'Fixture Last'})]
                    if parent == 0 else
                    [node(6, {'label': 'Fixture Checked', 'toggle-type': 'checkmark', 'toggle-state': 1})])
        return dbus.UInt32(1), dbus.Struct((dbus.Int32(parent), dbus.Dictionary({}, signature='sv'),
                                          dbus.Array(children, signature='v')), signature='ia{sv}av')

    @dbus.service.method('com.canonical.dbusmenu', in_signature='isvu', out_signature='')
    def Event(self, identifier, event, data, timestamp):
        self.events.append([int(identifier), str(event)])


def walk(node):
    yield node
    for child in node:
        if child is not None:
            yield from walk(child)


def wait_for(function, label):
    deadline = time.monotonic() + 20
    while time.monotonic() < deadline:
        context = GLib.MainContext.default()
        while context.pending():
            context.iteration(False)
        result = function()
        if result:
            return result
        time.sleep(.1)
    raise AssertionError(label)


assert os.environ.get('OWODE_NATIVE_TEST_ISOLATED') == '1'
assert os.environ.get('WAYLAND_DISPLAY') == 'owode-ci'
binary = str(Path(sys.argv[1]).resolve())
output = Path(sys.argv[2]).resolve()
output.mkdir(parents=True, exist_ok=True)
theme = sys.argv[3] if len(sys.argv) > 3 else 'light'
assert theme in ('light', 'dark')
icon = str(Path('assets/icons/klde.svg').resolve())
bus = dbus.SessionBus()
fixture = Fixture(bus, icon)
menu = Menu(fixture.bus_name)
with tempfile.TemporaryDirectory(prefix='owode-tray-audit-') as directory:
    private = Path(directory)
    (private / 'config/owode').mkdir(parents=True)
    (private / 'config/owode/shell.conf').write_text('[meta]\nversion=1\n[scenes]\nbalanced\\theme=' + theme + '\n')
    env = os.environ.copy()
    env.update({'XDG_CONFIG_HOME': str(private / 'config'), 'XDG_CACHE_HOME': str(private / 'cache'),
                'XDG_DATA_HOME': str(private / 'data'), 'QT_LINUX_ACCESSIBILITY_ALWAYS_ON': '1',
                'QT_QPA_PLATFORM': 'wayland', 'QT_QUICK_BACKEND': '',
                'QSG_RHI_BACKEND': 'opengl', 'LIBGL_ALWAYS_SOFTWARE': '1'})
    with (output / 'shell.log').open('w+') as log:
        process = subprocess.Popen([binary, '--native-shell-surfaces', '--view', 'tray',
                                    '--applications', 'system', '--locale', 'en'],
                                   env=env, stdout=log, stderr=log)
        try:
            desktop = pyatspi.Registry.getDesktop(0)
            app = wait_for(lambda: next((node for node in desktop if node.get_process_id() == process.pid), None),
                           'Owned Shell AT-SPI application missing')
            wait_for(lambda: bus.name_has_owner('org.kde.StatusNotifierWatcher'), 'SNI watcher missing')
            watcher = dbus.Interface(bus.get_object('org.kde.StatusNotifierWatcher', '/StatusNotifierWatcher'),
                                     'org.kde.StatusNotifierWatcher')
            watcher.RegisterStatusNotifierItem('org.owode.PopupAudit')

            def named(name):
                return next((node for node in walk(app) if node.name == name), None)

            def activate(node):
                actions = node.queryAction()
                index = next(i for i in range(actions.nActions)
                             if actions.getName(i).lower() in ('press', 'click'))
                assert actions.doAction(index)

            def focused(name):
                node = named(name)
                return node and node.getState().contains(pyatspi.STATE_FOCUSED)

            activate(wait_for(lambda: named('owoDE menu fixture'), 'Real tray application button missing'))
            opened = wait_for(lambda: named('Fixture Open'), 'DBusMenu layout did not reach the real popup')
            menu_role = opened.getRoleName()
            disabled = wait_for(lambda: named('Fixture Disabled'), 'Disabled item missing')
            assert not disabled.getState().contains(pyatspi.STATE_ENABLED)
            assert opened.queryComponent().grabFocus()
            wait_for(lambda: focused('Fixture Open'), 'Initial item focus missing')
            daemon = dbus.Interface(bus.get_object('org.freedesktop.DBus', '/org/freedesktop/DBus'),
                                    'org.freedesktop.DBus')
            compositor_pid = int(daemon.GetConnectionUnixProcessID('org.kde.KWin'))
            windows = subprocess.check_output(['xdotool', 'search', '--onlyvisible', '--pid', str(compositor_pid)], text=True).split()
            window = windows[0]
            owner = subprocess.check_output(['xdotool', 'getwindowpid', window], text=True).strip()
            assert int(owner) == compositor_pid

            def key(name):
                subprocess.run(['xdotool', 'key', '--clearmodifiers', '--window', window, name], check=True)

            def capture(name):
                # Protocol/a11y state can precede presentation of the finite
                # material/layout transition on the software renderer.
                time.sleep(.4)
                result = subprocess.run([str(Path(binary).parent / 'owode-native-capture'), str(output / name)])
                assert result.returncode == 0

            capture('tray-menu-' + theme + '.png')
            key('Down')
            wait_for(lambda: focused('Fixture More'), 'Down did not skip disabled item and separator')
            key('Home')
            wait_for(lambda: focused('Fixture Open'), 'Home did not focus first enabled item')
            key('End')
            wait_for(lambda: focused('Fixture Last'), 'End did not focus last enabled item')
            assert named('Fixture Last').getState().contains(pyatspi.STATE_SHOWING)
            capture('tray-menu-end-' + theme + '.png')
            key('Home')
            wait_for(lambda: focused('Fixture Open'), 'Home did not scroll back to first item')
            key('Down')
            wait_for(lambda: focused('Fixture More'), 'Submenu focus missing')
            key('Right')
            checked = wait_for(lambda: named('Fixture Checked'), 'Submenu did not load through DBusMenu')
            wait_for(lambda: checked.getState().contains(pyatspi.STATE_CHECKED), 'Confirmed check state missing from AT-SPI')
            capture('tray-submenu-' + theme + '.png')
            key('Left')
            wait_for(lambda: focused('Fixture Open'), 'Left did not return to parent menu')
            key('space')
            wait_for(lambda: [1, 'clicked'] in menu.events, 'Requested action did not reach the application')
            assert not any(identifier in (2, 3) for identifier, event in menu.events)
            result = {'scope': 'Real native Shell and SNI/DBusMenu with an explicitly synthetic application on private KWin/D-Bus/Xvfb',
                      'applicationPid': process.pid, 'compositorPid': compositor_pid, 'ownedViewport': window,
                      'theme': theme, 'menuRole': menu_role, 'skipDisabledAndSeparator': True,
                      'homeEndNavigation': True, 'submenuRightLeft': True,
                      'confirmedCheckedState': True, 'applicationEvents': menu.events,
                      'hostSessionChanged': False}
            (output / 'summary.json').write_text(json.dumps(result, indent=2) + '\n')
            print(json.dumps(result, indent=2))
        except BaseException:
            (output / 'failure.txt').write_text(traceback.format_exc())
            traceback.print_exc()
            raise
        finally:
            process.terminate()
            process.wait(timeout=10)
