#!/usr/bin/env python3
"""ROM-free checks for Reset Settings' sections (FORK-103)."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import settings_placement as placement  # noqa: E402
import settings_reset as reset  # noqa: E402

RESET_C = '''
static const char *const sResetNever[] = { "pads" };
static const char *const sResetAudio[] = {
    "music_volume", "stereo_pan",
};
static const char *const sResetHud[] = { "always_crosshair", RESET_XHAIR, "mipmaps" };
    [PORT_RESET_AUDIO] = { "Audio\\n", "@reset_audio", RESET_KEYS(sResetAudio) },
    [PORT_RESET_HUD]   = { "HUD\\n",   "@reset_hud",   RESET_KEYS(sResetHud) },
'''
FOLDER = '''
static const struct PortSheetRow port_sheet_rows_audio[] = {
    { SHROW_OPT, "music_volume", "Music\\n" }, { SHROW_OPT, "stereo_pan" },
};
static const struct PortSheetRow port_sheet_rows_hud[] = {
    { SHROW_OPT, "always_crosshair" },
    { SHROW_XHAIR, NULL },
};
static const struct PortSheetRow port_sheet_rows_pad[] = {
    { SHROW_OPT, "pads" },
};
'''
WATCH = '''
static const struct PortWatchRowDef sAudio[] = {
    { PWROW_OPT,       "music_volume", "Music\\n", 0, 0 },
    { PWROW_BACK,      NULL, "Back\\n", 0, 0 },
};
static const struct PortWatchRowDef sHud[] = {
    { PWROW_OPT,       "always_crosshair", NULL, 0, 0 },
    { PWROW_XHAIR,     NULL, "Crosshair Colour\\n", 0, 0 },
};
'''
HELP_C = '{ "@reset_audio", "x" }, { "@reset_hud", "y" },'
OPTIONS = {'music_volume', 'stereo_pan', 'always_crosshair', 'mipmaps', 'pads'}
PAGES = {'sResetAudio': (['port_sheet_rows_audio'], ['sAudio']),
         'sResetHud': (['port_sheet_rows_hud'], ['sHud'])}


def errors(reset_c=RESET_C, folder=FOLDER, watch=WATCH, help_c=HELP_C):
    saved = reset.SECTION_PAGES
    reset.SECTION_PAGES = PAGES
    try:
        return reset.reset_errors(
            OPTIONS, reset.key_lists(reset_c),
            reset.page_keys(folder, placement.FOLDER_TABLE, placement.FOLDER_KEY, reset.FOLDER_XHAIR),
            reset.page_keys(watch, placement.WATCH_TABLE, placement.WATCH_KEY, reset.WATCH_XHAIR),
            help_c, reset_c)
    finally:
        reset.SECTION_PAGES = saved


class ResetSectionsTest(unittest.TestCase):
    def test_reads_lists_and_the_crosshair_row(self):
        # Arrange / act
        lists = reset.key_lists(RESET_C)

        # Assert
        self.assertEqual(lists['sResetHud'], ['always_crosshair', 'crosshair_color', 'mipmaps'])

    def test_accepts_sections_that_match_both_menus(self):
        self.assertEqual(errors(), [])

    def test_rejects_a_section_missing_a_key_its_page_shows(self):
        # Arrange: Audio forgets Stereo Pan
        reset_c = RESET_C.replace('"music_volume", "stereo_pan",', '"music_volume",')

        # Act / assert
        self.assertEqual(errors(reset_c=reset_c), ['sResetAudio leaves out stereo_pan, which its page shows'])

    def test_rejects_a_key_another_page_shows(self):
        reset_c = RESET_C.replace('"music_volume", "stereo_pan",', '"music_volume", "stereo_pan", "always_crosshair",')

        self.assertEqual(errors(reset_c=reset_c),
                         ['sResetAudio names always_crosshair, which another page shows '
                          '(port_sheet_rows_hud, sHud)'])

    def test_rejects_a_page_with_no_section(self):
        folder = FOLDER.replace('{ SHROW_OPT, "pads" },', '{ SHROW_OPT, "pads" }, { SHROW_OPT, "mipmaps" },')

        self.assertIn('port_sheet_rows_pad shows mipmaps but no reset section covers it', errors(folder=folder))

    def test_a_section_covers_the_pages_under_it(self):
        # Arrange: Stereo Pan has moved to a page of its own in the folder, under Audio; the watch shows both on Audio
        reset_c = RESET_C.replace('"music_volume", "stereo_pan",\n};',
                                  '"music_volume",\n};\nstatic const char *const sResetPan[] = { "stereo_pan" };')
        reset_c = reset_c.replace('RESET_KEYS(sResetAudio) },',
                                  'RESET_KEYS(sResetAudio), RESET_PAGES(PORT_RESET_PAN, PORT_RESET_ALL) },\n'
                                  '    [PORT_RESET_PAN] = { "Pan\\n", "@reset_audio", RESET_KEYS(sResetPan) },')
        folder = FOLDER.replace(' { SHROW_OPT, "stereo_pan" },\n};',
                                '\n};\nstatic const struct PortSheetRow port_sheet_rows_pan[] = {\n'
                                '    { SHROW_OPT, "stereo_pan" },\n};')
        PAGES['sResetPan'] = (['port_sheet_rows_pan'], [])

        # Act
        try:
            found = errors(reset_c=reset_c, folder=folder)
        finally:
            del PAGES['sResetPan']

        # Assert
        self.assertEqual(found, [])

    def test_rejects_a_missing_help_line(self):
        self.assertEqual(errors(help_c='{ "@reset_audio", "x" },'),
                         [f'@reset_hud: reset help line missing from {reset.HELP}'])

    def test_repository_sections_match_the_menus(self):
        self.assertEqual(reset.check(), [])

    def test_a_page_kept_for_the_sitting_needs_no_section(self):
        keys = reset.session_keys('TOGGLE("mpcheat_a", "[session]", "A\\n", X), TOGGLE("saved", "[display]", "S\\n", X)')
        self.assertEqual(keys, {'mpcheat_a'})
        for page, wanted in (({'mpcheat_a'}, 0), ({'mpcheat_a', 'saved'}, 1)):
            found = reset.reset_errors({'mpcheat_a', 'saved'}, {}, {'cheats': page}, {}, '', '', keys)
            self.assertEqual(len([e for e in found if 'no reset section covers' in e]), wanted)


if __name__ == '__main__':
    unittest.main()
