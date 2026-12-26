"""Tests for the macOS packager's lists, Info.plist, refusals and checks (MAC-004 Task 4).

They read the tools' text from samples, so they run on Linux too, where CI's tests job runs them.
"""
import argparse
import contextlib
import io
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import package_macos  # noqa: E402  (beside this file)
import package_macos_checks as checks  # noqa: E402

BUILD_INFO = {"build_number": 859, "architecture": "aarch64"}
GAME_LINKS = """IronSights:
\t@executable_path/../Frameworks/libSDL2-2.0.0.dylib (compatibility version 3201.0.0, current version 3201.10.0)
\t/System/Library/Frameworks/OpenGL.framework/Versions/A/OpenGL (compatibility version 1.0.0, current version 1.0.0)
\t/usr/lib/libc++.1.dylib (compatibility version 1.0.0, current version 2000.67.0)
\t/usr/lib/libSystem.B.dylib (compatibility version 1.0.0, current version 1356.0.0)
"""
LIBRARY_LINKS = """libSDL2-2.0.0.dylib:
\t@executable_path/../Frameworks/libSDL2-2.0.0.dylib (compatibility version 3201.0.0, current version 3201.10.0)
\t/usr/lib/libobjc.A.dylib (compatibility version 1.0.0, current version 228.0.0)
"""
LOAD_COMMANDS = """Load command 9
      cmd LC_BUILD_VERSION
  cmdsize 32
 platform 1
    minos 26.0
      sdk 27.2
"""
SIGNED = "Executable=/x/Iron Sights.app/Contents/MacOS/IronSights\nIdentifier=io.github.prizz.iron-sights\nSignature=adhoc\n"


class Identifier(unittest.TestCase):
    def test_the_bundle_identifier_is_a_reverse_domain_name(self):
        # Act and assert
        self.assertTrue(checks.valid_identifier(checks.IDENTIFIER))

    def test_an_identifier_with_a_space_an_underscore_or_no_period_is_refused(self):
        # Act and assert
        for identifier in ("io.github.iron sights", "io.github.iron_sights", "ironsights", ".io.x", "io..x"):
            self.assertFalse(checks.valid_identifier(identifier), identifier)

    def test_info_plist_refuses_a_bad_identifier(self):
        # Act and assert
        with self.assertRaises(ValueError):
            checks.info_plist(BUILD_INFO, "26.0", "iron_sights")


class InfoPlist(unittest.TestCase):
    def test_the_version_is_the_build_number(self):
        # Act
        plist = checks.info_plist(BUILD_INFO, "26.0")

        # Assert
        self.assertEqual((plist["CFBundleShortVersionString"], plist["CFBundleVersion"]), ("859", "859"))

    def test_the_minimum_macos_is_the_deployment_target(self):
        # Act and assert
        self.assertEqual(checks.info_plist(BUILD_INFO, "26.0")["LSMinimumSystemVersion"], "26.0")

    def test_the_app_names_itself_and_its_icon(self):
        # Act
        plist = checks.info_plist(BUILD_INFO, "26.0")

        # Assert
        self.assertEqual([plist[key] for key in ("CFBundleIdentifier", "CFBundleExecutable", "CFBundleName",
                                                 "CFBundleDisplayName", "CFBundleIconFile", "CFBundlePackageType")],
                         ["io.github.prizz.iron-sights", "IronSights", "Iron Sights", "Iron Sights", "IronSights",
                          "APPL"])

    def test_the_app_belongs_in_the_dock(self):
        # Act and assert
        self.assertNotIn("LSUIElement", checks.info_plist(BUILD_INFO, "26.0"))

    def test_the_three_folders_have_one_reason(self):
        # Act
        plist = checks.info_plist(BUILD_INFO, "26.0")

        # Assert
        reasons = {plist[f"NS{name}FolderUsageDescription"] for name in ("Desktop", "Documents", "Downloads")}
        self.assertEqual(reasons, {checks.USAGE})


class BundleSources(unittest.TestCase):
    def test_the_bundle_holds_exactly_the_tables_files(self):
        # Act
        sources = checks.bundle_sources(Path("/tree"))

        # Assert
        self.assertEqual(sorted(sources), sorted([
            "Info.plist", "MacOS/IronSights", "Frameworks/libSDL2-2.0.0.dylib", "Resources/IronSights.icns",
            "Resources/gamecontrollerdb.txt", "Resources/gamecontrollerdefault.txt",
            "Resources/midas_ini_help.txt", "Resources/Data/shaders_base.txt", "Resources/LICENSE.txt",
            "Resources/SDL2-LICENSE.txt", "Resources/Save-Transfer-LICENSE.txt",
            "Resources/Open-Assets-LICENSE.txt", "Resources/rcheevos-LICENSE.txt",
            "Resources/build-info.json", "Resources/build-inputs.json", "Resources/package.txt",
            "Frameworks/libsentry.dylib", "MacOS/sentry-crash", "Resources/Sentry-LICENSE.txt",
            "Resources/sentry-build.json", "_CodeSignature/CodeResources"]))

    def test_every_repository_file_it_copies_exists(self):
        # Act
        missing = [path for path in checks.bundle_sources(Path("/tree")).values()
                   if path is not None and not str(path).startswith("/tree") and not path.is_file()]

        # Assert
        self.assertEqual(missing, [])

    def test_the_defaults_are_the_platform_checks_list(self):
        # Arrange
        import macos_platform_cases

        # Act and assert
        self.assertEqual(checks.DEFAULT_FILES, macos_platform_cases.DEFAULT_FILES)


class FileList(unittest.TestCase):
    def test_one_extra_file_is_named(self):
        # Act
        problems = checks.file_list_problems({"Info.plist", "Resources/midas.ini"}, {"Info.plist"})

        # Assert
        self.assertEqual(problems, ["a file no list names: Resources/midas.ini"])

    def test_one_missing_file_is_named(self):
        # Act
        problems = checks.file_list_problems({"Info.plist"}, {"Info.plist", "MacOS/IronSights"})

        # Assert
        self.assertEqual(problems, ["a file is missing: MacOS/IronSights"])


class Links(unittest.TestCase):
    def test_the_system_and_the_bundled_library_are_allowed(self):
        # Act and assert
        self.assertEqual(checks.link_problems("MacOS/IronSights", GAME_LINKS), [])

    def test_the_library_may_name_itself(self):
        # Act and assert
        self.assertEqual(checks.link_problems("Frameworks/x", LIBRARY_LINKS, checks.INSTALL_NAME), [])

    def test_homebrews_sdl2_is_refused(self):
        # Arrange
        links = GAME_LINKS.replace("@executable_path/../Frameworks", "/opt/homebrew/opt/sdl2/lib")

        # Act
        problems = checks.link_problems("MacOS/IronSights", links)

        # Assert
        self.assertEqual(problems, ["MacOS/IronSights links /opt/homebrew/opt/sdl2/lib/libSDL2-2.0.0.dylib"])


class Reporter(unittest.TestCase):
    """The crash reporter in the bundle (MAC-005 Task 3)."""

    def test_the_sdk_may_not_link_sdl2(self):
        # Arrange
        links = ("libsentry.dylib:\n\t@executable_path/../Frameworks/libsentry.dylib (compatibility version 0.0.0)\n"
                 "\t@executable_path/../Frameworks/libSDL2-2.0.0.dylib (compatibility version 1.0.0)\n")
        # Act
        problems = checks.link_problems("Frameworks/libsentry.dylib", links, checks.SENTRY_INSTALL_NAME, allowed=())
        # Assert
        self.assertEqual(problems, ["Frameworks/libsentry.dylib links @executable_path/../Frameworks/libSDL2-2.0.0.dylib"])

    def test_an_rpath_install_name_is_named(self):
        # Arrange
        links = "libsentry.dylib:\n\t@rpath/libsentry.dylib (compatibility version 0.0.0)\n"
        # Act
        problems = checks.link_problems("Frameworks/libsentry.dylib", links, checks.SENTRY_INSTALL_NAME, allowed=())
        # Assert
        self.assertEqual(problems, ["Frameworks/libsentry.dylib links @rpath/libsentry.dylib"])

    def test_a_debug_map_is_named(self):
        # Arrange
        nm = ("0000000000000000 - 00 0000    SO /Users/me/src/\n"
              "000000006b171fa7 - 00 0001   OSO /Users/me/build/CMakeFiles/sentry.dir/src/a.c.o\n"
              "000000006b171fa8 - 00 0001   OSO /Users/me/build/CMakeFiles/sentry.dir/src/b.c.o\n")
        # Act
        problems = checks.debug_map_problems("MacOS/sentry-crash", nm)
        # Assert
        self.assertEqual(problems, ["MacOS/sentry-crash keeps a debug map of 2 object files"])

    def test_a_stripped_file_has_no_debug_map_problem(self):
        # Act / Assert
        self.assertEqual(checks.debug_map_problems("MacOS/IronSights", "0000000100000000 T _main\n"), [])

    def test_inner_code_is_signed_before_the_bundle(self):
        # Act
        order = checks.SIGNED_INNER
        # Assert
        self.assertEqual(order, ("Frameworks/libSDL2-2.0.0.dylib", "Frameworks/libsentry.dylib", "MacOS/sentry-crash"))

    def test_the_reporter_record_names_the_pinned_sdk_and_the_bundled_files(self):
        # Arrange
        record = {"sentry_version": "0.17.4", "sentry_commit": "c" * 40, "sentry_backend": "native",
                  "sentry_sha256": {"libsentry.dylib": "a" * 64, "sentry-crash": "b" * 64}}
        digests = {"libsentry.dylib": "1" * 64, "sentry-crash": "2" * 64}
        # Act
        info = checks.sentry_build_info(record, digests)
        # Assert
        self.assertEqual(info, {"sdk_version": "0.17.4", "sdk_commit": "c" * 40, "architecture": "aarch64",
                                "backend": "native", "sha256": digests})


class ReporterRecord(unittest.TestCase):
    def test_a_file_that_changed_after_the_record_is_named(self):
        # Arrange
        info = {"sha256": {"libsentry.dylib": "1" * 64, "sentry-crash": "2" * 64}}
        found = {"libsentry.dylib": "1" * 64, "sentry-crash": "3" * 64}
        # Act
        problems = checks.reporter_record_problems(info, found)
        # Assert
        self.assertEqual(problems, ["Resources/sentry-build.json does not match the bundled sentry-crash"])

    def test_matching_files_pass(self):
        # Arrange
        digests = {"libsentry.dylib": "1" * 64, "sentry-crash": "2" * 64}
        # Act / Assert
        self.assertEqual(checks.reporter_record_problems({"sha256": digests}, dict(digests)), [])


class LoadCommands(unittest.TestCase):
    def test_the_target_alone_passes(self):
        # Act and assert
        self.assertEqual(checks.load_command_problems("MacOS/IronSights", LOAD_COMMANDS, "26.0"), [])

    def test_another_minos_is_named(self):
        # Act
        problems = checks.load_command_problems("MacOS/IronSights", LOAD_COMMANDS.replace("26.0", "27.2"), "26.0")

        # Assert
        self.assertEqual(problems, ["MacOS/IronSights is built for ['27.2'], not 26.0"])

    def test_an_rpath_is_named(self):
        # Act
        problems = checks.load_command_problems("x", LOAD_COMMANDS + "      cmd LC_RPATH\n", "26.0")

        # Assert
        self.assertEqual(problems, ["x has an LC_RPATH"])


class Signature(unittest.TestCase):
    def test_an_ad_hoc_signature_for_the_identifier_passes(self):
        # Act and assert
        self.assertEqual(checks.signature_problems(SIGNED), [])

    def test_another_signature_is_named(self):
        # Act
        problems = checks.signature_problems(SIGNED.replace("Signature=adhoc", "Authority=Developer ID")
                                             .replace("iron-sights", "other"))

        # Assert
        self.assertEqual(problems, ["the signature is not ad hoc", "the signature is not for io.github.prizz.iron-sights"])


TEAM_SIGNED = """Executable=/x/Iron Sights.app/Contents/MacOS/IronSights
Identifier=io.github.prizz.iron-sights
Format=app bundle with Mach-O thin (arm64)
CodeDirectory v=20500 size=1358 flags=0x10000(runtime) hashes=37+2 location=embedded
Signature size=9100
Timestamp=Dec 7, 2026 at 5:54:18 PM
Info.plist entries=14
TeamIdentifier=2QYZ88DN8A
Runtime Version=27.2.0
"""
IDENTITIES = """  1) DC1949407BEC7D0839A959ECC81D470906A8D8DF "Apple Development: Example Person (MS7EC4PWRX)"
  2) 0123456789ABCDEF0123456789ABCDEF01234567 "Developer ID Application: Example Person (2QYZ88DN8A)"
     2 valid identities found
"""
DEVELOPER_ID = package_macos.Identity("0123456789ABCDEF0123456789ABCDEF01234567", "developer-id")


class TeamSignature(unittest.TestCase):
    def test_the_form_of_an_ad_hoc_signature_is_adhoc(self):
        # Act and assert
        self.assertEqual(checks.signature_form(SIGNED), "adhoc")

    def test_the_form_of_a_team_signature_is_its_team(self):
        # Act and assert
        self.assertEqual(checks.signature_form(TEAM_SIGNED), "2QYZ88DN8A")

    def test_an_unsigned_file_has_no_form(self):
        # Act and assert
        self.assertIsNone(checks.signature_form("x: code object is not signed at all\n"))

    def test_a_team_signature_with_the_runtime_and_a_timestamp_passes(self):
        # Act and assert
        self.assertEqual(checks.signature_problems(TEAM_SIGNED, checks.IDENTIFIER, "2QYZ88DN8A"), [])

    def test_another_team_is_named(self):
        # Act
        problems = checks.signature_problems(TEAM_SIGNED, checks.IDENTIFIER, "ZZZZZZZZZZ")
        # Assert
        self.assertEqual(problems, ["the signature is not by team ZZZZZZZZZZ"])

    def test_a_team_signature_without_the_runtime_is_named(self):
        # Arrange
        display = TEAM_SIGNED.replace("flags=0x10000(runtime)", "flags=0x0(none)")
        # Act
        problems = checks.signature_problems(display, checks.IDENTIFIER, "2QYZ88DN8A")
        # Assert
        self.assertEqual(problems, ["the signature has no hardened runtime"])

    def test_a_team_signature_without_a_secure_timestamp_is_named(self):
        # Arrange
        display = TEAM_SIGNED.replace("Timestamp=", "Signed Time=")
        # Act
        problems = checks.signature_problems(display, checks.IDENTIFIER, "2QYZ88DN8A")
        # Assert
        self.assertEqual(problems, ["the signature has no secure timestamp"])

    def test_an_image_needs_no_runtime(self):
        # Arrange
        display = TEAM_SIGNED.replace("flags=0x10000(runtime)", "flags=0x0(none)")
        # Act
        problems = checks.signature_problems(display, None, "2QYZ88DN8A", runtime=False)
        # Assert
        self.assertEqual(problems, [])

    def test_an_ad_hoc_inner_file_in_a_team_bundle_is_named(self):
        # Act
        problems = checks.signature_problems(SIGNED, None, "2QYZ88DN8A")
        # Assert
        self.assertIn("the signature is not by team 2QYZ88DN8A", problems)


class Identities(unittest.TestCase):
    def test_a_developer_id_is_found_by_its_sha1(self):
        # Act
        identity = package_macos.resolve_identity("0123456789abcdef0123456789abcdef01234567", IDENTITIES, False)
        # Assert
        self.assertEqual(identity, DEVELOPER_ID)

    def test_a_developer_id_is_found_by_its_name(self):
        # Act
        identity = package_macos.resolve_identity("Developer ID Application", IDENTITIES, False)
        # Assert
        self.assertEqual(identity, DEVELOPER_ID)

    def test_a_development_certificate_is_refused_without_development(self):
        # Act and assert
        with self.assertRaisesRegex(ValueError, "not a Developer ID Application"):
            package_macos.resolve_identity("Apple Development", IDENTITIES, False)

    def test_a_development_certificate_is_taken_with_development(self):
        # Act
        identity = package_macos.resolve_identity("Apple Development", IDENTITIES, True)
        # Assert
        self.assertEqual(identity, package_macos.Identity("DC1949407BEC7D0839A959ECC81D470906A8D8DF", "development"))

    def test_an_identity_matching_none_is_refused(self):
        # Act and assert
        with self.assertRaisesRegex(ValueError, "no signing identity"):
            package_macos.resolve_identity("Nobody", IDENTITIES, False)

    def test_one_certificate_listed_twice_is_one_identity(self):
        # Arrange
        listing = IDENTITIES.replace("     2 valid", "  3) 0123456789ABCDEF0123456789ABCDEF01234567 "
                                     '"Developer ID Application: Example Person (2QYZ88DN8A)"\n     3 valid')
        # Act
        identity = package_macos.resolve_identity("Developer ID Application", listing, False)
        # Assert
        self.assertEqual(identity, DEVELOPER_ID)

    def test_an_identity_matching_several_is_refused(self):
        # Act and assert
        with self.assertRaisesRegex(ValueError, "several"):
            package_macos.resolve_identity("Example Person", IDENTITIES, True)


class SigningCommands(unittest.TestCase):
    def test_without_an_identity_the_signature_is_ad_hoc_as_before(self):
        # Act
        arguments = [str(a) for a in package_macos.codesign_args(Path("/a/x"), None)]
        # Assert
        self.assertEqual(arguments, ["codesign", "--force", "--sign", "-", "--timestamp=none", "/a/x"])

    def test_with_an_identity_the_signature_has_the_runtime_and_a_timestamp(self):
        # Act
        arguments = [str(a) for a in package_macos.codesign_args(Path("/a/x"), DEVELOPER_ID, checks.IDENTIFIER)]
        # Assert
        self.assertEqual(arguments, ["codesign", "--force", "--sign", DEVELOPER_ID.sha1, "--options", "runtime",
                                     "--timestamp", "--identifier", checks.IDENTIFIER, "/a/x"])

    def test_no_entitlements_are_given(self):
        # Act
        arguments = [str(a) for a in package_macos.codesign_args(Path("/a/x"), DEVELOPER_ID)]
        # Assert
        self.assertFalse([a for a in arguments if "entitlements" in a])

    def test_the_image_is_signed_with_a_timestamp_and_no_runtime(self):
        # Act
        arguments = [str(a) for a in package_macos.image_codesign_args(Path("/out/x.dmg"), DEVELOPER_ID)]
        # Assert
        self.assertEqual(arguments, ["codesign", "--force", "--sign", DEVELOPER_ID.sha1, "--timestamp", "/out/x.dmg"])

    def test_the_record_names_the_kind_team_and_certificate_only(self):
        # Act
        record = package_macos.signature_record(DEVELOPER_ID, "2QYZ88DN8A")
        # Assert
        self.assertEqual(record, {"signature": "developer-id", "team_id": "2QYZ88DN8A",
                                  "certificate_sha1": DEVELOPER_ID.sha1})

    def test_an_ad_hoc_record_is_as_before(self):
        # Act and assert
        self.assertEqual(package_macos.signature_record(None, None), {"signature": "adhoc"})


class PlistDifferences(unittest.TestCase):
    def test_a_changed_and_an_added_key_are_named(self):
        # Arrange
        expected = checks.info_plist(BUILD_INFO, "26.0")
        found = dict(expected, CFBundleVersion="1", LSUIElement=True)

        # Act
        problems = checks.plist_problems(found, expected)

        # Assert
        self.assertEqual(problems, ["Info.plist CFBundleVersion: '1', expected '859'",
                                    "Info.plist LSUIElement: True, expected None"])


class Refusals(unittest.TestCase):
    def refusal(self, cache: str) -> str:
        with tempfile.TemporaryDirectory() as folder:
            (Path(folder) / "CMakeCache.txt").write_text(cache)
            with self.assertRaises(ValueError) as caught:
                package_macos.refuse_unshippable_tree(Path(folder), "26.0")
        return str(caught.exception)

    def test_test_builds_are_refused_by_their_cache(self):
        # Arrange
        caches = {"GE_COMPARE:BOOL=ON\nGE_VIDEO:BOOL=ON\n": "comparison build",
                  "GE_POSE_LAB:BOOL=ON\nGE_VIDEO:BOOL=ON\n": "Pose Lab build",
                  "GE_RUMBLE_LAB:BOOL=ON\nGE_VIDEO:BOOL=ON\n": "Rumble Lab build",
                  "GE_SANITIZE:BOOL=ON\nGE_VIDEO:BOOL=ON\n": "sanitizer build",
                  "GE_LP64_ORACLE:BOOL=ON\nGE_VIDEO:BOOL=ON\n": "oracle build",
                  "GE_HEADLESS:BOOL=ON\n": "headless build",
                  "GE_ROMDATA_FALLBACK:BOOL=ON\nGE_VIDEO:BOOL=ON\n": "compiled-in asset copies",
                  "GE_VIDEO:BOOL=OFF\n": "without video"}
        for cache, kind in caches.items():
            # Act and assert
            self.assertIn(kind, self.refusal(cache))

    def test_a_retroachievements_test_or_study_build_is_refused(self):
        # Arrange (RA-MAC: a Mac tree may have the switch; one that can send its requests to a
        # stand-in server, or whose report lists what a set reads (RA-005), is never shipped)
        for option, kind in (("GE_RA_TEST", "test build"), ("GE_RA_STUDY", "study build")):
            cache = f"GE_RETROACHIEVEMENTS:BOOL=ON\n{option}:BOOL=ON\nGE_VIDEO:BOOL=ON\n"
            # Act and assert
            self.assertIn("RetroAchievements " + kind, self.refusal(cache))

    def test_the_bundle_carries_rcheevos_notice(self):
        # Act and assert (RA-005: the client library's MIT notice, whatever the tree's switch)
        notice = checks.bundle_sources(Path("/tree"))["Resources/rcheevos-LICENSE.txt"]
        self.assertIn("RetroAchievements.org", notice.read_text(encoding="utf-8"))


class Image(unittest.TestCase):
    def test_the_image_is_written_by_hdiutil_create_from_a_folder(self):
        # Act
        arguments = [str(a) for a in package_macos.hdiutil_create_args(Path("/stage"), Path("/out/x.dmg"))]

        # Assert
        self.assertEqual(arguments[:2], ["hdiutil", "create"])
        for pair in (["-srcfolder", "/stage"], ["-fs", "HFS+"], ["-format", "UDZO"],
                     ["-imagekey", "zlib-level=9"], ["-volname", "Iron Sights"]):
            index = arguments.index(pair[0])
            self.assertEqual(arguments[index:index + 2], pair)

    def test_no_tool_writes_the_image_any_other_way(self):
        # Arrange
        here = Path(package_macos.__file__).parent
        sources = [(here / name).read_text() for name in ("package_macos.py", "package_macos_checks.py")]

        # Act
        code = "".join(line for source in sources for line in source.splitlines(keepends=True)
                       if not line.lstrip().startswith(("#", '"""')) and "makehybrid: its" not in line)

        # Assert
        self.assertNotIn('"makehybrid"', code)
        self.assertNotIn('"convert"', code)

    def test_the_sums_file_is_sha256sums_text(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            image = Path(folder) / "Iron-Sights-macos-arm64.dmg"
            image.write_bytes(b"abc")

            # Act
            text = package_macos.sums_text([image])

        # Assert
        self.assertEqual(text, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad  "
                               "Iron-Sights-macos-arm64.dmg\n")

    def test_the_entries_are_read_from_a_folder(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "Iron Sights.app").mkdir()
            (root / "Applications").symlink_to("/Applications")
            (root / "START-HERE.txt").write_text("")

            # Act
            entries = checks.image_entries(root)

        # Assert
        self.assertEqual(entries, checks.IMAGE_ENTRIES)
        self.assertEqual(checks.entry_problems(entries), [])

    def test_an_extra_entry_a_missing_one_and_a_wrong_link_are_named(self):
        # Arrange
        found = {"Iron Sights.app": None, "Applications": "/Users/me/Applications", ".DS_Store": None}

        # Act
        problems = checks.entry_problems(found)

        # Assert
        self.assertEqual(problems, ["the image holds .DS_Store, which no list names",
                                    "the image has no START-HERE.txt",
                                    "Applications links /Users/me/Applications, not /Applications"])

    def test_the_note_beside_the_app_exists(self):
        # Act and assert
        self.assertTrue((checks.ROOT / checks.NOTE_SOURCE).is_file())


class PackageCheck(unittest.TestCase):
    def test_the_identifiers_traces_in_a_home_are_found(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            home = Path(folder)
            (home / "Library/Preferences").mkdir(parents=True)
            (home / "Library/Preferences/io.github.prizz.iron-sights.plist").write_text("")

            # Act
            traces = checks.home_traces(home, "com.apple.finder, io.github.prizz.iron-sights")

        # Assert
        self.assertEqual(traces, {"Library/Preferences/io.github.prizz.iron-sights.plist",
                                  "the defaults domain io.github.prizz.iron-sights"})

    def test_only_a_trace_the_check_added_is_a_problem(self):
        # Act
        problems = checks.home_problems({"a"}, {"a", "b"})

        # Assert
        self.assertEqual(problems, ["the real home gained b"])

    def test_runs_without_a_hiding_variable_are_refused(self):
        # Act
        problems = checks.hidden_problems({"SDL_VIDEODRIVER": "cocoa", "GE_WINDOW_HIDDEN": "1"})

        # Assert
        self.assertEqual(problems, ["the runs' variables lack SDL_MAC_BACKGROUND_APP"])

    def test_the_platform_cases_run_in_place_from_the_image_and_on_copies_otherwise(self):
        # Act
        in_place = [str(a) for a in checks.platform_args(Path("/i/x.app"), None, Path("/w"), True)]
        copies = [str(a) for a in checks.platform_args(Path("/c/x.app"), Path("/rom"), Path("/w"), False)]

        # Assert
        self.assertEqual(in_place[2:], ["check", "--bundle", "/i/x.app", "--in-place", "--no-rom", "--work", "/w"])
        self.assertEqual(copies[2:], ["check", "--bundle", "/c/x.app", "--rom", "/rom", "--work", "/w"])

    def test_the_missions_run_the_bundles_game_in_place_with_pictures(self):
        # Act
        arguments = [str(a) for a in checks.mission_args(Path("/i/x.app"), Path("/rom"), Path("/w"))]

        # Assert
        self.assertEqual(arguments[2:4], ["--mission-smoke", "/i/x.app/Contents/MacOS/IronSights"])
        for flag in ("--video", "--in-place"):
            self.assertIn(flag, arguments)

    def test_check_needs_a_rom_or_no_rom(self):
        # Arrange
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit) as caught:
            # Act
            package_macos.main(["check", "x.dmg", "--work", "w"])
        # Assert
        self.assertEqual(caught.exception.code, 2)


class CommandLine(unittest.TestCase):
    def test_development_without_an_identity_is_refused(self):
        # Arrange
        args = argparse.Namespace(identity=None, development=True, notarize=False)
        # Act and assert
        with self.assertRaisesRegex(ValueError, "--development needs --identity"):
            package_macos.signing_options(args)

    def test_notarizing_a_development_signature_is_refused(self):
        # Arrange
        args = argparse.Namespace(identity="Apple Development", development=True, notarize=True)
        # Act and assert
        with self.assertRaisesRegex(ValueError, "--notarize needs a Developer ID"):
            package_macos.signing_options(args)

    def test_notarizing_an_ad_hoc_package_is_refused(self):
        # Arrange
        args = argparse.Namespace(identity=None, development=False, notarize=True)
        # Act and assert
        with self.assertRaisesRegex(ValueError, "--notarize needs a Developer ID"):
            package_macos.signing_options(args)

    def test_no_signing_option_signs_ad_hoc_without_notarizing(self):
        # Arrange
        args = argparse.Namespace(identity=None, development=False, notarize=False)
        # Act and assert
        self.assertEqual(package_macos.signing_options(args), (None, None))

    def test_an_unknown_option_is_refused(self):
        # Arrange
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit) as caught:
            # Act
            package_macos.main(["--bogus"])
        # Assert
        self.assertEqual(caught.exception.code, 2)


if __name__ == "__main__":
    unittest.main()
