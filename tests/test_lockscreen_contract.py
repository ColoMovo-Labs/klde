# SPDX-License-Identifier: GPL-3.0-or-later
"""Source/provenance contract; real greeter loading is a separate cloud gate."""
import hashlib
import json
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]
PACKAGE = ROOT / 'packaging/lockscreen/org.owode.shell'


class LockerContract(unittest.TestCase):
    def test_upstream_authentication_provenance(self):
        manifest = json.loads((PACKAGE.parent / 'upstream.json').read_text())
        self.assertEqual(manifest['license'], 'GPL-2.0-or-later')
        self.assertEqual(manifest['commit'], '057b3774d9ad322cfccc2683ea057aed87e0f878')
        for name, expected in manifest['files_sha256'].items():
            content = (PACKAGE / 'contents/lockscreen' / name).read_bytes()
            self.assertEqual(hashlib.sha256(content).hexdigest(), expected)
            self.assertIn(b'SPDX-' b'License-Identifier: GPL-2.0-or-later', content)

    def test_secret_reply_is_deferred_until_the_worker_is_ready(self):
        greeter = (PACKAGE / 'contents/lockscreen/Greeter.qml').read_text()
        self.assertIn('Qt.callLater(function()', greeter)
        self.assertIn('authenticator.promptForSecret.length > 0', greeter)
        self.assertIn('authenticator.respond(password.text)', greeter)
        self.assertIn('Modified 2026-11-01', greeter)

    def test_capsule_and_fallback_share_the_plasma_password_field(self):
        locker = PACKAGE / 'contents/lockscreen'
        greeter = (locker / 'Greeter.qml').read_text()
        self.assertEqual(greeter.count('PlasmaExtras.PasswordField {'), 1)
        self.assertNotRegex(greeter, r'\bTextField\s*\{')
        self.assertIn('property bool capsuleAppearance: false', greeter)
        self.assertIn('capsuleAppearance: true', (locker / 'OwoLockScreen.qml').read_text())
        self.assertNotIn('capsuleAppearance:', (locker / 'KdeLockScreen.qml').read_text())

    def test_package_uses_supported_shell_api_without_the_missing_session_plugin(self):
        metadata = json.loads((PACKAGE / 'metadata.json').read_text())
        self.assertEqual(metadata['KPlugin']['Id'], 'org.owode.shell')
        self.assertEqual(metadata['KPackageStructure'], 'Plasma/Shell')
        self.assertEqual(metadata['X-Plasma-APIVersion'], '2')
        wrapper = (PACKAGE / 'contents/lockscreen/LockScreen.qml').read_text()
        wrapper = re.sub(r'//[^\n]*', '', wrapper)
        self.assertNotIn('org.kde.plasma.private.sessions', wrapper)
        self.assertNotIn('Qt.quit(', wrapper)
        self.assertNotIn('authenticator.', wrapper)
        self.assertIn('Loader {', wrapper)
        self.assertIn('Loader.Error', wrapper)
        self.assertIn('source = "KdeLockScreen.qml"', wrapper)
        for name in ('OwoLockScreen.qml', 'KdeLockScreen.qml'):
            appearance = (PACKAGE / 'contents/lockscreen' / name).read_text()
            appearance = re.sub(r'//[^\n]*', '', appearance)
            self.assertIn('Greeter {', appearance)
            self.assertNotIn('authenticator.', appearance)
            self.assertNotIn('Qt.quit(', appearance)
        self.assertTrue((ROOT / 'LICENSES/GPL-2.0-or-later.txt').is_file())

    def test_theme_choice_is_scoped_to_the_session_launcher(self):
        starter = (ROOT / 'packaging/session/start-owode').read_text()
        self.assertIn('export PLASMA_DEFAULT_SHELL=org.owode.shell', starter)
        self.assertNotIn('kwriteconfig', starter)
        self.assertNotIn('RequirePassword=false', starter)

    def test_fedora_vendor_pam_uses_the_system_password_stack(self):
        policy = (ROOT / 'packaging/session/pam/kde').read_text()
        self.assertIn('auth       substack     password-auth', policy)
        self.assertIn('account    include      password-auth', policy)
        self.assertNotIn('pam_permit.so', policy)
        for service in ('kde-fingerprint', 'kde-smartcard'):
            optional = (ROOT / 'packaging/session/pam' / service).read_text()
            self.assertIn('auth       requisite    pam_deny.so', optional)
        spec = (ROOT / 'packaging/session/owode-session.spec.in').read_text()
        self.assertIn('%{_prefix}/lib/pam.d/kde', spec)
        self.assertNotIn('%{_sysconfdir}/pam.d/kde', spec)


if __name__ == '__main__':
    unittest.main()
