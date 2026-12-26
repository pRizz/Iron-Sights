"""ROM-free tests for build identity, ZIP contents and native cache validation."""
import importlib.util
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest import mock
import zipfile

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]


def module(name):
    spec=importlib.util.spec_from_file_location(name,HERE/(name+".py"))
    result=importlib.util.module_from_spec(spec);spec.loader.exec_module(result);return result


def pe_stub(machine):
    """The few header bytes package_windows.py reads to tell a PE file's machine."""
    data=bytearray(512);data[:2]=b"MZ";data[0x3C:0x40]=(0x80).to_bytes(4,"little")
    data[0x80:0x84]=b"PE\0\0";data[0x84:0x86]=machine.to_bytes(2,"little");return bytes(data)


def windows_build(build,machine=0x14C,architecture="x86"):
    """A build folder holding every file package_windows.py packs: PE stubs of MACHINE for its .exe
    and .dll files and a Sentry runtime record of ARCHITECTURE."""
    for source in packager.FILES:
        path=build/source;path.parent.mkdir(parents=True,exist_ok=True)
        path.write_bytes(pe_stub(machine) if source.endswith((".exe",".dll")) else b"test file")
    (build/"sentry-build.json").write_text(json.dumps({"architecture":architecture}))


build_info=module("build_info")
packager=module("package_windows")
linux_packager=module("package_linux")
identity=module("package_identity")
sys.path.insert(0,str(HERE))  # test_sentry_linux imports package_linux and test_sentry_windows by name
linux_smoke=module("test_sentry_linux")


class Distribution(unittest.TestCase):
    def test_identity_and_clean_ci_requirements(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder)
            def git(*args):
                return subprocess.check_output(["git","-C",str(root),*args],text=True,stderr=subprocess.DEVNULL).strip()
            git("init","--initial-branch=main")
            git("config","user.name","Distribution test");git("config","user.email","test@example.invalid")
            (root/"source.c").write_text("int main(void) {return 0;}\n")
            git("add","source.c");git("-c","core.hooksPath=/dev/null","commit","-m","fixture")
            sha=git("rev-parse","HEAD")
            env=dict(GITHUB_ACTIONS="true",GITHUB_SHA=sha,GITHUB_RUN_ID="123",GITHUB_REPOSITORY="pRizz/Iron-Sights",
                     MIDAS_RELEASE_TAG="build-12.1-"+sha[:12],MIDAS_BUILD_TIME_UTC="2026-10-23T17:00:00Z")
            info=build_info.metadata(root,env)
            self.assertTrue(info['ci']);self.assertFalse(info['dirty'])
            self.assertEqual(info['commit'],sha)
            self.assertEqual(build_info.metadata(root,dict(env,MIDAS_HOST_COMMIT="f"*40))['commit'],sha)  # Git wins
            self.assertTrue(info['workflow_url'].endswith('/actions/runs/123'))
            self.assertEqual(info['built_at'],env['MIDAS_BUILD_TIME_UTC'])
            (root/"source.c").write_text("changed\n")
            info=build_info.metadata(root,env)
            self.assertTrue(info['dirty']);self.assertFalse(info['ci']);self.assertEqual(info['workflow_url'],"")
            git("checkout","--","source.c")
            (root/"new.c").write_text("untracked source")
            self.assertTrue(build_info.metadata(root,env)['dirty'])

    def test_architecture_reaches_the_manifest_but_not_the_compiled_header(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            root=Path(folder);env={"SOURCE_DATE_EPOCH":"0"}
            outputs={arch:root/arch/"port_buildinfo.h" for arch in ("i686","x86_64")}
            # Act
            for arch,output in outputs.items():
                build_info.write(root,output,env,arch)
            # Assert
            for arch,output in outputs.items():
                self.assertEqual(json.loads((output.parent/"build-info.json").read_text())['architecture'],arch)
            self.assertEqual(outputs["i686"].read_text(),outputs["x86_64"].read_text())

    def test_host_identity_stands_in_only_where_git_cannot_read_the_checkout(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange: worktree_build.py's variables (FORK-102); no Git in the folder.
            sha="0123456789abcdef0123456789abcdef01234567"
            env={"SOURCE_DATE_EPOCH":"0","MIDAS_HOST_COMMIT":sha,"MIDAS_HOST_BRANCH":"claude/x-1",
                 "MIDAS_HOST_BUILD_NUMBER":"42","MIDAS_HOST_DIRTY":"0","GITHUB_ACTIONS":"true","GITHUB_SHA":sha}
            # Act
            info=build_info.metadata(Path(folder),env)
            # Assert
            self.assertEqual((info['commit'],info['branch'],info['build_number']),(sha,"claude/x-1",42))
            self.assertFalse(info['dirty']);self.assertFalse(info['ci']);self.assertEqual(info['builder'],"Local build")
            self.assertTrue(build_info.metadata(Path(folder),dict(env,MIDAS_HOST_DIRTY=""))['dirty'])
            self.assertEqual(build_info.metadata(Path(folder),dict(env,MIDAS_HOST_COMMIT="HEAD"))['commit'],"nogit")
            self.assertEqual(build_info.metadata(Path(folder),dict(env,MIDAS_HOST_BRANCH="a b"))['branch'],"")

    def test_metadata_without_git_and_with_fixed_epoch(self):
        with tempfile.TemporaryDirectory() as folder:
            info=build_info.metadata(Path(folder),{"SOURCE_DATE_EPOCH":"0"})
            self.assertFalse(info['ci']);self.assertEqual(info['built_at'],"1970-01-01T00:00:00Z")
            self.assertEqual(info['source_url'],"")

    def test_allowlisted_package_never_includes_player_or_rom_data(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);build=root/"build";out=root/"dist"
            (build/"generated").mkdir(parents=True)
            info=build_info.metadata(root,{"SOURCE_DATE_EPOCH":"0"})
            (build/"generated/build-info.json").write_text(json.dumps(info))
            windows_build(build)
            for source in ("Data/user.z64","Data/Saves/eeprom.bin","Data/Profiles/user.geprofile","midas.ini","previous.exe","ProjectMidas.exe"):
                path=build/source;path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(b"must not ship")
            # Third-party texture packs are external mods; a stray copy in the build never ships.
            textures=build/"Data/TexturePacks";textures.mkdir(parents=True)
            (textures/"hd.istex").write_text("must not ship")
            # So are the Enhanced fonts (FORK-052): the player downloads them on request.
            fonts=build/"Data/FontPacks/gepd";fonts.mkdir(parents=True)
            (fonts/"GOLDENEYE#CDE33EA7#4#1_rgb.png").write_text("must not ship");(fonts/"SOURCE.txt").write_text("must not ship")
            license=root/"SDL-LICENSE";license.write_text("license fixture")
            path=packager.package(build,out,sdl_license=license)
            with zipfile.ZipFile(path) as archive:
                names=archive.namelist()
                self.assertIn("SDL2.dll",names);self.assertIn("Data/README.txt",names)
                self.assertIn("IronSights.exe",names);self.assertNotIn("ProjectMidas.exe",names)
                self.assertIn("build-info.json",names);self.assertIn("SHA256SUMS.txt",names)
                self.assertNotIn("Enhanced-Fonts-LICENSE.txt",names);self.assertNotIn("Enhanced-Fonts-NOTICE.txt",names)
                self.assertIn("Save-Transfer-LICENSE.txt",names)
                self.assertIn("Open-Assets-LICENSE.txt",names)
                self.assertIn(b"Iron Sights assets contributors",archive.read("Open-Assets-LICENSE.txt"))
                self.assertIn(b"Copyright 2011-2014 Kazuho Oku",archive.read("Save-Transfer-LICENSE.txt"))
                self.assertIn(b"Copyright (C) 2017 okdshin",archive.read("Save-Transfer-LICENSE.txt"))
                # RA-005: rcheevos' MIT notice goes in every package (FORK-136)
                self.assertIn(b"MIT License",archive.read("rcheevos-LICENSE.txt"))
                self.assertIn(b"RetroAchievements.org",archive.read("rcheevos-LICENSE.txt"))
                self.assertEqual(archive.read("rcheevos-LICENSE.txt"),(ROOT/"port/third_party/rcheevos/LICENSE").read_bytes())
                self.assertFalse(any(n.startswith("Data/TexturePacks/") for n in names))
                self.assertFalse(any(n.startswith("Data/FontPacks/") for n in names))
                self.assertFalse(any(n.endswith((".z64",".bin",".geprofile")) for n in names))
                self.assertNotIn("midas.ini",names);self.assertNotIn("previous.exe",names)
            previous=path.read_bytes();packager.package(build,out,sdl_license=license)
            self.assertEqual(previous,path.read_bytes())

    def test_x64_package_has_its_own_names_beside_the_x86_ones(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);build=root/"build";out=root/"dist"
            (build/"generated").mkdir(parents=True)
            (build/"generated/build-info.json").write_text(json.dumps(build_info.metadata(root,{"SOURCE_DATE_EPOCH":"0"})))
            windows_build(build,0x8664,"x64")
            license=root/"SDL-LICENSE";license.write_text("license fixture")
            # Act
            path=packager.package(build,out,sdl_license=license,arch="x64")
            # Assert
            self.assertEqual(path.name,"Iron-Sights-windows-x64.zip")
            self.assertTrue((out/"SHA256SUMS-windows-x64.txt").is_file())
            self.assertTrue((out/"windows-x64-build-info.json").is_file())
            self.assertFalse((out/"SHA256SUMS.txt").exists())
            with zipfile.ZipFile(path) as archive:
                self.assertIn("IronSights.exe",archive.namelist());self.assertIn("SHA256SUMS.txt",archive.namelist())

    def test_a_package_refuses_another_machine_or_sentry_runtime(self):
        # Arrange: a 64-bit build packaged as x86, a 32-bit DLL in an x64 build, an x86 runtime in it
        cases=(("x86",0x8664,"x64",None,"not a x86 PE file"),
               ("x64",0x8664,"x64","sentry.dll","not a x64 PE file"),
               ("x64",0x8664,"x86",None,"x86 Sentry runtime"))
        for arch,machine,runtime,stray,message in cases:
            with self.subTest(arch=arch,stray=stray,runtime=runtime),tempfile.TemporaryDirectory() as folder:
                root=Path(folder);build=root/"build";out=root/"dist"
                windows_build(build,machine,runtime)
                if stray:
                    (build/stray).write_bytes(pe_stub(0x14C))
                license=root/"SDL-LICENSE";license.write_text("license fixture")
                # Act, Assert
                with self.assertRaisesRegex(ValueError,message):
                    packager.package(build,out,sdl_license=license,arch=arch)
                self.assertFalse(out.exists())

    def test_packagers_refuse_a_comparison_build(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);build=root/"build";out=root/"dist"
            build.mkdir()
            (build/"CMakeCache.txt").write_text("GE_COMPARE:BOOL=ON\nGE_VIDEO:BOOL=ON\n")
            license=root/"SDL-LICENSE";license.write_text("license fixture")
            # Act, Assert
            with self.assertRaisesRegex(ValueError,"comparison build"):
                packager.package(build,out,sdl_license=license)
            with self.assertRaisesRegex(ValueError,"comparison build"):
                linux_packager.package(build,out)
            self.assertFalse(out.exists())

    def test_packagers_refuse_a_pose_lab_build(self):
        # Arrange (FORK-113)
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder);build=root/"build";out=root/"dist"
            build.mkdir()
            (build/"CMakeCache.txt").write_text("GE_COMPARE:BOOL=OFF\nGE_POSE_LAB:BOOL=ON\nGE_VIDEO:BOOL=ON\n")
            license=root/"SDL-LICENSE";license.write_text("license fixture")
            # Act, Assert
            with self.assertRaisesRegex(ValueError,"Pose Lab build"):
                packager.package(build,out,sdl_license=license)
            with self.assertRaisesRegex(ValueError,"Pose Lab build"):
                linux_packager.package(build,out)
            self.assertFalse(out.exists())

    def test_packagers_refuse_a_rumble_lab_tree(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            build=Path(folder)
            (build/"CMakeCache.txt").write_text("GE_COMPARE:BOOL=OFF\nGE_RUMBLE_LAB:BOOL=ON\nGE_VIDEO:BOOL=ON\n")
            # Act, Assert
            with self.assertRaisesRegex(ValueError,"Rumble Lab build"):
                packager.refuse_comparison_build(build)
            with self.assertRaisesRegex(ValueError,"Rumble Lab build"):
                linux_packager.refuse_comparison_build(build)

    def test_packagers_refuse_a_retroachievements_test_tree(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            build=Path(folder)
            (build/"CMakeCache.txt").write_text("GE_RETROACHIEVEMENTS:BOOL=ON\nGE_RA_TEST:BOOL=ON\nGE_VIDEO:BOOL=ON\n")
            # Act, Assert
            with self.assertRaisesRegex(ValueError,"RetroAchievements test build"):
                packager.refuse_comparison_build(build)
            with self.assertRaisesRegex(ValueError,"RetroAchievements test build"):
                linux_packager.refuse_comparison_build(build)
            # a study build, whose report lists what a set reads, is refused too
            (build/"CMakeCache.txt").write_text("GE_RETROACHIEVEMENTS:BOOL=ON\nGE_RA_STUDY:BOOL=ON\nGE_VIDEO:BOOL=ON\n")
            with self.assertRaisesRegex(ValueError,"RetroAchievements study build"):
                packager.refuse_comparison_build(build)
            with self.assertRaisesRegex(ValueError,"RetroAchievements study build"):
                linux_packager.refuse_comparison_build(build)
            # the client itself is not refused: releases have it since RA-005
            (build/"CMakeCache.txt").write_text("GE_RETROACHIEVEMENTS:BOOL=ON\nGE_RA_TEST:BOOL=OFF\nGE_RA_STUDY:BOOL=OFF\n")
            packager.refuse_comparison_build(build)
            linux_packager.refuse_comparison_build(build)

    def test_packagers_accept_a_tree_without_the_comparison_option(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            build=Path(folder)
            (build/"CMakeCache.txt").write_text("GE_COMPARE:BOOL=OFF\nGE_COMPARE_LIBM:BOOL=OFF\nGE_POSE_LAB:BOOL=OFF\n")
            # Act, Assert (no exception)
            packager.refuse_comparison_build(build)
            linux_packager.refuse_comparison_build(build)

    def test_i686_target_keeps_its_names_and_runtime(self):
        # Arrange: package_linux.py's literals at f04e0a7, before the table existed, but for the C++ runtime,
        # which the i686 package takes from the system since LP64-007 Task 11 (the owner, 2026-11-26).
        expected=dict(suffix="i686",elf_class=1,elf_machine=3,system_libdir="/usr/lib/i386-linux-gnu",
                      runtime_url="https://github.com/AppImage/type2-runtime/releases/download/20251108/runtime-i686",
                      runtime_sha256="e72ea0b140a0a16e680713238a6f30aad278b62c4ca17919c554864124515498",
                      dockerfile="scripts/port/linux-release.Dockerfile",baseline="Ubuntu 22.04 / glibc 2.35",
                      start_here="scripts/port/linux/START-HERE.txt",steam_deck="scripts/port/linux/STEAM-DECK.txt",
                      sums_name="SHA256SUMS-linux.txt",info_prefix="linux",
                      system_libraries=("libstdc++.so.6","libgcc_s.so.1"))
        # Act
        record=linux_packager.TARGETS["i686"]._asdict()
        names=linux_packager.output_names(linux_packager.TARGETS["i686"])
        # Assert
        self.assertEqual(record,expected)
        self.assertEqual(names,dict(appdir="Iron-Sights-linux-i686.AppDir",folder="Iron-Sights-linux-i686",
                                    tarball="Iron-Sights-linux-i686.tar.gz",appimage="Iron-Sights-linux-i686.AppImage",
                                    steamdeck="Iron-Sights-steamdeck-i686.zip",steamdeck_folder="Iron-Sights-steamdeck-i686",
                                    runtime="runtime-i686",sums="SHA256SUMS-linux.txt",
                                    build_info="linux-build-info.json",build_inputs="linux-build-inputs.json"))

    def test_x86_64_outputs_are_named_for_the_architecture(self):
        # Act
        names=linux_packager.output_names(linux_packager.TARGETS["x86_64"])
        # Assert
        self.assertEqual(names,dict(appdir="Iron-Sights-linux-x86_64.AppDir",folder="Iron-Sights-linux-x86_64",
                                    tarball="Iron-Sights-linux-x86_64.tar.gz",appimage="Iron-Sights-linux-x86_64.AppImage",
                                    steamdeck="Iron-Sights-steamdeck-x86_64.zip",steamdeck_folder="Iron-Sights-steamdeck-x86_64",
                                    runtime="runtime-x86_64",sums="SHA256SUMS-linux-x86_64.txt",
                                    build_info="linux-x86_64-build-info.json",build_inputs="linux-x86_64-build-inputs.json"))

    def assert_cache_refused(self,line,message):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            root=Path(folder);build=root/"build";out=root/"dist"
            build.mkdir()
            (build/"CMakeCache.txt").write_text(line+"\n")
            # Act, Assert
            with self.assertRaisesRegex(ValueError,message):
                linux_packager.package(build,out,arch="x86_64")
            self.assertFalse(out.exists())

    def test_packager_refuses_a_sanitizer_build(self):
        self.assert_cache_refused("GE_SANITIZE:BOOL=ON","sanitizer build")

    def test_packager_refuses_an_oracle_build(self):
        self.assert_cache_refused("GE_LP64_ORACLE:BOOL=ON","oracle build")

    def test_packager_refuses_a_headless_build(self):
        self.assert_cache_refused("GE_HEADLESS:BOOL=ON","headless build")

    def test_packager_refuses_a_build_without_video(self):
        self.assert_cache_refused("GE_VIDEO:BOOL=OFF","without video")

    def test_packager_refuses_a_build_with_compiled_in_assets(self):
        self.assert_cache_refused("GE_ROMDATA_FALLBACK:BOOL=ON","compiled-in asset copies")

    def test_packager_refuses_an_executable_of_the_other_width(self):
        headers={"i686":b"\x7fELF\x01\x01\x01"+bytes(11)+b"\x03\x00","x86_64":b"\x7fELF\x02\x01\x01"+bytes(11)+b"\x3e\x00"}
        for game,target in (("i686","x86_64"),("x86_64","i686")):
            with self.subTest(game=game,target=target),tempfile.TemporaryDirectory() as folder:
                # Arrange
                root=Path(folder);build=root/"build";out=root/"dist"
                build.mkdir();(build/"IronSights").write_bytes(headers[game])
                # Act, Assert
                with self.assertRaisesRegex(ValueError,"is not an "+target+" executable"):
                    linux_packager.package(build,out,arch=target)
                self.assertFalse(out.exists())

    def test_packager_refuses_a_build_info_of_the_other_architecture(self):
        headers={"i686":b"\x7fELF\x01\x01\x01"+bytes(11)+b"\x03\x00","x86_64":b"\x7fELF\x02\x01\x01"+bytes(11)+b"\x3e\x00"}
        for named,target in (("i686","x86_64"),("x86_64","i686")):
            with self.subTest(named=named,target=target),tempfile.TemporaryDirectory() as folder:
                # Arrange: an executable of the target's width whose build-info.json names the other architecture
                build=Path(folder)/"build";(build/"generated").mkdir(parents=True)
                (build/"IronSights").write_bytes(headers[target])
                (build/"generated/build-info.json").write_text(json.dumps({"architecture":named}))
                # Act, Assert
                with self.assertRaisesRegex(ValueError,"names architecture '"+named+"', not "+target):
                    linux_packager.refuse_unshippable_build(build,target)

    def test_packager_accepts_a_build_info_of_its_architecture(self):
        headers={"i686":b"\x7fELF\x01\x01\x01"+bytes(11)+b"\x03\x00","x86_64":b"\x7fELF\x02\x01\x01"+bytes(11)+b"\x3e\x00"}
        for arch in ("i686","x86_64"):
            with self.subTest(arch=arch),tempfile.TemporaryDirectory() as folder:
                # Arrange
                build=Path(folder)/"build";(build/"generated").mkdir(parents=True)
                (build/"IronSights").write_bytes(headers[arch])
                (build/"generated/build-info.json").write_text(json.dumps({"architecture":arch}))
                # Act, Assert (no exception)
                linux_packager.refuse_unshippable_build(build,arch)

    def test_package_data_folder_holds_its_readme_and_shader_list(self):
        # Arrange: the Data entries of the published build-416 tarball, a directory entry included
        names=["Iron-Sights-linux-x86_64/Data","Iron-Sights-linux-x86_64/Data/README.txt",
               "Iron-Sights-linux-x86_64/Data/shaders_base.txt","Iron-Sights-linux-x86_64/IronSights"]
        # Act, Assert (no exception)
        linux_smoke.assert_allowlisted(names)

    def test_a_save_or_profile_under_data_is_refused_by_name(self):
        packaged=["Data/README.txt","Data/shaders_base.txt"]
        for stray in ("Data/Saves/eeprom.bin","Data/Profiles/user.geprofile","Data/SaveStates/slot1.state"):
            with self.subTest(stray=stray):
                # Act, Assert
                with self.assertRaisesRegex(AssertionError,re.escape(stray.removeprefix("Data/"))):
                    linux_smoke.assert_allowlisted(packaged+[stray])

    def test_a_package_without_its_shader_list_is_refused(self):
        # Act, Assert
        with self.assertRaisesRegex(AssertionError,"shaders_base.txt"):
            linux_smoke.assert_allowlisted(["Data/README.txt"])

    def test_library_from_a_32_bit_folder_is_refused_at_x86_64(self):
        # Arrange
        ldd="\tlinux-vdso.so.1 (0x00007ffd)\n\tlibfoo.so => /usr/lib/i386-linux-gnu/libfoo.so (0xf7e00000)\n"
        # Act, Assert
        with self.assertRaisesRegex(ValueError,"32-bit library folder"):
            linux_packager.resolved_libraries(ldd,linux_packager.TARGETS["x86_64"])

    def test_library_from_the_i386_folder_is_bundled_at_i686(self):
        # Arrange
        ldd="\tlinux-gate.so.1 (0xf7f00000)\n\tlibfoo.so => /usr/lib/i386-linux-gnu/libfoo.so (0xf7e00000)\n"
        # Act
        paths=linux_packager.resolved_libraries(ldd,linux_packager.TARGETS["i686"])
        # Assert
        self.assertEqual(paths,{"libfoo.so":Path("/usr/lib/i386-linux-gnu/libfoo.so")})

    def test_both_targets_take_the_cxx_runtime_from_the_system(self):
        # Arrange
        ldd=("\tlibstdc++.so.6 => /usr/lib/x/libstdc++.so.6 (0x1)\n\tlibgcc_s.so.1 => /usr/lib/x/libgcc_s.so.1 (0x2)\n"
             "\tlibfoo.so => /usr/lib/x/libfoo.so (0x3)\n")
        # Act
        bundled={arch:sorted(linux_packager.resolved_libraries(ldd,linux_packager.TARGETS[arch])) for arch in ("i686","x86_64")}
        # Assert
        self.assertEqual(bundled,{"i686":["libfoo.so"],"x86_64":["libfoo.so"]})

    def test_bundling_copies_strips_and_relinks_every_library(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange: a fake tree and system folder of ELF64 files; ldd, strip and patchelf stood in for.
            root=Path(folder);build=root/"build";system=root/"system";destination=root/"AppDir"
            elf=b"\x7fELF\x02"+bytes(15)
            for path in (build/"IronSights",build/"sentry-crash",build/"lib/libsentry.so",build/"lib/libSDL2-2.0.so.0",
                         system/"libcurl.so.4",system/"libasound.so.2",system/"libpulse.so.0",system/"libfoo.so.1"):
                path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(elf)
            target=linux_packager.TARGETS["x86_64"]._replace(system_libdir=str(system))
            ldd=f"\tlibfoo.so.1 => {system}/libfoo.so.1 (0x1)\n\tlibc.so.6 => /lib/libc.so.6 (0x2)\n"
            with mock.patch.object(linux_packager.subprocess,"check_output",return_value=ldd), \
                 mock.patch.object(linux_packager.subprocess,"run") as run:
                # Act
                paths=linux_packager.bundle_libraries(build,destination,target)
            # Assert
            names=["libsentry.so","libSDL2-2.0.so.0","libcurl.so.4","libasound.so.2","libpulse.so.0","libfoo.so.1"]
            self.assertEqual(sorted(paths),sorted(names))
            self.assertEqual(sorted(p.name for p in (destination/"lib").iterdir()),sorted(names))
            self.assertEqual(run.call_count,2*len(names))

    @unittest.skipUnless(sys.platform.startswith("linux") and shutil.which("gcc"),"needs a C compiler that writes ELF")
    def test_build_inputs_record_whether_the_play_harness_is_compiled(self):
        # Both ELF classes: the i686 package reads a 32-bit executable's symbols, the x86_64 one a 64-bit one's.
        for width in ("-m32","-m64"):
            with self.subTest(width=width),tempfile.TemporaryDirectory() as folder:
                # Arrange
                root=Path(folder);source=root/"probe.c"
                source.write_text("void portPlayPlayerTick(void) {}\nint main(void) {return 0;}\n")
                subprocess.run(["gcc",width,str(source),"-o",str(root/"with")],check=True)
                source.write_text("int main(void) {return 0;}\n")
                subprocess.run(["gcc",width,str(source),"-o",str(root/"without")],check=True)
                # Act, Assert
                self.assertEqual(linux_packager.has_symbol(root/"with","portPlayPlayerTick"),True)
                self.assertEqual(linux_packager.has_symbol(root/"without","portPlayPlayerTick"),False)

    def test_every_ci_build_folder_is_ignored_by_git(self):
        # Arrange: an unignored build folder makes the CI build dirty (build_info.py), failing its job.
        workflows=(ROOT/".github/workflows").glob("*.yml")
        folders=sorted({name for path in workflows for name in re.findall(r"\bbuild_\w+_ci\b",path.read_text())})
        # Act
        unignored=[name for name in folders if subprocess.run(["git","-C",str(ROOT),"check-ignore","-q",name+"/"]).returncode!=0]
        # Assert
        self.assertIn("build_linux_x86_64_ci",folders)
        self.assertEqual(unignored,[])

    def test_each_windows_release_tree_has_the_retroachievements_client(self):
        # Arrange: RA-005 (FORK-136). The Linux and macOS trees' lines are linux_build.py's and
        # macos_build.py's, which their own tests hold.
        text=(ROOT/".github/workflows/windows-release.yml").read_text()
        # Act
        lines=[line for line in text.splitlines() if re.search(r"cmake -B build_win(64)? ",line)]
        # Assert
        self.assertEqual(len(lines),2)
        for line in lines:
            self.assertIn(" -DGE_RETROACHIEVEMENTS=ON ",line)
        self.assertNotIn("GE_RA_TEST",text);self.assertNotIn("GE_RA_STUDY",text)

    def test_publish_job_releases_every_linux_target(self):
        # Arrange: the release must carry, attest and check what each Linux target packages.
        text=(ROOT/".github/workflows/windows-release.yml").read_text()
        job=text[text.index("\n  publish:\n"):]
        needs=re.search(r"needs: \[([^\]]*)\]",job).group(1).split(", ")
        attested=re.search(r"subject-path: \|\n((?:\s+dist/\S+\n)+)",job).group(1).split()
        released=re.search(r"gh release create .*--notes-file notes\.md (.*)",job).group(1).split()
        # Act
        missing=[]
        for arch,target in sorted(linux_packager.TARGETS.items()):
            names=linux_packager.output_names(target)
            packages=["dist/"+names[key] for key in ("tarball","appimage","steamdeck")]
            missing+=[(arch,"attest",name) for name in packages if name not in attested]
            missing+=[(arch,"release",name) for name in packages+["dist/"+names[key] for key in ("sums","build_info","build_inputs")]
                      if name not in released]
            if f"sha256sum -c {names['sums']}" not in job:
                missing.append((arch,"checksum",names["sums"]))
            if names["build_info"] not in job.split("gh release create")[0]:
                missing.append((arch,"identity",names["build_info"]))
        # Assert
        self.assertIn("linux-x86_64",needs)
        self.assertEqual(missing,[])
        self.assertEqual(len(released),26)
        self.assertEqual(len(set(released)),26)

    def test_publish_job_releases_macos(self):
        # Arrange: the release carries, attests and checks the notarized macOS image (MAC-006 Task 5).
        text=(ROOT/".github/workflows/windows-release.yml").read_text()
        job=text[text.index("\n  publish:\n"):]
        needs=re.search(r"needs: \[([^\]]*)\]",job).group(1).split(", ")
        attested=re.search(r"subject-path: \|\n((?:\s+dist/\S+\n)+)",job).group(1).split()
        released=re.search(r"gh release create .*--notes-file notes\.md (.*)",job).group(1).split()
        before_release=job.split("gh release create")[0]
        # Act
        files=["dist/Iron-Sights-macos-arm64.dmg","dist/SHA256SUMS-macos-arm64.txt",
               "dist/macos-arm64-build-info.json","dist/macos-arm64-build-inputs.json",
               "dist/Iron-Sights-macos-arm64-update.tar.gz"]
        # Assert
        self.assertIn("macos-arm64-tests",needs)
        self.assertIn("name: macos-arm64-player-package",job)
        self.assertIn("dist/Iron-Sights-macos-arm64.dmg",attested)
        self.assertIn("dist/Iron-Sights-macos-arm64-update.tar.gz",attested)
        self.assertEqual([name for name in files if name not in released],[])
        self.assertIn("sha256sum -c SHA256SUMS-macos-arm64.txt",job)
        self.assertIn("macos-arm64-build-info.json",before_release)
        self.assertIn("macOS 11 or later",job)

    def test_publish_job_releases_every_windows_target(self):
        # Arrange: the release carries, attests and checks both Windows zips (WIN64-004).
        text=(ROOT/".github/workflows/windows-release.yml").read_text()
        job=text[text.index("\n  publish:\n"):]
        needs=re.search(r"needs: \[([^\]]*)\]",job).group(1).split(", ")
        attested=re.search(r"subject-path: \|\n((?:\s+dist/\S+\n)+)",job).group(1).split()
        released=re.search(r"gh release create .*--notes-file notes\.md (.*)",job).group(1).split()
        # Act
        missing=[]
        for arch,target in sorted(packager.TARGETS.items()):
            missing+=[(arch,"attest")] if "dist/"+target.zip not in attested else []
            missing+=[(arch,"release",name) for name in (target.zip,target.sums,target.build_info)
                      if "dist/"+name not in released]
        if "sha256sum -c "+packager.TARGETS["x64"].sums not in job:
            missing.append(("x64","checksum"))
        if packager.TARGETS["x64"].build_info not in job.split("gh release create")[0]:
            missing.append(("x64","identity"))
        # Assert
        self.assertEqual(missing,[])
        self.assertIn("dist/windows-x64-build-inputs.json",released)
        self.assertIn("windows-x64",needs);self.assertIn("sentry-smoke-x64",needs)

    @unittest.skipUnless(shutil.which("gcc"),"Native cache codec test needs a C compiler")
    def test_native_cache_validation(self):
        with tempfile.TemporaryDirectory() as folder:
            binary=Path(folder)/"cache-test"
            subprocess.run(["gcc","-std=c11","-O2","-I"+str(ROOT/"port/include"),str(HERE/"test_icon_cache.c"),"-o",str(binary)],check=True)
            subprocess.run([str(binary)],check=True)

    @unittest.skipUnless(shutil.which("gcc"),"Inline model test needs a C compiler")
    def test_runtime_inline_model_texels(self):
        with tempfile.TemporaryDirectory() as folder:
            binary=Path(folder)/"inline-test"
            flags=["-m32","-std=gnu11","-fms-extensions","-w","-DVERSION_US","-DLANG_US","-DREFRESH_NTSC","-D_LANGUAGE_C"]
            includes=[".","include","include/ultra64","include/PR","src","src/game","port/include"]
            subprocess.run(["gcc",*flags,*["-I"+str(ROOT/p) for p in includes],str(HERE/"test_inline_models.c"),"-o",str(binary)],check=True)
            subprocess.run([str(binary)],check=True)


def zip_files(path,prefix=""):
    """Every file entry of the zip at PATH as path -> bytes, with PREFIX/ removed when given."""
    with zipfile.ZipFile(path) as archive:
        files={name:archive.read(name) for name in archive.namelist() if not name.endswith("/")}
    return identity.strip_folder(files,prefix) if prefix else files


class PackageIdentity(unittest.TestCase):
    """UPD-001: every package names its flavor in package.txt and lists every file in SHA256SUMS.txt."""

    def windows_zip(self,root,arch):
        build=root/"build";(build/"generated").mkdir(parents=True)
        (build/"generated/build-info.json").write_text(json.dumps(build_info.metadata(root,{"SOURCE_DATE_EPOCH":"0"})))
        machine,runtime={"x86":(0x14C,"x86"),"x64":(0x8664,"x64")}[arch]
        windows_build(build,machine,runtime)
        license=root/"SDL-LICENSE";license.write_text("license fixture")
        return packager.package(build,root/"dist",sdl_license=license,arch=arch)

    def test_each_windows_zip_names_its_flavor_and_lists_every_file(self):
        for arch,flavor in (("x86","windows-x86-zip"),("x64","windows-x64-zip")):
            with self.subTest(arch=arch),tempfile.TemporaryDirectory() as folder:
                # Act
                files=zip_files(self.windows_zip(Path(folder),arch))
                # Assert
                identity.check(files,flavor)
                self.assertIn(b"flavor="+flavor.encode()+b"\n",files["package.txt"])

    def test_steam_deck_zip_names_its_flavor_after_the_tarballs(self):
        target=linux_packager.TARGETS["x86_64"]
        with tempfile.TemporaryDirectory() as folder:
            # Arrange: an AppDir made into the tarball's tree first, as package() does
            appdir=Path(folder)/"AppDir";(appdir/"Data").mkdir(parents=True)
            (appdir/"IronSights").write_bytes(b"\x7fELF fixture");(appdir/"Data/shaders_base.txt").write_text("list")
            (appdir/"iron-sights.png").write_bytes(b"png fixture")
            linux_packager.write_identity(appdir,"linux-x86_64-tar")
            tarball={p.relative_to(appdir).as_posix():p.read_bytes() for p in appdir.rglob("*") if p.is_file()}
            # Act
            linux_packager.write_identity(appdir,linux_packager.flavors(target)["steamdeck"])
            deck=linux_packager.package_steamdeck(appdir,Path(folder),target)
            # Assert
            identity.check(tarball,"linux-x86_64-tar")
            files=zip_files(deck,linux_packager.output_names(target)["steamdeck_folder"])
            identity.check(files,"steamdeck-x86_64")
            self.assertIn("run.sh",files);self.assertIn("steam-art/cover.png",files)

    def test_every_flavor_updates_from_its_own_packages_release_assets(self):
        # Arrange
        expected={}
        for target in packager.TARGETS.values():
            expected[target.flavor]=(target.zip,target.sums,target.build_info)
        for target in linux_packager.TARGETS.values():
            names=linux_packager.output_names(target)
            for kind,flavor in linux_packager.flavors(target).items():
                expected[flavor]=(names[kind],names["sums"],names["build_info"])
        expected["macos-arm64-app"]=("Iron-Sights-macos-arm64-update.tar.gz","SHA256SUMS-macos-arm64.txt",
                                     "macos-arm64-build-info.json")
        # Act, Assert
        self.assertEqual(expected,identity.FLAVORS)

    def test_a_package_that_does_not_match_its_sums_is_refused(self):
        good={"IronSights.exe":b"exe","Data/README.txt":b"readme","package.txt":identity.text("windows-x86-zip")}
        good["SHA256SUMS.txt"]=identity.sums(good).encode()
        cases=(("no package.txt",{k:v for k,v in good.items() if k!="package.txt"},"no package.txt"),
               ("unlisted file",{**good,"extra.dll":b"x"},r"omits \['extra.dll'\]"),
               ("listed but absent",{k:v for k,v in good.items() if k!="Data/README.txt"},r"absent \['Data/README.txt'\]"),
               ("changed file",{**good,"IronSights.exe":b"other"},"wrong hash"),
               ("other flavor",{**good,"package.txt":identity.text("windows-x64-zip")},"names windows-x64-zip"))
        identity.check(good,"windows-x86-zip")
        for name,files,message in cases:
            with self.subTest(name),self.assertRaisesRegex(AssertionError,message):
                # Act, Assert
                identity.check(files,"windows-x86-zip")

    def test_an_unknown_flavor_or_schema_is_refused(self):
        with self.assertRaisesRegex(ValueError,"unknown package flavor"):
            identity.text("macos-app")
        with self.assertRaisesRegex(ValueError,"schema"):
            identity.read_flavor(b"schema=2\nflavor=windows-x86-zip\n")
        with self.assertRaisesRegex(ValueError,"unknown flavor"):
            identity.read_flavor(b"schema=1\nflavor=linux-arm-tar\n")

    def test_every_flavor_has_left_the_pending_table(self):
        self.assertEqual(identity.PENDING,{})

    def test_no_flavor_is_both_pending_and_known(self):
        self.assertEqual(set(identity.PENDING)&set(identity.FLAVORS),set())

    def test_the_game_has_no_row_for_a_pending_flavor(self):
        # Arrange
        table=(ROOT/"port/src/port_update_core.c").read_text()
        # Act
        rows=[name for name in identity.PENDING if f'"{name}"' in table]
        # Assert
        self.assertEqual(rows,[])


if __name__ == "__main__":
    unittest.main()
