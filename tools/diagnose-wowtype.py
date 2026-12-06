#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Read-only, bounded WowType/Fcitx installation metadata. No text or profiles."""
import json
import os
import platform
import shutil
import subprocess


def inspect():
    report = {
        'architecture': platform.machine(),
        'commands': {name: bool(shutil.which(name)) for name in
                     ('fcitx5', 'fcitx5-configtool', 'wowtype-config', 'wowtype-check')},
        'input_module_variables_set': {name: bool(os.environ.get(name)) for name in
                                       ('QT_IM_MODULE', 'GTK_IM_MODULE', 'XMODIFIERS')},
        'session_bus_configured': bool(os.environ.get('DBUS_SESSION_BUS_ADDRESS')),
        'controller': 'unavailable',
        'changes_made': False,
    }
    manager = 'rpm' if shutil.which('rpm') else 'dpkg-query' if shutil.which('dpkg-query') else None
    if manager:
        command = (['rpm', '-q', '--qf', '%{NAME} %{VERSION}-%{RELEASE}\n', 'fcitx5', 'wowtype']
                   if manager == 'rpm' else ['dpkg-query', '-W', '-f=${Package} ${Version}\n', 'fcitx5', 'wowtype'])
        try:
            result = subprocess.run(command, text=True, capture_output=True, timeout=5)
            report['packages'] = result.stdout[:2048].splitlines()
        except (OSError, subprocess.TimeoutExpired):
            report['packages'] = []
    if not report['session_bus_configured']:
        return report
    try:
        import dbus
    except ImportError:
        report['controller'] = 'python-dbus-missing'
        return report
    try:
        bus = dbus.SessionBus()
        owner = bus.get_name_owner('org.fcitx.Fcitx5')
        # Unique-owner destination cannot activate a daemon. No configuration,
        # restart, voice, input capture or log export methods are called.
        controller = dbus.Interface(bus.get_object(owner, '/controller', introspect=False),
                                    'org.fcitx.Fcitx.Controller1')
        methods = controller.AvailableInputMethods(timeout=2)
        group = controller.CurrentInputMethodGroup(timeout=2)
        _, enabled = controller.InputMethodGroupInfo(group, timeout=2)
        current = controller.CurrentInputMethod(timeout=2)
        report.update(controller='ready', current_method=str(current)[:1024],
                      available_count=len(methods), configured_count=len(enabled),
                      wowtype_available=any(str(row[0]) == 'wowtype' for row in methods),
                      wowtype_configured=any(str(row[0]) == 'wowtype' for row in enabled))
    except dbus.DBusException as error:
        report['controller'] = error.get_dbus_name()
    return report


if __name__ == '__main__':
    print(json.dumps(inspect(), ensure_ascii=False, indent=2))
