# FORK-138 — The system's hand pointer over a row that opens the web browser

**Status:** implemented on 2026-12-23 at the owner's request, after
[FORK-136](FORK-136.md)'s links to RetroAchievements' site. Built for
Windows. Its rule is checked by a harness; the pointer itself can be seen
only in a window that has the keys, so no session saw it. The owner had
the build of `22c3d411` installed as the main game and, asked whether the
hand looked right, said to push it. Linux and macOS take the same path
and were not run.

**Inherited behaviour:** upstream's menus draw the game's own red reticle
(`frontDrawCursor`, and the watch's quarter-size copy of it) wherever the
cursor is, and have nothing that opens a web browser. The fork's mouse
support hides the system's pointer over the window while the mouse feature
is on and reads its place into that cursor each poll (`input_pc.c`), so
the reticle was the only pointer over every row, including the fork's rows
that open the system's browser.

**Now:** where a press would open the system's web browser, the reticle is
left out and the system's own hand pointer, the one a web browser shows
over a link, stands exactly where it would be drawn
(`SDL_SYSTEM_CURSOR_HAND`). No setting.

- **The rows**, in the Options folder and on the watch:
  - What's New's **Full list on GitHub** ([FORK-117](FORK-117.md));
  - the Updates page's first button while it reads **Open Release Page**
    ([FORK-095](FORK-095.md)), not while it checks or installs;
  - **View on RetroAchievements** while a set is loaded, and, in the
    folder, each **achievement's title** on a group's page (FORK-136; in
    no release yet).
  About / Build Info is not one: it opens the system's own dialog, whose
  links have the system's pointer already.
- **When the hand is up** (`portLinkPointerWanted`,
  `port/src/port_link_pointer.c`, pure): the mouse feature is on, the
  pointer is free, the window has the keys and the pointer is within it,
  and the menu said within the last 250 ms that its cursor is on such a
  row. Only then is the system's pointer where the reticle is. Otherwise
  the reticle is drawn as before:
  - with the mouse feature off, where the reticle is the stick's and the
    system's arrow is somewhere else;
  - while the pointer is captured (without Smart Mouse Lock a click in the
    window captures it, in menus too), since a captured pointer is hidden
    and held;
  - while another window has the keys, or the pointer is off the window;
  - in a hidden window, so every harness picture still shows the reticle.
- **Keyboard and controller:** moving the cursor onto such a row from the
  keyboard or a controller moves the system's pointer there too, as it
  always did while the mouse feature is on, so the hand shows there as
  well. A press does what it did.
- **How it is done.** The menu that knows says each frame whether its
  cursor is on such a row (`portInputLinkPointer`): the folder from the
  row under the cursor (`portSheetOverLink`, `src/game/front.c`; never
  under the keyboard, a question, an open list or a key capture, never a
  greyed row), the watch from the row its mouse layer found under the
  pointer that tick (`portWatchRowOpensBrowser`,
  `port/src/port_watchpages.c`). Each poll of the mouse
  (`inputLinkPointerPoll`, `port/src/input_pc.c`) asks the rule, sets
  the hand or the arrow, and shows the pointer in place of hiding it. The
  call returns whether the hand is up, and the menu leaves its reticle out
  then, so for one frame at each end both or neither may be seen. A menu
  that closes says nothing more; the 250 ms hold then puts the reticle's
  place back to the hidden arrow.
- **Hooks in shared files:** `frontDrawCursor` (upstream's, in
  `src/game/front.c`) asks first and returns without drawing while the
  hand is up; the sheet's draw sets `port_front_over_link` before it; the
  watch's cursor draw and its mouse tick (`src/game/options.c`) do the
  same with `sPortWatchOverLink`. `port/src/libultra_shim.c` has the
  answer for a build with no window (never the hand).
  `port_update_page.c` says whether its button opens the release page
  (`portUpdatesActionOpensBrowser`), and `port_ra_menu.c` whether View on
  RetroAchievements would ask a browser (`portRaMenuSiteIsLink`).
- **Not done, deliberately:**
  - **The browser build.** Its menus' pointer is the page's, under the
    web shell's own rules for the canvas, and a touch has no pointer; it
    keeps the reticle (`__EMSCRIPTEN__`). Not tried there.
  - **Apple TV:** no pointer and no browser.
  - **macOS** takes the same path, and the window server's hide count is
    told not to hide the pointer while the hand is up
    (`inputMacPointerUpdate`), but it was not run on a Mac.
- **Cost:** no triangle or draw call is added; while the hand is up the
  reticle's one textured rectangle is not drawn. Each poll adds one
  `SDL_GetWindowFlags` and one `SDL_GetTicks`, neither a question to the
  GL driver, and the pointer is set only when it changes. Nothing was
  timed.

**Sources:** `port/include/port_link_pointer.h`,
`port/src/port_link_pointer.c`, `port/src/input_pc.c`,
`port/src/libultra_shim.c`, `src/game/front.c`, `src/game/options.c`,
`port/src/port_watchpages.c`, `port/src/port_update_page.c`,
`port/include/port_update_ui.h`, `port/src/port_ra_menu.c`,
`port/include/port_ra_menu.h`, `scripts/port/test_link_pointer.c`,
`scripts/port/test_link_pointer.sh`,
`.github/workflows/windows-release.yml`.

**Validation:**

- `bash scripts/port/test_link_pointer.sh` passes at 32 and 64 bits: the
  hand with everything it needs, each of the five things taken away, the
  menus' word gone stale at the hold and long after, and the clock's
  wrap. `test_harness_widths.sh` passes with the new harness named in the
  Windows release workflow's tests step.
- A hidden picture of the test build against the stand-in server, a
  group's page with the cursor parked on an achievement's title
  (`GE_CURSOR=150,80`): the reticle is drawn as before, since a hidden
  window has no keys. `scripts/port/ra_stub_server.py` passes over its
  four runs.
- `test_ra_client.sh`, `test_update.sh`, `test_save_widths.sh` and
  `test_inputrec_headless.sh`, which compile the touched files, pass.
  The new files pass the clang syntax check with `-Wall -Wextra -Werror`
  (emsdk 6.0.13).
- The 64-bit gate in the goldeneye image: CI's three trees compiled 404,
  455 and 453 files with none failed, no narrowing, the 3 allowed
  unprototyped calls and 121 pointer-only types; the two trees with
  `GE_RETROACHIEVEMENTS` and `GE_RA_STUDY` on compiled 501 and 499 with
  none failed, no narrowing and only the two allowed unprototyped calls.
  `lp64_casts.py check` (24 allowed), `lp64_overlays.py check
  --no-defects` and `test_lp64_overlays.py` pass.
- The Windows build has no warning with `GE_RETROACHIEVEMENTS` off, on,
  and on with the test switch.
- **Not seen from a session:** the hand itself, on any row, in either
  menu. A game picture does not hold the system's pointer, and it comes
  up only in a window that has the keys.
- **The owner's look (2026-12-23):** on the installed Windows build of
  `22c3d411` the owner approved the push when asked whether the hand
  looked right. Which rows and which of the two menus were tried was not
  said.
