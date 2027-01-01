# FORK-103 — Reset Settings: everything, or one page, back to its defaults

**Status:** implemented on 2026-11-29 at the owner's request, after a design
discussion in which the owner chose both a reset row on every page and a
dedicated page, Reset All asking twice in both menus, and keeping Controllers
out of the reset. Windows build only; see Validation.

**Inherited behaviour:** Project Midas 1.0.2b already has a **RESET ALL** tab
on the folder's Port Options page (`front.c`), asking twice. It ran
`portOptResetDefaults` (`port_options.c`), which put every row of the option
table back to the default `portOptCaptureDefaults` read from the code just
before `midas.ini` is parsed (`video.c videoInit`), Classic Mode first. The
watch had no settings reset, and nothing reset a single page. Three faults:

- `crash_reporting` is read from the ini in `portCrashInit` (`main.c`) before
  the defaults are captured, so its "default" was the player's own choice;
  the reset left it alone only by accident.
- `[updates] mode` (FORK-095) is captured before its ini value loads, so the
  reset turned update checks back on for a player who had turned them off.
- `crosshair_color` is a string key outside the table and was never reset,
  though the HUD page shows it.

**Now:**

- `port/src/port_settings_reset.c` (`port/include/port_settings_reset.h`)
  holds one section a menu page: General Settings, HUD, Port Options,
  Multiplayer Options, the seven Iron Sights subsections (and Iron Sights,
  all seven), Video, Classic, Audio, Mouse and Keyboard, Controller and General
  Control Options, each the list of keys its page shows in both menus, and
  All (every table row and the crosshair colour). `portSettingsReset`
  sets each key to its captured default through `portOptSetValueQuiet`,
  live, Classic Mode first and raw as before, and saves once. Keys two pages
  share (`look_updown`, `smart_mouse_lock`) reset with either. `mipmaps`,
  one of Classic Mode's parts and on no page, belongs to Video. A `pad1_` key
  stands for the asking pad's own `padN_` key: Reset This Page on a
  controller's page resets that pad's rows; the Reset Settings page's
  Controller row and All reset all four pads' rows.
- Never reset (`sResetNever`): `crash_reporting` and `[updates] mode`, the
  player's consent to reports and to asking GitHub; `pads`, since putting it
  back can drop players. Binds, layouts, controller records, the window size
  and position, saves, profiles, suspend points, downloaded font and texture
  files and ini-only keys are not in the option table, so no reset reaches
  them. The per-player MP crosshair colours (`playerN_crosshair_color`), set
  on the multiplayer setup screen rather than an options page, are left too.
- `portOptResetDefaults` now calls the All reset, so upstream's RESET ALL tab
  gets the same exclusions; `port_options.c` also gains `portOptDefault`, the
  captured default of one row.
- Options folder (`src/game/front.c`): `SHROW_RESETPAGE` rows. Every settings
  page ends with **Reset This Page** (the Iron Sights page with **Reset All
  Iron Sights**); Iron Sights > System gains **Reset Settings**
  (`PORT_SHEET_IS_RESET`, `GE_MENU=zreset`), listing All Settings and every
  section by its page's name. A press opens the folder's Yes/No question,
  starting on No: "Reset Video?" once, "Reset All Settings?" and then "Are
  you sure?" for everything, as the RESET ALL tab already asked. After the
  reset the page is rebuilt on the same sheet page and Video's pending picks
  are dropped. Help lines: `@page_is_reset`, `@reset_page` and one
  `@reset_*` per section (`port_option_help.c`).
- Watch (`port_watchpages.c`): the same rows, `PWROW_ACTION` with arg
  `PWACT_RESET` (200) plus the section, on General Settings, HUD, Port
  Options, Video, Audio, Iron Sights and its seven subsections, both Control
  device pages and General Control Options; System gains **Reset Settings**
  (`PORTWATCH_IS_RESET`, appended after Updates, so the Control tab's
  `GE_WATCHPAGE` numbers move up one). The watch has no Multiplayer or
  Classic page, so those reset from its Reset Settings page. As with the bind
  page's Reset to Default, a press arms the row (**Confirm Reset**; for All,
  **Confirm Reset All**, then **Are You Sure?**) and the next press resets;
  leaving the page disarms it. The watch's General Settings row also resets
  Rare's look and aim options on the face, which are General Settings in the
  folder; their live values follow through `portPlayerOptsApply`.
- Input: the folder's question takes the D-pad, arrow keys or a pointer to
  pick and A, Enter, a click or a tap to answer; B or Esc cancels. Browser
  touch in menus sends cursor motion and A on a tap, which is all either
  menu needs. Nothing is unsupported.
- Everything in the table applies live, so no reset needs a restart. The
  heavier ones are those a player can already set live: Display Mode goes
  back to Borderless (a real mode switch), 3D Resolution and MSAA rebuild the
  frame buffers, Fonts reloads Original, Texture Pack unloads the pack (its
  files stay), Graphics returns to the Vibrant Look.
- Agreement: `scripts/port/settings_reset.py` fails when a page in either
  menu shows a key its section leaves out, a section names a key another page
  shows, a page with settings has no section, a section's help line is
  missing, or `sResetNever` names an unknown key. The pre-commit hook and the
  Windows workflow's tests step run it and `test_settings_reset.py`.
  `AGENTS.md` (Iron Sights settings) records the owner's exception for this
  row on upstream's pages.
- Known limits: the defaults are the code's. The browser launcher starts
  touch devices with Tone Mapping and Baked Lighting off
  (`web/src/browser-settings.ts`); a reset there turns them on. Runs with
  `GE_WINDOW` start Graphics off after the defaults are captured, so a reset
  in such a run turns it on. `videoWriteDefaultIni` still mixes the
  variables with written-in numbers, so the fresh `midas.ini` and the
  captured defaults are not compared by any check yet.

- Harness: `GE_MENU=zreset` opens the folder's Reset Settings page. On the
  watch, `GE_WATCHPAGE`'s sixth field (accept), on a button row with no
  step, now presses that row that many times, once (`options.c
  portWatchHarnessTick`), so a capture can show a reset armed or done.
  `portWatchPageEntered` disarms only a reset armed on another page, since
  that harness re-enters its page every tick.

**Validation:** on Windows, from this worktree's own build
(`worktree_build.py`, built from clean in 1 min 22 s), in isolated folders
under `build_win/reset-audit` (removed afterwards), with a 960x540 window:

- Folder, Reset Settings, `GE_CURSOR` on All Settings, `GE_AUTOBTN` A then
  L+A twice (with `crosshair_color=00FF00`, `music_volume=20`, `pads=2`,
  `crash_reporting=0`, `[updates] mode=off` in the ini): "Reset All
  Settings?" starting on No, then "Are you sure?", then the crosshair went
  back to Rare's red. This run used `GE_WINDOW`, which saves nothing, and
  the reset also switched the window to Borderless, the display default, so
  that run's ini was not read.
- Folder, System page 2 (`GE_SHEETPAGE=1`), Reset This Page, with saving on
  (no `GE_WINDOW`): one question, "Reset System?", the sheet stayed on page
  2/2, and `midas.ini` then held `fog=1`, `show_debug_pos=0`,
  `gun_glint=1`, `glass_reflections=1`, with `music_volume=20` (another
  page's) and `[diagnostics] crash_reporting=0` unchanged.
- Watch on Dam (`GE_WATCHPAGE=3,20,0,0,0,N`): the Reset Settings page lists
  every section; one press on All read **Confirm Reset All**, two **Are You
  Sure?**. System's Reset This Page read **Confirm Reset** after one press
  and after two Fog read ON, Debug Position OFF and Crash Reporting stayed
  OFF. The watch's All was not run to the end (it would switch the display
  mode).
- `python scripts/port/test_settings_reset.py` (7 tests) and
  `settings_reset.py` pass; deleting `rumble` from the Controller list makes
  the check fail naming it. `test_settings_placement.py` and
  `settings_placement.py` pass; `bun scripts/bright-builds-check.ts all`
  reports no findings; `lp64_overlays.py check --no-defects` and
  `lp64_casts.py check` pass. In the x86_64 container, `lp64_diagnostics.py
  gate` compiles `build/lp64/gate` (371 files) and `gate-video` (414) with
  0 failed and `narrowing --check` allows 0; `unprototyped --check` first
  flagged this change's `strncmp` (fixed by including `str.h`) and still
  fails only on `port_number_locale.c` (FORK-100, already failing on `main`
  at `001cdbd8`). The MinGW gate tree could not compile locally (no MinGW
  SDL headers in the local image), so CI is its first run.
- Review gallery regenerated with this build (`hand_gallery.py generate
  --executable`, 37 s): 0 changed image cells; only `index.html` and
  `manifest.json` changed.
- Not run: the browser build (touch), Linux and macOS builds, the watch's
  Reset All to completion, a Controller page reset with a pad attached.
  No benchmark: the change adds one menu row a page and no render pass,
  shader, texture or per-frame build; no late load: it loads nothing.

**On the `upstream-1.1.0` branch (FORK-148, UPS-005 Task 2, 2026-12-30):**
Video's reset section has upstream's HD Font (`hd_font`), whose row is on the
Video page of both menus.

**Upstream 1.1.0's controller rows (on the `upstream-1.1.0` branch since
2026-12-30, FORK-148):** the Controller section also holds the gyro,
touchpad, light, rumble strength, trigger rumble and upstream's Adaptive
Triggers rows, Mouse and Keyboard holds Mouse Acceleration, and General
Control Options holds Cutscene Actions and Steam Controller. A pad's own
rows reset for that pad only, as its other rows do.

On the `upstream-1.1.0` branch (FORK-148, UPS-007, 2026-12-31)
upstream's new option pages end with Reset This Page too: Tweaks and Fixes
in both menus, HD, Renderer, Haptics and Gyro in the Options folder. Each has
a section in `port/src/port_settings_reset.c` and a line on the Reset
Settings page. A section can take in the pages it opens: Port Options resets
Tweaks and Fixes with it, Video resets HD and Renderer, and Controller
resets Haptics and Gyro, for its own pad. A build lists only the pages it
has: no HD on Apple TV or in the browser, no Achievements without the
client. The folder's lists are read from `port/src/menu_sheet.c` now.
`test_settings_reset.py` has a case for a page under a section.

On the `upstream-1.1.0` branch (FORK-148, UPS-010, 2027-01-01) the
Multiplayer Options page's section lists upstream's rows, and the
multiplayer Cheats page has no section: its switches are `[session]` keys,
never saved and cleared when the game is closed, as the original's Cheats
page is. `settings_reset.py` lets a page of nothing but such keys go without
one (`session_keys`), and no finding is held back any more.
`test_settings_reset.py` covers it.
