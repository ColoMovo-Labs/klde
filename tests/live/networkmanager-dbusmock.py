#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""NetworkManagerSource: radio, connection and connectivity state, and the Wi-Fi switch.

SSID and signal strength are accepted on real hardware only: python-dbusmock's
NetworkManager template does not provide a primary connection that
NetworkManagerQt resolves, so those fields are not asserted here.
"""
import json
import sys
import time

import dbus
import dbusmock

import liveprobe

DEVICE_ACTIVATED = 100
STATE_CONNECTED_GLOBAL, STATE_DISCONNECTED = 70, 20
CONNECTIVITY_FULL, CONNECTIVITY_NONE = 4, 1
MANAGER_INTERFACE = 'org.freedesktop.NetworkManager'
WIFI_PERMISSION = MANAGER_INTERFACE + '.enable-disable-wifi'
WIRELESS_INTERFACE = MANAGER_INTERFACE + '.Device.Wireless'


def expect_networks(probe, predicate):
    while line := probe.readline():
        if line.startswith('wifi-networks='):
            rows = json.loads(line.partition('=')[2])
            print('networks:', [(row['name'], row['connected']) for row in rows], flush=True)
            if predicate(rows):
                return rows
    raise AssertionError('Wi-Fi list did not reach the requested state')


def write(probe, command):
    probe.process.stdin.write(command + '\n')
    probe.process.stdin.flush()


def expect_method_calls(mock, method, count):
    for _ in range(60):
        calls = mock.GetMethodCalls(method)
        if len(calls) >= count:
            return calls
        time.sleep(0.05)
    raise AssertionError(f'Expected {count} calls to {method}')


def prepare_access_points(mock, device):
    bus = dbusmock.DBusTestCase.get_dbus(True)
    device_object = bus.get_object(MANAGER_INTERFACE, device)
    device_mock = dbus.Interface(device_object, dbusmock.MOCK_IFACE)
    device_props = dbus.Interface(device_object, dbus.PROPERTIES_IFACE)
    device_mock.AddProperty(WIRELESS_INTERFACE, 'LastScan', dbus.Int64(-1))
    device_mock.AddProperty(WIRELESS_INTERFACE, 'ActiveAccessPoint', dbus.ObjectPath('/'))
    mock.AddAccessPoint(device, 'open_weak', 'Lobby', '02:00:00:00:00:01', 2, 2412, 54000, 25, 0)
    open_ap = mock.AddAccessPoint(device, 'open_strong', 'Lobby', '02:00:00:00:00:02',
                                  2, 2412, 54000, 79, 0)
    secure_ap = mock.AddAccessPoint(device, 'psk', 'Office', '02:00:00:00:00:03',
                                    2, 2412, 54000, 65, 0x100)
    # The fixture recognizes the PSK flag for profile creation; advertise CCMP
    # as well in the RSN flags used to select the WPA2 security type.
    secure_props = dbus.Interface(bus.get_object(MANAGER_INTERFACE, secure_ap),
                                  dbus.PROPERTIES_IFACE)
    secure_props.Set(MANAGER_INTERFACE + '.AccessPoint', 'RsnFlags', dbus.UInt32(0x188))
    return device_mock, device_props, open_ap, secure_ap


def exercise_network_selection(probe, manager_mock, device, access_points):
    device_mock, device_props, open_ap, secure_ap = access_points
    write(probe, 'wifi-list true')
    rows = expect_networks(probe, lambda rows: len(rows) == 2)
    open_network, protected_network = rows
    assert (open_network['name'], open_network['strength'], open_network['passwordRequired']) == (
        'Lobby', 79, False)
    assert protected_network['name'] == 'Office' and protected_network['passwordRequired']
    expect_method_calls(device_mock, 'RequestScan', 1)

    for network, ap, credential, count in [
        (open_network, open_ap, '', 1),
        (protected_network, secure_ap, 'fake-test-passphrase', 2),
    ]:
        if credential:
            write(probe, f"wifi-join {network['id']} short")
            probe.expect('join=refused')
        write(probe, f"wifi-join {network['id']} {credential}")
        probe.expect('join=ok')
        call = expect_method_calls(manager_mock, 'AddAndActivateConnection', count)[-1][1]
        assert list(call[1:]) == [device, ap]
        assert bytes(call[0]['802-11-wireless']['ssid']) == network['name'].encode()
        security = call[0].get('802-11-wireless-security')
        if credential:
            assert security['key-mgmt'] == 'wpa-psk' and security['psk'] == credential
        else:
            assert security is None
        device_props.Set(WIRELESS_INTERFACE, 'ActiveAccessPoint', dbus.ObjectPath(ap))
        expect_networks(probe, lambda rows: rows and rows[0]['id'] == network['id']
                        and rows[0]['connected'])
        probe.expect('wifi-joining=false')

    write(probe, f"wifi-join {open_network['id']}")
    probe.expect('join=ok')
    call = expect_method_calls(manager_mock, 'ActivateConnection', 1)[-1][1]
    assert list(call) == ['/org/freedesktop/NetworkManager/Settings/open_strong', device, open_ap]
    device_props.Set(WIRELESS_INTERFACE, 'ActiveAccessPoint', dbus.ObjectPath(open_ap))
    expect_networks(probe, lambda rows: rows and rows[0]['id'] == open_network['id']
                    and rows[0]['connected'])
    probe.expect('wifi-joining=false')
    probe.request('network.enabled', False)
    expect_networks(probe, lambda rows: rows == [])
    write(probe, f"wifi-join {open_network['id']}")
    probe.expect('join=refused')
    probe.request('network.enabled', True)
    expect_networks(probe, lambda rows: len(rows) == 2)
    write(probe, 'wifi-list false')
    expect_networks(probe, lambda rows: rows == [])
    write(probe, f"wifi-join {open_network['id']}")
    probe.expect('join=refused')


def main():
    liveprobe.start_bus()
    nm_process, nm = liveprobe.spawn('networkmanager')
    probe = None
    try:
        mock = dbus.Interface(nm, dbusmock.MOCK_IFACE)
        mock.AddEthernetDevice('mock_eth0', 'eth0', DEVICE_ACTIVATED)
        mock.SetGlobalConnectionState(STATE_CONNECTED_GLOBAL)
        mock.SetConnectivity(CONNECTIVITY_FULL)
        manager = dbusmock.DBusTestCase.get_dbus(True).get_object(
            MANAGER_INTERFACE, '/org/freedesktop/NetworkManager')
        properties = dbus.Interface(manager, dbus.PROPERTIES_IFACE)
        manager_mock = dbus.Interface(manager, dbusmock.MOCK_IFACE)
        probe = liveprobe.Probe(sys.argv[1], 'network')
        probe.expect_fields(wifi=False, enabled=False, connected=True, internet=True, wifiSsid='')
        probe.request('network.enabled', False, accepted=False)
        assert properties.Get(MANAGER_INTERFACE, 'NetworkingEnabled')

        device = mock.AddWiFiDevice('mock_wifi0', 'wlan0', DEVICE_ACTIVATED)
        probe.expect_fields(wifi=True, enabled=True, connected=True, internet=True)
        probe.request('network.enabled', False)
        probe.expect_fields(wifi=True, enabled=False, connected=True)
        assert properties.Get(MANAGER_INTERFACE, 'NetworkingEnabled')
        probe.request('network.enabled', True)
        probe.expect_fields(wifi=True, enabled=True)

        # Finish building the AP fixtures before NetworkManagerQt can cache them.
        # The first probe already exercised radio discovery and toggling.
        probe.close()
        probe = None
        access_points = prepare_access_points(mock, device)
        probe = liveprobe.Probe(sys.argv[1], 'network')
        probe.expect_fields(wifi=True, enabled=True, connected=True, internet=True)
        exercise_network_selection(probe, manager_mock, device, access_points)

        manager_mock.UpdateProperties(MANAGER_INTERFACE, {'WirelessHardwareEnabled': dbus.Boolean(False)})
        probe.expect_fields(wifi=False, enabled=False, connected=True)
        probe.request('network.enabled', True, accepted=False)
        manager_mock.UpdateProperties(MANAGER_INTERFACE, {'WirelessHardwareEnabled': dbus.Boolean(True)})
        probe.expect_fields(wifi=True, enabled=True)
        manager_mock.AddMethod(MANAGER_INTERFACE, 'GetPermissions', '', 'a{ss}',
                               f'ret = {{ {WIFI_PERMISSION!r}: "no" }}')
        manager_mock.EmitSignal(MANAGER_INTERFACE, 'CheckPermissions', '', [])
        probe.expect_fields(wifi=False, enabled=True, connected=True)
        probe.request('network.enabled', False, accepted=False)
        assert properties.Get(MANAGER_INTERFACE, 'WirelessEnabled')

        mock.SetGlobalConnectionState(STATE_DISCONNECTED)
        mock.SetConnectivity(CONNECTIVITY_NONE)
        probe.expect_fields(wifi=False, connected=False, internet=False)
    finally:
        if probe:
            probe.close()
        nm_process.terminate()
        nm_process.wait(timeout=10)
        liveprobe.stop_bus()
    print('NetworkManager live source followed state and the Wi-Fi switch')


if __name__ == '__main__':
    main()
