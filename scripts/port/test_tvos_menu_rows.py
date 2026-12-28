"""Rows the Apple TV build leaves out of both menus (TV-003, TV-004).

A row that cannot work on an Apple TV is left out of the Options folder (src/game/front.c) and the
watch (port/src/port_watchpages.c) alike with `#ifndef GE_TVOS`, its midas.ini key kept. This
reads each menu's row table as the tvOS build and as the others compile it, following only the
GE_TVOS conditionals, and checks which keys each build shows.
"""
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[2]
# UPS-002 (FORK-148): the folder's tables are in the carried menus until upstream's own arrive (UPS-007).
FOLDER = ROOT / "src/game/ups_menus_front.c"
WATCH = ROOT / "port/src/port_watchpages.c"
ROW_KEY = re.compile(r'\b(?:SHROW|PWROW)_OPT\s*,\s*"([a-z0-9_]+)"')


def table(text: str, name: str) -> str:
    """The body of the row table NAME in TEXT."""
    start = re.search(rf"\b{re.escape(name)}\[\]\s*=\s*\{{", text)
    if start is None:
        raise ValueError(f"no row table {name}")
    return text[start.end():text.index("\n};", start.end())]


def keys(body: str, tvos: bool) -> list:
    """The option keys BODY shows in the tvOS build (TVOS) or the others: only GE_TVOS
    conditionals are followed; any other #if keeps its rows."""
    shown, stack = [], []
    for line in body.splitlines():
        directive = line.strip()
        if directive.startswith("#ifndef GE_TVOS"):
            stack.append(not tvos)
        elif directive.startswith("#ifdef GE_TVOS"):
            stack.append(tvos)
        elif directive.startswith("#if"):
            stack.append(True)
        elif directive.startswith("#else"):
            stack[-1] = not stack[-1]
        elif directive.startswith("#endif"):
            stack.pop()
        elif all(stack):
            shown += ROW_KEY.findall(line)
    return shown


def menu_keys(tvos: bool) -> dict:
    """Port Options' and Video's keys in each menu, for the tvOS build (TVOS) or the others."""
    folder, watch = FOLDER.read_text(encoding="utf-8"), WATCH.read_text(encoding="utf-8")
    return {"folder port options": keys(table(folder, "port_sheet_rows_portopts"), tvos),
            "watch port options": keys(table(watch, "sPortOpts"), tvos),
            "folder video": keys(table(folder, "port_sheet_rows_video"), tvos),
            "watch video": keys(table(watch, "sVideo"), tvos)}


class TvosMenuRows(unittest.TestCase):
    def test_mouse_auto_aim_is_left_out_on_tvos(self):
        # Arrange: an Apple TV has no mouse player (portMouseBlocksAutoAim)
        # Act
        tvos = menu_keys(True)
        # Assert
        self.assertNotIn("mouse_auto_aim", tvos["folder port options"])
        self.assertNotIn("mouse_auto_aim", tvos["watch port options"])

    def test_mouse_auto_aim_stays_in_the_other_builds(self):
        # Arrange / Act
        others = menu_keys(False)
        # Assert
        self.assertIn("mouse_auto_aim", others["folder port options"])
        self.assertIn("mouse_auto_aim", others["watch port options"])

    def test_display_mode_is_left_out_on_tvos(self):
        # Arrange: the TV sets the mode and the size (TV-003)
        # Act
        tvos = menu_keys(True)
        # Assert
        self.assertNotIn("fullscreen", tvos["folder video"])
        self.assertNotIn("fullscreen", tvos["watch video"])

    def test_the_menus_agree_on_tvos(self):
        # Arrange / Act
        tvos = menu_keys(True)
        # Assert
        self.assertEqual(tvos["folder port options"], tvos["watch port options"])

    def test_an_ifndef_row_is_kept_by_the_other_builds_only(self):
        # Arrange
        body = '{ SHROW_OPT, "a" },\n#ifndef GE_TVOS\n{ SHROW_OPT, "b" },\n#endif\n'
        # Act / Assert
        self.assertEqual((keys(body, True), keys(body, False)), (["a"], ["a", "b"]))


if __name__ == "__main__":
    unittest.main()
