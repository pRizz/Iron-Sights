# FORK-117 — What's New in the game: a notice after an update and a page of changes

**Status:** implemented on 2026-12-05 at the owner's request. A Windows build
was installed for the owner to play, and the owner then said to push it to
`main`. It was FORK-116 on its branch and FORK-116 was FORK-115: the
reinforcement records took FORK-115 on `main` first, so both were renumbered
when the branch was rebased. The owner asked for a
"What's New" call to action with a blue dot on the main screen after an
update, listing what changed since the player's last build from
`WHATS_NEW.md` (FORK-116). This reopens the update plan's "no release notes
inside the game" decision of 2026-11-28, which rested on the releases not
saying what changed; [the plan](../scripts/port/self_update_plan.md) records
that.

**Behaviour:**

- Every build carries `WHATS_NEW.md`'s lines. The `ge_buildinfo` target
  (`scripts/port/buildinfo.cmake`) runs `whats_new.py embed`, which writes
  `generated/port_whats_new_data.h` in the build tree: a
  `PORT_WHATS_NEW_DATE` for each day and a `PORT_WHATS_NEW_LINE` for each
  bullet without its bracketed inventory entries. The file is rewritten only
  when the list changes and is not committed. Because the game's fonts draw
  them, bullets must now be printable ASCII; the check refuses any other
  character.
- The game keeps a hash (FNV-1a, 32 bits) of every line it has shown in
  `Data/Saves/whats_new_seen.txt`, beside the saves so that an update keeps
  it. A line of the running build that the file lacks is new, however many
  builds the player skipped and whether the build came from the updater, a
  download or Steam; a line a late merge put under an old date counts too. A
  first start with no file records every line and shows nothing. The first
  start after an update from a build older than this feature has no file
  either: there the updater's confirmation (`portUpdateLegalScreen`) says so,
  and the newest day's lines are new.
- While lines are new and unread, the file-select screen shows **What's New**
  with a blue dot at its upper right, in the buttons' text size, inside the
  backdrop and above the folders. Putting the cursor on it and pressing A, Z
  or Start, clicking it, or tapping it opens the What's New page; PREVIOUS or
  B there returns to file select, and its OPTIONS tab opens the Options
  folder. Opening the page from either menu records the lines as shown, so
  the notice is gone from then on.
- **What's New** is the last row of Iron Sights > System in the Options
  folder (`PORT_SHEET_IS_WHATSNEW`, `GE_MENU=zwhatsnew`) and on the watch
  (`PORTWATCH_IS_WHATSNEW`, sub-page 21; the Control tab's pages moved up one
  to 22-25). The page starts with "New since your last build:" and those
  lines under their dates, then "Earlier:" and the rest, newest first. With
  nothing new it lists every line. It holds 78 rows (six folder pages of 13);
  a list that does not fit ends with "More: WHATS_NEW.md on GitHub". Lines
  are wrapped at 44 characters in the folder and 29 on the watch, and blank
  rows keep a change on one screen with its date. Dates and headings are in
  full ink and the changes in the lighter ink of a download page's
  description. The watch shows seven rows at a time with a **More (n of m)**
  button that turns to the next screen and wraps to the first, and Back.
- The page is text only: there is no button to open the full list in a
  browser, since the only URL opener is in the strict-tier About window
  (`port/fast3d/about.cpp`).
- Inputs: the notice is a click box like the file-select buttons (cursor and
  A from a keyboard, mouse, pad or a touch tap). The folder page turns with
  its NEXT and PREVIOUS tabs and B, as every text page does; the watch page
  has two rows, More and Back, reached with the watch's own up, down and
  select on every input. Nothing needs a control an input lacks.
- A comparison build (`GE_COMPARE`) reads no file and never shows the
  notice, so its pictures stay the same. A harness run (`GE_NOINISAVE` or
  `GE_WINDOW`) reads the file and never writes it. `GE_WHATSNEW=N` makes the
  newest N lines new for one run and writes nothing, for captures and for
  trying the notice in a build that was not updated.
- In the browser the record is one of the saved user files
  (`allowedUserPath`, `knownPaths`), so it persists with the saves, is part
  of a save backup, and a newly deployed build shows its lines as new.

**Cost:** the notice is one text string and six filled rows on the
file-select screen, drawn only while lines are unread; nothing is drawn or
computed in a mission. The record (about 1.5 KB for 138 lines) is read once,
on the file-select screen's first picture, and written on a first start and
when the page is first opened. It adds no asset, texture, shader or GL
object, so no benchmark or late-load audit was run.

**Shared hooks in upstream-owned files:** `src/game/front.c` gains the sheet
kind, its title, label, help key and `GE_MENU` letter, one System row, the
file-select draw call, click test and menu change, the return to file select
in `portSheetLeave`, the call that records the page as shown in
`portSheetBuild`, the ink rule for the page's rows, and no blank row after a
page with no buttons. `port/src/port_watchpages.c` gains the page, its rows'
text and ink, and its action.

**Sources:** [the list and record](../port/src/port_whats_new.c),
[its header](../port/include/port_whats_new.h),
[the notice](../port/src/port_whats_new_ui.c),
[its header](../port/include/port_whats_new_ui.h), `src/game/front.c`,
`port/src/port_watchpages.c`, `port/include/port_watchpages.h`,
`port/include/port_download_page.h`, `port/src/port_option_help.c`
(`@page_is_whatsnew`), `port/src/port_update_startup.c`,
[the tool](../scripts/port/whats_new.py), `scripts/port/buildinfo.cmake`,
`CMakeLists.txt`, `web/src/backup.ts`, `web/src/persistent-files.ts`,
[the harness](../scripts/port/test_whats_new_game.sh) and
[its driver](../scripts/port/test_whats_new_game.c).

**Validation (2026-12-05, Windows; nothing here ran on a player's updated
install, in a browser or with a pad or touch screen):**

- `bash scripts/port/test_whats_new_game.sh` passes at 32 and 64 bits in the
  `goldeneye` container. It builds `port_whats_new.c` against lists of its own
  and checks a first start (nothing new, the record written with a hash a
  line, `Data/Saves` made), the next build (three added lines new, one of
  them under an old date, until the page is opened; five hashes then), no row
  wider than 44 or 29 characters with a word longer than a row, an update
  with no record (the newest day's two lines), `GE_NOINISAVE` and
  `GE_WHATSNEW` (nothing written), a 90-line list (78 rows at most, the
  closing "More" line, 2 to 12 watch screens, no date left at a screen's
  foot), and the repository's own list (138 lines, none new, no folder page
  cutting a change or parting it from its date). CI's tests step runs it.
- `python scripts/port/test_whats_new.py` passes its 22 tests (the
  generator's escaping, the dropped brackets, the ASCII rule) and
  `whats_new.py` passes on the file. `test_harness_widths.sh` and
  `test_startup_stamp.sh` pass in the container; `settings_placement.py`,
  `settings_reset.py` and their tests, `bun scripts/bright-builds-check.ts
  all` (no findings), `lp64_casts.py check` and `lp64_overlays.py check
  --no-defects` (exit 0) pass on the host; `bun test src/backup.test.ts`
  passes its 40 tests.
- The 64-bit gate in the container: `lp64_diagnostics.py gate` compiled 387,
  430 and 428 files of `build/lp64/gate`, `gate-video` and `gate-mingw` with
  none failing; `narrowing --check` (0), `unprototyped --check` (3, all
  allowed) and `lp64_pointer_types.py check` (121 types) pass.
- Captures from this worktree's 32-bit Windows build, hidden and silent
  (`GE_WINDOW`, so no record was written), read by eye: file select with
  `GE_WHATSNEW=3` shows the notice inside the backdrop, above the folders,
  ending where Exit Game does; with no record it shows none; with a record
  holding no hashes it shows it. With the cursor parked on it, a replayed A
  press opened the page, and a replayed B returned to file select with the
  notice gone. `GE_MENU=zwhatsnew` shows "New since your last build:", the
  dates in full ink and the changes lighter, 1/6 to 6/6, the last page
  ending "More: WHATS_NEW.md on GitHub"; System's second page lists What's
  New above Reset This Page. On Dam the watch's page (`GE_WATCHPAGE=3,21`)
  shows seven rows, **More (1 of 11)** and Back.
- Not run: the browser build, a real update through the updater (the
  after-update path is covered by the harness's driver only), a pad, a touch
  screen, `test_distribution.py`'s Linux bundling test, which fails on this
  Windows host in code this change does not touch (its other 37 pass or
  skip), and the review gallery's CI check.
