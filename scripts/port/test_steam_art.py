"""ROM-free checks for the generated icons, Steam Deck artwork and set-steam-art.py."""
import hashlib
import importlib.util
import json
import os
from pathlib import Path, PurePosixPath
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib

HERE = Path(__file__).resolve().parent
SCRIPT = HERE / "linux/set-steam-art.py"
ART = HERE / "linux/steam-art"
ROOT = HERE.parents[1]
WEB_ICONS = ROOT / "web/icons"
SPEC = importlib.util.spec_from_file_location("set_steam_art", SCRIPT)
steam_art = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(steam_art)
# The README's download buttons come from make_brand_art.py too. Their link check runs
# with these tests, so CI needs no step of its own for it (FORK-124).
from test_readme_downloads import ReadmeDownloads  # noqa: E402,F401


def encode_vdf(mapping):
    """Minimal binary KeyValues writer matching Steam's shortcuts.vdf layout."""
    out = bytearray()
    for key, value in mapping.items():
        name = key.encode() + b"\0"
        if isinstance(value, dict):
            out += b"\x00" + name + encode_vdf(value)
        elif isinstance(value, int):
            out += b"\x02" + name + struct.pack("<i", value)
        else:
            out += b"\x01" + name + str(value).encode() + b"\0"
    return bytes(out) + b"\x08"


def shortcut(exe, name="Iron Sights", appid=None, start_dir=""):
    entry = {"AppName": name, "Exe": f'"{exe}"', "StartDir": f'"{start_dir}"', "icon": "", "tags": {}}
    if appid is not None:
        entry["appid"] = appid
    return entry


def png_size(path):
    header = path.read_bytes()[:24]
    assert header[:8] == b"\x89PNG\r\n\x1a\n"
    return struct.unpack(">II", header[16:24])


def icns_unrle(data):
    """Decode Apple's icon run-length code (make_brand_art.icns_rle's inverse)."""
    out, i = bytearray(), 0
    while i < len(data):
        control = data[i]
        if control < 0x80:
            out += data[i + 1:i + 2 + control]
            i += 2 + control
        else:
            out += bytes([data[i + 1]]) * (control - 0x80 + 3)
            i += 2
    return bytes(out)


def ico_sizes(path):
    data = path.read_bytes()
    reserved, kind, count = struct.unpack("<HHH", data[:6])
    assert (reserved, kind) == (0, 1), path
    return sorted(data[6 + 16 * i] or 256 for i in range(count))


class BrandIcons(unittest.TestCase):
    """Every application icon comes from make_brand_art.py, which records its outputs."""

    EXPECTED = {
        "port/win/ProjectMidas.ico", "port/include/icon_rgba.h", "port/include/icon.png",
        "web/icons/favicon.ico", "web/icons/apple-touch-icon.png",
        "web/public/icons/icon-192.png", "web/public/icons/icon-512.png",
        "web/public/icons/icon-maskable-512.png", "web/public/social-card.png",
        "scripts/port/linux/steam-art/cover.png", "scripts/port/linux/steam-art/banner.png",
        "scripts/port/linux/steam-art/hero.png", "scripts/port/linux/steam-art/logo.png",
        "port/mac/IronSights.icns",
        *(f".github/readme/{name}.svg" for name in ("windows", "macos", "linux", "steamdeck",
                                                     "browser", "appletv")),
        # The Apple TV asset catalog (TV-002 Task 7): every file in it is generated.
        *(path.relative_to(ROOT).as_posix() for path in (ROOT / "port/tvos/Assets.xcassets").rglob("*")
          if path.is_file()),
    }
    TVOS_BRAND = ROOT / "port/tvos/Assets.xcassets/App Icon & Top Shelf Image.brandassets"
    # The macOS icon's entries (MAC-004): type, pixel size. ic04 and ic05 hold packed ARGB.
    ICNS_ENTRIES = [("ic04", 16), ("ic05", 32), ("ic07", 128), ("ic08", 256), ("ic09", 512),
                    ("ic10", 1024), ("ic11", 32), ("ic12", 64), ("ic13", 256), ("ic14", 512)]

    def recorded(self):
        lines = (HERE / "brand-art.sha256").read_text(encoding="utf-8").splitlines()
        return dict(reversed(line.split("  ", 1)) for line in lines)

    def test_checksums_cover_every_generated_icon(self):
        self.assertEqual(set(self.recorded()), self.EXPECTED)

    def test_icons_match_the_generator(self):
        # A failure means an icon was replaced by hand: change make_brand_art.py and rerun it.
        for name, digest in self.recorded().items():
            with self.subTest(name=name):
                self.assertEqual(hashlib.sha256((ROOT / name).read_bytes()).hexdigest(), digest)

    def test_the_apple_tv_catalog_names_only_files_it_holds_at_their_role_sizes(self):
        # Arrange: each role's size, and each image set's scale, from the catalog's own JSON
        brand = json.loads((self.TVOS_BRAND / "Contents.json").read_text(encoding="utf-8"))
        expected = {}
        for asset in brand["assets"]:
            width, height = (int(part) for part in asset["size"].split("x"))
            folder = self.TVOS_BRAND / asset["filename"]
            sets = sorted(folder.glob("*.imagestacklayer/Content.imageset")) or [folder]
            for imageset in sets:
                images = json.loads((imageset / "Contents.json").read_text(encoding="utf-8"))["images"]
                for image in images:
                    scale = int(image["scale"].rstrip("x"))
                    expected[imageset / image["filename"]] = (width * scale, height * scale)
        # Act / Assert
        self.assertEqual(len(expected), 13)  # 3 layers at 1x and 2x, 3 at 1x, 2 Top Shelf at 1x and 2x
        for path, size in expected.items():
            with self.subTest(path=path.relative_to(self.TVOS_BRAND).as_posix()):
                self.assertEqual(png_size(path), size)

    def test_the_apple_tv_icon_has_three_layers_over_an_opaque_back(self):
        # Arrange
        stack = self.TVOS_BRAND / "App Icon.imagestack"
        # Act
        layers = [layer["filename"] for layer in
                  json.loads((stack / "Contents.json").read_text(encoding="utf-8"))["layers"]]
        back = (stack / "Back.imagestacklayer/Content.imageset/back@1x.png").read_bytes()
        # Assert: colour type 2 is RGB, with no alpha to show through
        self.assertEqual(layers, ["Front.imagestacklayer", "Middle.imagestacklayer", "Back.imagestacklayer"])
        self.assertEqual(back[25], 2)

    def test_executable_icon_holds_windows_sizes(self):
        self.assertEqual(ico_sizes(ROOT / "port/win/ProjectMidas.ico"), [16, 24, 32, 48, 64, 128, 256])

    def test_window_icon_is_64_px_rgba(self):
        header = (ROOT / "port/include/icon_rgba.h").read_text(encoding="utf-8")
        self.assertIn("#define PORT_ICON_SIZE 64\n", header)
        self.assertIn("port_icon_rgba[16384]", header)

    def test_master_icon_has_transparent_corners(self):
        path = ROOT / "port/include/icon.png"
        data = path.read_bytes()
        self.assertEqual(png_size(path), (1024, 1024))
        self.assertEqual(data[25], 6)  # IHDR colour type 6: truecolour with alpha
        idat, offset = b"", 8
        while offset < len(data):
            length, kind = struct.unpack(">I4s", data[offset:offset + 8])
            if kind == b"IDAT":
                idat += data[offset + 8:offset + 8 + length]
            offset += 12 + length
        # The first pixel of the first row decodes to itself under every PNG filter.
        self.assertEqual(zlib.decompress(idat)[1:5][3], 0)

    def test_macos_icon_holds_ten_entries_of_their_sizes(self):
        # Arrange
        data = (ROOT / "port/mac/IronSights.icns").read_bytes()
        entries, offset = [], 8
        # Act
        while offset < len(data):
            kind, length = struct.unpack(">4sI", data[offset:offset + 8])
            body = data[offset + 8:offset + length]
            if kind in (b"ic04", b"ic05"):
                self.assertEqual(body[:4], b"ARGB", kind)
                side = int((len(icns_unrle(body[4:])) // 4) ** 0.5)
            else:
                self.assertEqual(body[:8], b"\x89PNG\r\n\x1a\n", kind)
                side = struct.unpack(">I", body[16:20])[0]
            entries.append((kind.decode("ascii"), side))
            offset += length
        # Assert
        self.assertEqual(data[:4], b"icns")
        self.assertEqual(struct.unpack(">I", data[4:8])[0], len(data))
        self.assertEqual(entries, self.ICNS_ENTRIES)

    def test_linux_packages_ship_the_master_icon(self):
        packager = (HERE / "package_linux.py").read_text(encoding="utf-8")
        self.assertIn('("port/include/icon.png", "iron-sights.png")', packager)


class WebIcons(unittest.TestCase):
    """The browser build's icons, generated by make_brand_art.py into web/icons."""

    def test_favicon_holds_tab_sizes(self):
        self.assertEqual(ico_sizes(WEB_ICONS / "favicon.ico"), [16, 32, 48])

    def test_touch_icon_is_opaque_180_square(self):
        # iOS fills transparent pixels black, so the Home Screen icon must be RGB.
        path = WEB_ICONS / "apple-touch-icon.png"
        self.assertEqual(png_size(path), (180, 180))
        self.assertEqual(path.read_bytes()[25], 2)  # IHDR colour type 2: truecolour, no alpha

    def test_manifest_icons_and_preview_image_have_their_sizes(self):
        public = ROOT / "web/public"
        manifest = json.loads((public / "manifest.webmanifest").read_text(encoding="utf-8"))
        for icon in manifest["icons"]:
            with self.subTest(icon=icon["src"]):
                width, height = (int(n) for n in icon["sizes"].split("x"))
                self.assertEqual(png_size(public / icon["src"]), (width, height))
        self.assertEqual(png_size(public / "social-card.png"), (1200, 630))

    def test_launcher_links_both_icons(self):
        html = (HERE.parents[1] / "web/index.html").read_text(encoding="utf-8")
        self.assertIn('rel="icon" type="image/x-icon" href="./icons/favicon.ico"', html)
        self.assertIn('rel="apple-touch-icon" href="./icons/apple-touch-icon.png"', html)


class Artwork(unittest.TestCase):
    def test_images_match_steam_library_sizes(self):
        self.assertEqual(png_size(ART / "cover.png"), (600, 900))
        self.assertEqual(png_size(ART / "banner.png"), (920, 430))
        self.assertEqual(png_size(ART / "hero.png"), (1920, 620))

    def test_logo_fits_steam_logo_bounds(self):
        width, height = png_size(ART / "logo.png")
        self.assertLessEqual(width, 1280)
        self.assertLessEqual(height, 720)

    def test_script_ships_every_image_it_copies(self):
        self.assertEqual(sorted(p.name for p in ART.glob("*.png")), sorted(image for image, _ in steam_art.ARTWORK))


class ParseVdf(unittest.TestCase):
    def test_reads_nested_strings_and_signed_ids(self):
        data = encode_vdf({"shortcuts": {"0": shortcut("/games/run.sh", appid=-123)}}) + b"\x08"
        entry = steam_art.parse_vdf(data)["shortcuts"]["0"]
        self.assertEqual((entry["AppName"], entry["appid"], entry["tags"]), ("Iron Sights", -123, {}))

    def test_rejects_unknown_field_types(self):
        with self.assertRaises(ValueError):
            steam_art.parse_vdf(b"\x00shortcuts\0\x09bad\0")


class ShortcutMatching(unittest.TestCase):
    def test_matches_run_sh_in_folder(self):
        folder = Path(tempfile.gettempdir()) / "deck"
        self.assertTrue(steam_art.launches_folder(shortcut(folder / "run.sh"), folder))

    def test_matches_start_dir_in_folder(self):
        folder = Path(tempfile.gettempdir()) / "deck"
        self.assertTrue(steam_art.launches_folder(shortcut("/usr/bin/env", start_dir=folder), folder))

    def test_ignores_other_games(self):
        folder = Path(tempfile.gettempdir()) / "deck"
        other = Path(tempfile.gettempdir()) / "other"
        self.assertFalse(steam_art.launches_folder(shortcut(other / "run.sh", start_dir=other), folder))

    def test_field_names_are_case_insensitive(self):
        self.assertEqual(steam_art.field({"appname": "x"}, "AppName"), "x")


class AppId(unittest.TestCase):
    def test_signed_stored_id_becomes_unsigned(self):
        self.assertEqual(steam_art.app_id({"appid": -2}), 0xFFFFFFFE)

    def test_missing_id_uses_legacy_crc(self):
        entry = {"exe": '"/g/run.sh"', "appname": "Iron Sights"}
        self.assertEqual(steam_art.app_id(entry), zlib.crc32(b'"/g/run.sh"Iron Sights') | 0x80000000)


class GridPlan(unittest.TestCase):
    def test_names_follow_steam_grid_convention(self):
        targets = [target for _, target, _ in steam_art.grid_plan(42, [], False)]
        self.assertEqual(targets, ["42p.png", "42.png", "42_hero.png", "42_logo.png"])

    def test_keeps_existing_custom_artwork(self):
        plan = dict((target, reason) for _, target, reason in steam_art.grid_plan(42, ["42P.jpg", "421.png"], False))
        self.assertIn("42P.jpg", plan["42p.png"])
        self.assertIsNone(plan["42.png"])

    def test_force_replaces_existing_artwork(self):
        self.assertTrue(all(reason is None for _, _, reason in steam_art.grid_plan(42, ["42p.png"], True)))


class DesktopEntry(unittest.TestCase):
    def test_plain_path_is_unquoted(self):
        self.assertEqual(steam_art.desktop_exec("/home/deck/Iron/run.sh"), "/home/deck/Iron/run.sh")

    def test_reserved_characters_are_quoted_and_escaped(self):
        self.assertEqual(steam_art.desktop_exec('/home/a b/$x"100%/run.sh'), '"/home/a b/\\\\$x\\\\"100%%/run.sh"')

    def test_entry_points_at_run_sh_and_icon(self):
        text = steam_art.desktop_entry(PurePosixPath("/home/deck/Iron"))
        self.assertIn("Exec=/home/deck/Iron/run.sh\n", text)
        self.assertIn("Icon=/home/deck/Iron/iron-sights.png\n", text)


class Script(unittest.TestCase):
    def run_script(self, root, *args):
        env = dict(os.environ, HOME=str(root / "home"), XDG_DATA_HOME=str(root / "xdg"))
        return subprocess.run([sys.executable, str(root / "app with space/set-steam-art.py"), *args],
                              env=env, capture_output=True, text=True, check=True).stdout

    def make_layout(self, root, entries):
        app = root / "app with space"
        (app / "steam-art").mkdir(parents=True)
        shutil.copy2(SCRIPT, app / "set-steam-art.py")
        for image in ART.glob("*.png"):
            shutil.copy2(image, app / "steam-art" / image.name)
        (app / "run.sh").write_text("#!/bin/sh\n")
        config = root / "home/.local/share/Steam/userdata/1234/config"
        config.mkdir(parents=True)
        (config / "shortcuts.vdf").write_bytes(encode_vdf({"shortcuts": entries(app)}) + b"\x08")
        return app, config / "grid"

    def test_copies_artwork_for_matching_shortcut_only(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            app, grid = self.make_layout(root, lambda app: {
                "0": shortcut("/other/game", appid=7, start_dir="/other"),
                "1": shortcut(app / "run.sh", appid=-5)})
            self.run_script(root)
            unsigned = 0xFFFFFFFB
            self.assertEqual(sorted(os.listdir(grid)), sorted(f"{unsigned}{suffix}.png" for suffix in ("p", "", "_hero", "_logo")))
            self.assertEqual((grid / f"{unsigned}p.png").read_bytes(), (ART / "cover.png").read_bytes())

    def test_installs_menu_entry_and_leaves_shortcuts_unchanged(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            app, grid = self.make_layout(root, lambda app: {"0": shortcut(app / "run.sh", appid=9)})
            vdf = grid.parent / "shortcuts.vdf"
            before = vdf.read_bytes()
            self.run_script(root)
            entry = (root / "xdg/applications" / steam_art.DESKTOP_NAME).read_text()
            self.assertIn("Exec=" + steam_art.desktop_exec(app.resolve() / "run.sh"), entry)
            self.assertEqual(vdf.read_bytes(), before)

    def make_install(self, root, name, elf_class):
        app = root / name
        (app / "steam-art").mkdir(parents=True)
        shutil.copy2(SCRIPT, app / "set-steam-art.py")
        for image in ART.glob("*.png"):
            shutil.copy2(image, app / "steam-art" / image.name)
        (app / "run.sh").write_text("#!/bin/sh\n")
        (app / "IronSights").write_bytes(b"\x7fELF" + bytes([elf_class]) + bytes(15))
        return app

    def run_install(self, root, app):
        env = dict(os.environ, HOME=str(root / "home"), XDG_DATA_HOME=str(root / "xdg"))
        subprocess.run([sys.executable, str(app / "set-steam-art.py")], env=env, capture_output=True, text=True, check=True)

    def test_a_64_bit_folder_gets_its_own_menu_entry(self):
        with tempfile.TemporaryDirectory() as work:
            # Arrange
            root = Path(work)
            app = self.make_install(root, "Iron-Sights-steamdeck-x86_64", 2)
            # Act
            self.run_install(root, app)
            # Assert
            self.assertEqual(os.listdir(root / "xdg/applications"), ["iron-sights-steamdeck-x86_64.desktop"])
            entry = (root / "xdg/applications/iron-sights-steamdeck-x86_64.desktop").read_text()
            self.assertIn("Name=Iron Sights (64-bit)\n", entry)

    def test_two_installs_keep_two_entries_and_two_artwork_sets(self):
        with tempfile.TemporaryDirectory() as work:
            # Arrange
            root = Path(work)
            apps = {elf_class: self.make_install(root, f"deck {elf_class}", elf_class) for elf_class in (1, 2)}
            config = root / "home/.local/share/Steam/userdata/1234/config"
            config.mkdir(parents=True)
            (config / "shortcuts.vdf").write_bytes(encode_vdf({"shortcuts": {
                "0": shortcut(apps[1] / "run.sh", name="Iron Sights", appid=11),
                "1": shortcut(apps[2] / "run.sh", name="Iron Sights (64-bit)", appid=22)}}) + b"\x08")
            # Act
            for app in apps.values():
                self.run_install(root, app)
            # Assert
            menu = root / "xdg/applications"
            self.assertEqual(sorted(os.listdir(menu)), ["iron-sights-steamdeck-x86_64.desktop", "iron-sights-steamdeck.desktop"])
            self.assertIn("Path=" + str(apps[1].resolve()) + "\n", (menu / "iron-sights-steamdeck.desktop").read_text())
            self.assertIn("Path=" + str(apps[2].resolve()) + "\n", (menu / "iron-sights-steamdeck-x86_64.desktop").read_text())
            stems = ("p", "", "_hero", "_logo")
            self.assertEqual(sorted(os.listdir(config / "grid")), sorted(f"{n}{s}.png" for n in (11, 22) for s in stems))

    def test_reports_when_no_shortcut_exists(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            _, grid = self.make_layout(root, lambda app: {})
            self.assertIn("No Steam shortcut", self.run_script(root))
            self.assertFalse(grid.exists())


if __name__ == "__main__":
    unittest.main()
