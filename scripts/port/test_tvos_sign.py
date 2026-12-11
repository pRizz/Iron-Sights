"""Tests for tvos_sign.py and the signed device app (TV-004 Task 1)."""
import datetime
import hashlib
import importlib.util
from pathlib import Path
import plistlib
import subprocess
import tempfile
import unittest
from unittest import mock

HERE = Path(__file__).resolve().parent


def load(name):
    """The module NAME beside this file."""
    spec = importlib.util.spec_from_file_location(name, HERE / f"{name}.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


tvos_build_tests = load("test_tvos_build")
tvos_build = tvos_build_tests.tvos_build
tvos_sign = tvos_build.tvos_sign
write_tree, write_app, fake_steps = tvos_build_tests.write_tree, tvos_build_tests.write_app, tvos_build_tests.fake_steps


TEAM = "TEAM123456"
DEVICE = "00008110-0019259021D9A01E"
BUNDLE = "io.github.prizz.iron-sights"
CERT = b"the signing certificate, DER"
IDENTITY = hashlib.sha1(CERT).hexdigest().upper()


def tv_profile(**changes):
    """A tvOS development profile as `security cms -D` gives it, with CHANGES."""
    profile = {"Name": "iOS Team Provisioning Profile: " + BUNDLE, "Platform": ["tvOS"],
               "TeamIdentifier": [TEAM], "ProvisionedDevices": [DEVICE], "DeveloperCertificates": [CERT],
               "ExpirationDate": datetime.datetime(2027, 12, 9),
               "Entitlements": {"application-identifier": f"{TEAM}.{BUNDLE}",
                                "com.apple.developer.team-identifier": TEAM, "get-task-allow": True,
                                "keychain-access-groups": [f"{TEAM}.*"]}}
    profile.update(changes)
    return profile


NOW = datetime.datetime(2026, 12, 9)


class Profiles(unittest.TestCase):
    def test_choose_profile_picks_tvos_profile_listing_device(self):
        # Arrange
        ios = tv_profile(Name="iOS", Platform=["iOS", "xrOS"])
        tv = tv_profile()
        # Act
        chosen = tvos_sign.choose_profile([ios, tv], BUNDLE, TEAM, IDENTITY, DEVICE, NOW)
        # Assert
        self.assertIs(chosen, tv)

    def test_choose_profile_refuses_expired(self):
        # Arrange
        old = tv_profile(ExpirationDate=datetime.datetime(2026, 1, 1))
        # Act / Assert
        with self.assertRaisesRegex(ValueError, "expired"):
            tvos_sign.choose_profile([old], BUNDLE, TEAM, IDENTITY, DEVICE, NOW)

    def test_choose_profile_refuses_other_platform(self):
        # Arrange
        ios = tv_profile(Platform=["iOS"])
        # Act / Assert
        with self.assertRaisesRegex(ValueError, "tvOS"):
            tvos_sign.choose_profile([ios], BUNDLE, TEAM, IDENTITY, DEVICE, NOW)

    def test_choose_profile_refuses_device_missing(self):
        # Arrange
        other = tv_profile(ProvisionedDevices=["another-device"])
        # Act / Assert
        with self.assertRaisesRegex(ValueError, DEVICE):
            tvos_sign.choose_profile([other], BUNDLE, TEAM, IDENTITY, DEVICE, NOW)

    def test_choose_profile_refuses_other_app(self):
        # Arrange
        other = tv_profile(Entitlements={"application-identifier": f"{TEAM}.org.example.other"})
        # Act / Assert
        with self.assertRaisesRegex(ValueError, "org.example.other"):
            tvos_sign.choose_profile([other], BUNDLE, TEAM, IDENTITY, DEVICE, NOW)

    def test_choose_profile_refuses_a_profile_for_another_certificate(self):
        # Arrange
        other = tv_profile(DeveloperCertificates=[b"another member's certificate"])
        # Act / Assert
        with self.assertRaisesRegex(ValueError, "not for the signing certificate"):
            tvos_sign.choose_profile([other], BUNDLE, TEAM, IDENTITY, DEVICE, NOW)

    def test_choose_profile_accepts_wildcard(self):
        # Arrange
        wild = tv_profile(Entitlements={"application-identifier": f"{TEAM}.*"})
        # Act / Assert
        self.assertIs(tvos_sign.choose_profile([wild], BUNDLE, TEAM, IDENTITY, DEVICE, NOW), wild)

    def test_choose_profile_prefers_the_exact_app_over_a_wildcard(self):
        # Arrange
        wild = tv_profile(Entitlements={"application-identifier": f"{TEAM}.*"},
                          ExpirationDate=datetime.datetime(2027, 12, 31))
        exact = tv_profile()
        # Act / Assert
        self.assertIs(tvos_sign.choose_profile([wild, exact], BUNDLE, TEAM, IDENTITY, DEVICE, NOW), exact)

    def test_choose_profile_without_a_device_skips_the_device_list(self):
        # Arrange
        other = tv_profile(ProvisionedDevices=["another-device"])
        # Act / Assert
        self.assertIs(tvos_sign.choose_profile([other], BUNDLE, TEAM, IDENTITY, None, NOW), other)

    def test_entitlements_from_profile(self):
        # Arrange
        profile = tv_profile()
        # Act
        granted = tvos_sign.entitlements(profile, BUNDLE)
        # Assert
        self.assertEqual(granted, profile["Entitlements"])

    def test_entitlements_name_the_app_under_a_wildcard(self):
        # Arrange
        wild = tv_profile(Entitlements={"application-identifier": f"{TEAM}.*", "get-task-allow": True})
        # Act / Assert
        self.assertEqual(tvos_sign.entitlements(wild, BUNDLE)["application-identifier"], f"{TEAM}.{BUNDLE}")

    def test_check_id_appends_suffix(self):
        # Act / Assert
        self.assertEqual(tvos_sign.check_id(BUNDLE), "io.github.prizz.iron-sights.check")

    def test_team_is_the_certificates_organizational_unit(self):
        # Arrange
        subject = "subject=UID=ABCDE12345, CN=Apple Development: A Builder (ZZZZZZZZZZ), OU=TEAM123456, O=A Builder, C=US"
        # Act / Assert
        self.assertEqual(tvos_sign.team_of(subject), TEAM)

    def test_device_identity_needs_exactly_one(self):
        # Arrange
        listing = ('  1) DC1949407BEC7D0839A959ECC81D470906A8D8DF "Apple Development: A (X)"\n'
                   '  2) 653FB3DE0000000000000000000000000000000 "Developer ID Application: A (T)"\n'
                   '     2 valid identities found\n')
        # Act / Assert
        self.assertEqual(tvos_sign.pick_identity(listing), "DC1949407BEC7D0839A959ECC81D470906A8D8DF")
        with self.assertRaisesRegex(ValueError, "0 Apple Development"):
            tvos_sign.pick_identity("     0 valid identities found\n")


class DeviceSigning(unittest.TestCase):
    def test_staged_copy_is_signed_with_its_profile(self):
        # Arrange
        commands = []
        with tempfile.TemporaryDirectory() as folder:
            app, rom, base = write_app(folder), Path(folder) / "rom.z64", Path(folder) / "stage"
            (app / "embedded.mobileprovision").write_bytes(b"profile")
            rom.write_bytes(b"rom")
            with mock.patch.object(tvos_sign, "run", lambda *a: commands.append([str(x) for x in a])), \
                 mock.patch.object(tvos_sign, "device_identity", return_value="ABC123"), \
                 mock.patch.object(tvos_sign, "read_profile", return_value=tv_profile()):
                # Act
                with tvos_build.stage(app, rom, base) as copy:
                    staged = copy
            # Assert
            self.assertEqual(commands[-1][:4] + commands[-1][-1:],
                             ["codesign", "--force", "--sign", "ABC123", str(staged)])

    def test_staged_copy_removed_when_signing_fails(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            app, rom, base = write_app(folder), Path(folder) / "rom.z64", Path(folder) / "stage"
            (app / "embedded.mobileprovision").write_bytes(b"profile")
            rom.write_bytes(b"rom")
            failure = subprocess.CalledProcessError(1, "codesign")
            with mock.patch.object(tvos_sign, "run", side_effect=failure), \
                 mock.patch.object(tvos_sign, "device_identity", return_value="ABC123"), \
                 mock.patch.object(tvos_sign, "read_profile", return_value=tv_profile()):
                # Act
                with self.assertRaises(subprocess.CalledProcessError):
                    with tvos_build.stage(app, rom, base):
                        pass
            # Assert
            self.assertEqual(list(base.iterdir()), [])


class DeviceApp(unittest.TestCase):
    def test_app_signs_device_bundle(self):
        # Arrange
        calls, commands = [], []
        steps = fake_steps(calls)

        def record(*args):
            commands.append([str(arg) for arg in args])
            steps(*args)
        with tempfile.TemporaryDirectory() as folder:
            profile = Path(folder) / "tv.mobileprovision"
            profile.write_bytes(b"profile")
            with mock.patch.object(tvos_build, "run", record), \
                 mock.patch.object(tvos_sign, "run", record), \
                 mock.patch.object(tvos_sign, "device_identity", return_value="ABC123"), \
                 mock.patch.object(tvos_sign, "find_profile", return_value=profile), \
                 mock.patch.object(tvos_sign, "read_profile", return_value=tv_profile()):
                # Act
                app = tvos_build.app(write_tree(folder), "appletvos", None, Path(folder) / "app")
            # Assert
            signing = commands[-1]
            self.assertEqual((signing[:4], signing[5:], (app / "embedded.mobileprovision").read_bytes()),
                             (["codesign", "--force", "--sign", "ABC123"], [
                                 signing[5], "--timestamp=none", str(app)], b"profile"))
            self.assertEqual(signing[4], "--entitlements")

    def test_check_app_takes_the_check_identifier(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            profile = Path(folder) / "tv.mobileprovision"
            profile.write_bytes(b"profile")
            with mock.patch.object(tvos_build, "run", fake_steps([])), \
                 mock.patch.object(tvos_sign, "run"), \
                 mock.patch.object(tvos_sign, "device_identity", return_value="ABC123"), \
                 mock.patch.object(tvos_sign, "find_profile", return_value=profile), \
                 mock.patch.object(tvos_sign, "read_profile", return_value=tv_profile()):
                # Act
                app = tvos_build.app(write_tree(folder), "appletvos", None, Path(folder) / "app", check=True)
            # Assert
            info = plistlib.loads((app / "Info.plist").read_bytes())
            self.assertEqual(info["CFBundleIdentifier"], "io.github.prizz.iron-sights.check")


if __name__ == "__main__":
    unittest.main()
