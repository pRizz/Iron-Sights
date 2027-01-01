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
  backdrop and above the folders. The dot, 6 menu units across, is drawn
  with the renderer's feathered ellipse (`portHudEllipse`, the path the
  Headshots Only mark and the hit map use), so its edge is smooth at the
  window's resolution; it was six stacked fill rectangles, which scaled up
  as a stepped, pixelated disc (owner report, 2026-12-07). It is centred on
  the middle of the label's capitals (the W glyph's ink at the label's 0.8
  text scale, `noticeCapsMiddle`); it had been centred on `textMeasure`'s
  line height, which is unscaled and leaves room below the baseline, and a
  1920x1080 capture measured it 4.5 px (1.4 menu units) low. Captured again
  after the change, its centre is within 0.5 px of the lettering's. Its size,
  colour, left edge and click box are unchanged. No smoke benchmark was taken: the
  benchmark plays no menu, and the ellipse (a few dozen triangles) is drawn
  only on the file-select screen while lines are unread. Putting the cursor on it and pressing A, Z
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
  it ends with "That is every change so far." or, for a list that does not
  fit, "The full list has the rest." (until the button below it was
  "More: WHATS_NEW.md on GitHub"). Lines
  are wrapped at 44 characters in the folder and 29 on the watch, and blank
  rows keep a change on one screen with its date. Dates and headings are in
  full ink and the changes in the lighter ink of a download page's
  description. The watch shows seven rows at a time with a **More (n of m)**
  button that turns to the next screen and wraps to the first, and Back.
- **Full List on GitHub** (2026-12-05, at the owner's request: the page
  named GitHub and could not go there) is a button under the closing line
  of the folder page and a row between More and Back on the watch. A press
  opens `WHATS_NEW.md` on the repository's default branch in the player's
  web browser, where each change links to its inventory entry. The address
  is made from the one a build knows itself by, its releases address
  (`PORT_BUILD_DOWNLOADS_URL`, `https://github.com/OWNER/REPO/releases`),
  as `https://github.com/OWNER/REPO/blob/HEAD/WHATS_NEW.md`, so a fork's
  build opens the fork's list; anything that is not a GitHub repository's
  releases address makes no address, and `portAboutUrlAllowed` checks the
  result again. It is the newest list, not this build's: a build behind
  `main` shows changes it does not have yet. The earlier text of this entry
  said the page had no button because the only URL opener was in the
  strict-tier About window; the Updates page's Open Release Page (FORK-095)
  had since opened one from `port/src` with `SDL_OpenURL`, and this does
  the same.
  - The button's words then say what the press came to, until the page is
    opened again: **Opened in your browser**, **No browser could be
    opened** (the system refused, or a build with no window), or in a
    browser **Use the link on the page**. A full-screen game does not show
    the browser arriving behind it, so the words are the only sign there.
  - In the folder the closing line, a blank row and the button are kept on
    one screen: the text stops three rows short of the page's 78
    (`PORT_WHATS_NEW_SHEET_TAIL`) and blank rows move the closing line to
    the next screen when fewer than three rows are left. The watch's rows
    are its own, so its text is laid out as before.
  - In a browser the page does the opening (`Module.onOpenLink`,
    `web/src/open-link.ts`), because a browser opens a tab only on the
    player's own press and the game acts on a press a frame or more later.
    It calls `window.open`, cuts the new tab's `opener`, and tells the game
    whether the tab came. When the browser refuses, the page shows "Your
    browser did not open a new tab." with **Open the page on GitHub**, a
    real link, and a dismiss button, for 30 seconds, above the touch
    controls' surface so that a tap reaches it. Only an `https` address on
    `github.com` is opened or offered.
- Inputs: the notice is a click box like the file-select buttons (cursor and
  A from a keyboard, mouse, pad or a touch tap). The folder page turns with
  its NEXT and PREVIOUS tabs and B, as every text page does, and its button
  takes the cursor and A like a download page's; the watch page has three
  rows, More, Full List on GitHub and Back, reached with the watch's own up,
  down and select on every input. Nothing needs a control an input lacks.
  One input is left without the tab in a browser: a browser does not count
  a gamepad's button as the player's press, so there the button brings the
  page's link, which takes a mouse, a touch or the keyboard's Tab and
  Enter. A phone or tablet browser that refuses the tab after a tap gets
  the same link.
- A comparison build (`GE_COMPARE`) reads no file and never shows the
  notice, so its pictures stay the same. A harness run (`GE_NOINISAVE` or
  `GE_WINDOW`) reads the file and never writes it. `GE_WHATSNEW=N` makes the
  newest N lines new for one run and writes nothing, for captures and for
  trying the notice in a build that was not updated.
- In the browser the record is one of the saved user files
  (`allowedUserPath`, `knownPaths`), so it persists with the saves, is part
  of a save backup, and a newly deployed build shows its lines as new.

**Cost:** the notice is one text string and one filled circle on the
file-select screen, drawn only while lines are unread; nothing is drawn or
computed in a mission. The record (about 1.5 KB for 138 lines) is read once,
on the file-select screen's first picture, and written on a first start and
when the page is first opened. It adds no asset, texture, shader or GL
object, so no benchmark or late-load audit was run.

**Shared hooks in upstream-owned files:** `src/game/front.c` gains the sheet
kind, its title, label, help key and `GE_MENU` letter, one System row, the
file-select draw call, click test and menu change, the return to file select
in `portSheetLeave`, the call that records the page as shown in
`portSheetBuild` and the ink rule for the page's rows. The page's button is
an ordinary download page's first action (`action_label`, `primary_action`,
`help_get`), so the rule that left out the blank row for a page with no
buttons is gone again. `port/src/port_watchpages.c` gains the page, its rows'
text and ink, and its two actions (`PWACT_WHATSNEW`, `PWACT_WHATSNEW_OPEN`).

**Sources:** [the list and record](../port/src/port_whats_new.c),
[its header](../port/include/port_whats_new.h),
[the notice](../port/src/port_whats_new_ui.c),
[its header](../port/include/port_whats_new_ui.h), `src/game/front.c`,
`port/src/port_watchpages.c`, `port/include/port_watchpages.h`,
`port/include/port_download_page.h`, `port/src/port_option_help.c`
(`@page_is_whatsnew`, `@whatsnew_open`), `port/src/port_about.c`
(`portAboutUrlAllowed`), `web/src/open-link.ts` and
[its test](../web/src/open-link.test.ts), `web/src/engine.ts`,
`web/src/player.tsx`, `web/src/player.css`, `web/src/runtime-types.ts`,
[the browser audit](../web/tools/whats-new-link-audit.mjs),
`port/src/port_update_startup.c`,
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

**Validation of Full List on GitHub (2026-12-05, Windows; not tried on a
phone or tablet, with a pad, or on Linux or macOS). The build was installed
for the owner, who tried the button, said it works and said to push it:**

- `bash scripts/port/test_whats_new_game.sh` passes at 32 and 64 bits in the
  `goldeneye` container with its new cases: the closing line of the long
  list, of the repository's own and of lists of 1 to 40 two-row changes
  leaves two rows of its screen free on a page of at most 78; the button's
  words before a press, after each of the three results and after the page
  is opened again, one request to the opener a press, no second button and
  the help key; and the address from 12 inputs, of which only the two
  GitHub releases addresses make one and none overruns a 40-byte buffer.
  With the tail set to 1, the pad removed, the one-slash rule dropped, the
  character rule dropped or the reset removed, in a scratch copy, the
  harness failed each time.
- This worktree's 32-bit Windows build, hidden and silent (`GE_NOINISAVE`,
  so nothing was written), pictures read by eye: `GE_MENU=zwhatsnew` with
  `GE_SHEETPAGE=5` shows page 6/6 ending "The full list has the rest.", a
  blank row and the boxed **FULL LIST ON GITHUB**. With the cursor parked on
  it (`GE_CURSOR=137,279`) and A pressed for four polls (`GE_AUTOBTN`), the
  button reads **OPENED IN YOUR BROWSER** with its help line under it;
  `SDL_OpenURL` returned success, and whether a browser window came was not
  looked at. On Dam, with the watch opened by a replayed Start
  (`GE_INPUTPLAY`) and `GE_WATCHPAGE=3,21,8`, the page shows seven rows,
  **More (1 of 12)**, **Full List on GitHub** under the highlight and Back,
  with no scrolling.
- The browser build (`web_build.py video`, then `bun run build`) in headless
  Edge through Playwright, with the local ROM:
  `MIDAS_BROWSER=msedge node tools/whats-new-link-audit.mjs ROM` passes. It
  opens the page's last screen, puts the mouse on the button and reads the
  game's cursor there, and clicks: the browser's own rule let the tab open
  at `https://github.com/pRizz/Iron-Sights/blob/HEAD/WHATS_NEW.md` (answered
  by a stand-in page, so GitHub was not reached), its `opener` was null and
  the game was told 1. With `window.open` made to refuse, a second click
  told the game 2, the button read **USE THE LINK ON THE PAGE**, and the
  page's link had the address, `target="_blank"` and `noopener`; pressing it
  opened the tab and removed the notice. No page error. Playwright's
  Firefox would not start on this machine, so only Chromium's rule was
  seen; WebKit's, which the owner's tablet uses, was not.
- `bun test src/open-link.test.ts` passes its 5 tests (the tab cut off, a
  refused tab and a throwing `window.open` offered as a link, an `opener`
  that cannot be written, nine addresses that are not an `https` page on
  `github.com` neither opened nor offered); `bun run test` passes its 300
  and `bun run typecheck` passes.
- The 64-bit gate in the container: `lp64_diagnostics.py gate` compiled 390,
  433 and 431 files of `build/lp64/gate`, `gate-video` and `gate-mingw` with
  none failing; `narrowing --check` (0), `unprototyped --check` (3, all
  allowed) and `lp64_pointer_types.py check` (121 types) pass. The
  unprototyped check first refused a `strncmp` in `port_whats_new.c`, which
  the game's own `string.h` does not declare; it is a `memcmp` now. The
  harness and the browser audit were run again after that change; the
  hidden press of the Windows build was not, so as not to open the owner's
  browser twice.
- `test_harness_widths.sh` passes in the container; `settings_placement.py`,
  `settings_reset.py`, `test_whats_new.py` (29 tests), `whats_new.py`,
  `fork_inventory.py`, `bun scripts/bright-builds-check.ts all` (no
  findings), `lp64_casts.py check` and `lp64_overlays.py check --no-defects`
  (exit 0) pass on the host. The review gallery was regenerated from this
  worktree's build with 0 changed image cells and `hand_gallery.py verify`
  passes.

Since upstream 1.1.0 (FORK-148, UPS-002 Task 8) the notice's
drawing and click are back in upstream's file select (`src/game/front.c`),
and `port_whats_new_ui.c` calls SDL3: it includes `SDL3/SDL.h` after the
game's headers, since SDL3 brings `stdbool.h`, and `SDL_OpenURL` answers
true when the link opened. A hidden run drew the file select; the notice
itself was not seen in a run, and the page is in the carried menus. The
text above describes the game before it.
