# FORK-121 — Skip Intro: the game starts at the file select

**Status:** implemented on 2026-12-05 at the owner's request and checked as
listed under Validation. Built in this worktree's own `build_win` and
installed in the main one for the owner to try; the owner then asked for it
to be committed and pushed, and whether it was played first was not
recorded. The installed build differs from the one the runs below used only
in the row's help line and the day's `WHATS_NEW.md` line. It was FORK-120
until the sync before the commit: the browser frame pacing took that number
on `main` first.

**Before (inherited):** a launch plays the legal screen (4 seconds, which no
press ends the first time), the Nintendo logo (501 ticks, about 8 seconds),
the Rareware logo, the gun barrel with the theme and the GoldenEye logo (3
seconds), then the cast and the demos if nothing was pressed. In that first
pass a press moves on by one screen only; in later passes, which the file
select starts after 30 idle seconds, one press on any of them returns to the
file select.

**Now:** with **Skip Intro** on, the legal screen shown as the game starts
leaves for the file select when its 4 seconds are up, and a press ends it
sooner. The Nintendo and Rareware logos, the gun barrel and the GoldenEye
logo are not played. Off, the default, is the inherited launch.

- **Only the launch's pass.** `interface_menu00_legalscreen`
  (`src/game/front.c`) asks `portSkipIntroLeavesLegal`
  (`port/src/port_skip_intro.c`) each tick, passing
  `is_first_time_on_main_menu`, whether the screen's own time is up and
  whether player 1 pressed anything. When it answers yes the screen changes
  to `MENU_FILE_SELECT`, the change a press on a later pass's legal screen
  already makes, and `is_first_time_on_main_menu` is cleared as leaving the
  GoldenEye logo clears it. The idle loop from the file select therefore plays
  every screen as before, one press away from the file select, and still ends
  in the cast and the demos.
- **The legal screen stays.** It carries Rare's and Nintendo's notice and the
  fork's build lines; its setup validates the saves and reapplies the music
  volume; and the updater (FORK-095) takes a drawn legal screen as the proof
  that a newly installed build started, and holds it while an Automatic
  update runs at launch. That hold still returns first, so the press that
  cancels a launch's update does not also end the screen.
- **A press counts once the screen has been drawn.**
  `portStartupAttribution` (`port/src/port_startup.c`), which draws the
  screen's text and tells the updater, also calls `portSkipIntroLegalDrawn`;
  until then only the 4 seconds end the screen. A press held from before the
  window opened cannot take a new build past its proof.
- **The no-controller screen keeps its turn:** with no controller on the
  first legal screen the inherited code runs unchanged.
- **Which pad is player 1.** The first pad to press anything during the intro
  takes slot 1 (`portInputP1ClaimWindow`, `port/src/input_pc.c`). With Skip
  Intro on, the intro is the legal screen alone, so that window is at most
  its 4 seconds; the press that ends the screen is also a claim. A pad that
  presses nothing by then keeps the slot it was given, as it does when the
  whole intro passes untouched.
- **Read at the start.** Changing the row during play changes the next
  launch.
- **Input.** The press is any button of player 1
  (`joyGetButtonsPressedThisFrame(PLAYER_1, ANY_BUTTON)`), the test the later
  passes' legal screen already uses: a key or mouse button bound to a button,
  a pad button, or a browser tap (A). The screen draws no prompt.
- **Not in the comparison's `all` profile**
  (`scripts/port/lp64_equiv_profile.py`, `EXCLUDED`): the cases' frames and
  pinned ticks were measured through the whole intro.
- **Not built:** a launch without the legal screen (the updater's proof and
  hold, the save check and the credits would have to move), and a third
  value that keeps the gun barrel and skips only the two logos. The mission
  intro cameras are another thing and already end at a button.

**Setting:** `[display] skip_intro`, default 0 (`PORT_SKIP_INTRO_DEFAULT`),
a toggle named **Skip Intro** under Iron Sights > System in the
Options folder (`port_sheet_rows_is_system`, `src/game/front.c`) and on the
watch (`sIsSystem`, `port/src/port_watchpages.c`), after Debug Position.
Reset This Page and Reset Settings put it back (`sResetIsSystem`,
`port/src/port_settings_reset.c`). Help: `port/src/port_option_help.c` and
`tools/midas_ini_help.txt`; a new `midas.ini` lists it
(`port/src/video.c`).

**Source:** `port/include/port_skip_intro.h` (the rules),
`port/src/port_skip_intro.c`, the hook and the row in `src/game/front.c`,
`port/src/port_startup.c`, the option row in `port/src/port_options.c` and
its get and set in `port/src/joy_port.c`.

**Validation (2026-12-05):**

- `scripts/port/test_skip_intro.c` (new, included by `test_noclip.c` and run
  by `test_ads.sh`): the default and the toggle row; off never leaves; on
  leaves at the time, and at a press only after the screen was drawn; a later
  pass never leaves. `test_ads.sh` and `test_startup_stamp.sh` (which stubs
  `portSkipIntroLegalDrawn`) passed at 32 and 64 bits in the `goldeneye`
  container; `test_lp64_equiv.py` (15 tests) and `test_harness_widths.sh`
  passed there.
- `settings_placement.py`, `settings_reset.py` and their tests,
  `lp64_casts.py check` (24 casts, all allowed) and `lp64_overlays.py check
  --no-defects` (1,661 sites, all reviewed) passed on the host.
- CI's 64-bit lines in the `goldeneye` container: `lp64_diagnostics.py gate`
  compiled 389, 432 and 430 files of `build/lp64/gate`, `gate-video` and
  `gate-mingw` with none failing; `narrowing --check` (0), `unprototyped
  --check` (3, all allowed) and `lp64_pointer_types.py check` (121 types)
  passed; `lp64_lto.py check` over the `lto` and `lto-video` trees found the
  15 allowed mismatches and no other.
- Seven runs of this worktree's Windows build (build 784-20261205, commit
  `4bda88bc2`, modified), each hidden and silent in its own folder: 640 by
  480 windowed, `tickhz=60`, `maxfps=60`, `render_thread=0`, `GE_NOINPUT=1`,
  `[updates] mode=off`, a screenshot every 60 pictures (120 in the last
  three), read by eye. The press is `GE_AUTOBTN=0x8000,90,98` (A for pad
  polls 90 to 98).

  | Skip Intro | Input | Pictures | Seen |
  | --- | --- | --- | --- |
  | off | none | 420 | legal screen at 60 to 240, Nintendo logo at 300 and 360 |
  | off | A at poll 90 | 420 | the same: the press does nothing |
  | on | none | 420 | legal screen at 60 to 240, file select at 300 and 360 |
  | on | A at poll 90 | 420 | legal screen at 60, file select from 120 |
  | on | none | 2,760 | file select from 360 to 1,920, legal screen at 2,160 and 2,280, Nintendo logo from 2,400 |
  | off | A tapped from poll 260 | 1,200 | the inherited launch pressed through to the file select |
  | on | none | 600 | file select, as above |

- **Late loads.** The last two runs had `Data/shaders_base.txt` beside the
  game, as a shipped build does. The inherited launch pressed through logged
  two late loads in the front end, the gun barrel's `CdjbondZ` (3.1 ms) and
  the file select's `PwalletbondZ` (20.7 ms); Skip Intro logged the second
  only (19.9 ms), at the same change of screen. It adds none. (The first
  five runs had no shader list and so compiled their shaders at first use,
  with the setting on or off.)
- **Render performance:** nothing drawn or computed in play changes (one
  flag set a legal-screen picture, one test a legal-screen tick), so no
  benchmark was run.
- **Hand gallery:** `port/src/joy_port.c` is a strict-tier input, so the
  gallery was regenerated from this worktree's build after the sync with
  `main`: 108 cells and 38 icons, no image cell changed. `test_ads.sh`,
  `test_startup_stamp.sh`, `test_lp64_equiv.py` and the cast and overlay
  checks were run again on the synced tree and passed; the 64-bit gate and
  the seven runs were not repeated (the sync brought only browser sources and
  an `__EMSCRIPTEN__` branch of `port/src/pcsched.c`).

**On the `upstream-1.1.0` branch (FORK-148, UPS-005 Task 1, 2026-12-30):**
upstream 1.1.0 has a `skip_intro` of its own in `port/src/video.c`, whose
table was asked first, so from UPS-002 until this change the setting did
nothing there. Its row is gone from that table, its `portSkipIntro()` answers
from `port_skip_intro.c`, and a new `midas.ini` lists the key after
`show_debug_pos`. Checked in hidden runs: with the setting on, frame 300 is
the file select where the build before showed the Nintendo logo, and with it
off the picture is the same as before.
`scripts/port/option_owners.py` (FORK-148) fails when upstream's code answers
a key of the fork's first. A fork file that only reads a setting's value back
(`raOption`, FORK-136) is not counted as answering it (UPS-008). Which page
of upstream's menus shows the row is the owner's, at UPS-007.

On the `upstream-1.1.0` branch (FORK-148, UPS-007, 2026-12-31) the
row is on upstream's page, Port Options > Tweaks, in both menus, and gone
from Iron Sights > System (owner decision, with UPS-007's plan). The saved
setting, its default and its code are as before. Reset This Page on Tweaks
puts it back to its default, not the one on System. The text above gives
`main`'s menu path.
