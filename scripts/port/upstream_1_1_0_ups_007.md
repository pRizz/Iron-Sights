# UPS-007: Upstream's Menus and options commit

The eighth milestone of the
[upstream 1.1.0 merge plan](upstream_1_1_0_merge_plan.md) (FORK-148):
upstream's commit `d3a70df8`, "Menus and options: new option and watch
pages", on the `upstream-1.1.0` branch. It follows
[UPS-006](upstream_1_1_0_ups_006.md).

**Status:** accepted on 2026-12-31 with its recommendations, and done on the
branch the same day, with the owner's play
([What was done](#what-was-done)). The plan was measured with a trial merge
in a throwaway worktree, since removed.

**What the measuring found** ([What was measured](#what-was-measured)): the
merge itself is small, with four conflicted files. The work is in what the
branch has carried since UPS-002: the old menu code, 15,500 lines of it,
with the fork's own pages inside. This stage moves the fork's pages and
rows onto upstream's new menu files and deletes the old code, all but the
multiplayer set-up. Most of the functions settle by themselves, and none of
upstream's later commits touches the six new files again, so it is done
once.

## What the stage does

- **Takes upstream's menu files:** the Options folder's pages, the watch's
  pages, the mouse on the watch, the player options panels, the question
  box and the on-screen keyboard.
- **Puts the fork's menus on them:** the Iron Sights pages, Achievements,
  the download and update pages, Reset Settings, What's New, editing a
  number in place, links, the touch behaviour and the keyboard's typing and
  paste.
- **Brings the folder's new pages:** Tweaks, Fixes, Gyro Aiming, Haptics
  and Lights, HD and Renderer. With them the controller settings of UPS-006
  are in both menus and show their help text.
- **Takes License to Kill and Dark LTK** as rows on a mission's difficulty
  page, off until a player turns them on.
- **Settles Skip Intro's page** and the first part of the open question
  about achievements ([decisions 1 and 3](#decisions)).
- **Deletes the carried menu code** except the multiplayer set-up, which
  waits for UPS-010.
- **Keeps every platform building.**

It publishes nothing. Upstream's multiplayer set-up, its Cheats page and
its Co-Op screens come with later commits.

## What was measured

On 2026-12-31, the branch at `1e933081` against `d3a70df8`.

**The commit** changes 24 files, with 11,811 lines added and 529 removed.
10,696 of the added lines are six new files under `port/src/`:
`menu_sheet.c` (the folder's pages, 4,936), `menu_watch.c`,
`menu_ppo.c` (player options), `menu_watchmouse.c`, `menu_osk.c` (the
keyboard) and `menu_dialog.c`. The three later commits change `front.c`,
`options.c`, `port_options.c` and `port_watchpages.c` again, and none of the
six.

**Four files conflict:**

| File | Places | What meets |
|---|---:|---|
| `src/game/front.c` | 4 | the cursor over a link and under a question box; a debug print; the difficulty page's rows and highlight |
| `port/src/port_option_help.c` | 5 | help text of both sides |
| `port/src/port_pending.c` | 3 | stand-ins the branch had changed or taken out |
| `tools/midas_ini_help.txt` | 12 | help text of both sides |

**What the branch carries.** `ups_menus_front.c` (11,689 lines) and
`ups_menus_options.c` (3,829) hold the old menus. The
[put-back ledger](upstream_putback.tsv) lists 194 of the fork's changes in
them: 79 belong in `menu_sheet.c`, 37 in `menu_osk.c`, 46 are tables and
declarations, and 32 are spread over the rest. The branch's own commits
since UPS-002 changed the two files as well, and those changes are not in
the ledger.

**How much settles by itself.** Each of the 223 functions of upstream's six
files was merged three ways by itself: the baseline's, the carried one and
upstream's.

| | Functions |
|---|---:|
| New from upstream | 25 |
| The fork never changed it | 146 |
| Only the fork changed it | 12 |
| Both changed it, and it merges | 24 |
| Both changed it, and it conflicts | 14 (22 places) |
| In neither carried file | 2 |

The conflicts are in the page builder, its input and drawing, a few row
helpers, one in player options, and the keyboard. Another 37 functions,
504 lines, are the fork's alone and have to find a place.

**The trial.** With the conflicts settled roughly and the replaced functions
cut from the carried file:

- The 24 changed or new files compile for 32-bit Windows.
- No menu function is missing. Eleven are defined twice: ten stand-ins the
  carried set-up already replaces, and one the trial's cut missed.
- **40 names of menu state are defined on both sides:** which page is up,
  its rows, the open list, the keyboard's text. Left like that the game
  compiles, and the two copies silently disagree. The set-up that stays
  carried has to use upstream's.
- Nothing was linked or run, and no 64-bit tree was compiled.
- The placement, reset, fair-play, pool-stress and option-owner checks run.
  They still hold back the three findings kept for this stage.
  `test_tvos_menu_rows.py` still fails its two cases, because it reads the
  carried tables.

**What stays carried.** The multiplayer set-up, 66 functions and 1,849
lines, comes from upstream as `menu_mpsetup.c` with UPS-010. Until then
upstream's commit has do-nothing stand-ins for it.

**The difficulty page has new rows from both sides.** Upstream's License to
Kill and Dark LTK are the 007 mode with its sliders at fixed values. When
the setting LTK Difficulties is on and a mission's 007 is unlocked, the
page shows six rows, 22 units apart where the original has 30, with 007
last. Upstream also draws each difficulty's best time beside its tick. The
fork has its own times there already, two columns with a record card
(FORK-098), a cheat badge under a row, and Reinforcements and Headshots
Only on one line at the foot (FORK-081, FORK-083). With six rows the times
no longer sit beside their rows, the badge has no room, and the last row
meets the line at the foot by about 8 units. With four rows nothing meets.

**The on-screen keyboard is one keyboard, grown twice.** Upstream added a
number pad for addresses, longer text for chat, and a mouse cursor that
stays visible over the keys. The fork added typing from the start with a
real keyboard, paste, hidden passwords, and the phone's own keyboard in a
browser (FORK-142, FORK-136). They do not contradict each other.

## Decisions

The first three are the owner's to look at closely. The rest are recorded
so that they can be refused.

1. **Skip Intro's page: Tweaks, upstream's place.** *Recommended.* The row
   leaves Iron Sights > System in both menus. Upstream has the setting now,
   and the fork's rule is that an upstream setting stays where upstream put
   it. The saved setting is not touched. The other choices are to keep the
   row on Iron Sights only, which means editing two of upstream's tables at
   every later merge, or to show it in both places.
2. **The difficulty page: the fork's times stay, and License to Kill and
   Dark LTK join them.** *Recommended.* Upstream's own times are not drawn,
   since
   the fork shows them already. With six rows showing, the
   fork's times, badge and foot line move to fit; a preset's row shows its
   own best time and has no record card, because none is kept for it. With
   the setting off, as it starts, the page does not change at all.
3. **Achievements: none of this stage's settings pauses them.**
   *Recommended,* by the owner's rule of 2026-12-23 that a setting pauses
   when it plays the game for the player or makes a mission easier. License
   to Kill and Dark LTK make it harder. Cheat Hints only shows locked cheats
   greyed in the list. Skip Intro is outside a mission. This answers
   decision 8 of the merge plan for these three; the multiplayer Cheats
   page is asked with UPS-010, and the rest of Tweaks and Fixes, some of
   which do change play, with UPS-008,
   the gameplay stage.
4. **One keyboard with both sides' features,** upstream's file with the
   fork's additions on it.
5. **The fork's menu places stay:** Iron Sights as the folder's fourth row,
   Achievements after it, the Classic page under Audio Visual, and Reset
   This Page at the end of every page, upstream's new ones included.
6. **The multiplayer set-up stays carried until UPS-010,** in one smaller
   file that uses upstream's menu state and keeps none of its own. The
   Multiplayer Options page keeps the fork's rows until then.
7. **Rows appear only where they do something,** as in UPS-006: the
   Renderer page has no HDR rows while the Vulkan renderer is off, HD Font
   is hidden on Apple TV and in the browser, and the folder hides a pad's
   rows as the watch does. A row whose code comes later is greyed.
8. **Upstream's repairs in the same commit are taken:** the watch's page
   keys, angles that were cut to whole numbers in the inventory's 3D
   models, the watch's text colours, and larger music tables for modified
   cartridges.

## Tasks

1. **The merge.** `d3a70df8` with its four conflicts, upstream's six files
   as they are, and the carried front file cut to the multiplayer set-up on
   upstream's menu state. `ups_menus_options.c` goes. The 32-bit game
   builds, starts hidden, and a four-player match can still be set up.
2. **The folder's pages.** The fork's pages, rows and page behaviour on
   `menu_sheet.c`. Where a fork function stands by itself it goes into a
   fork file, called from upstream's through a small hook, so that later
   merges stay small.
3. **The keyboard, the question box, player options and the watch.** The
   fork's changes on the other five files.
4. **The difficulty page** (decision 2), with pictures of four and six rows,
   with and without records, a cheat badge and the record card.
5. **Settings and checks.** Skip Intro's row; reset sections and Reset This
   Page for the new pages; the held findings and `test_tvos_menu_rows.py`
   settled; the checks and harnesses that read the carried files pointed at
   upstream's. Each of the ledger's 194 rows, and each change the branch
   made to the carried files since UPS-002, is marked back, not needed, or
   waiting for UPS-010.
6. **Every page by every input.** A picture of every page of both menus
   before and after. Each page is walked by keyboard, mouse, pad and
   browser touch: confirm, back, step, scroll, bind and unbind.
7. **64 bits and the other platforms.** The gate over its three trees and
   its checks; the harnesses at both widths; the achievements' memory map,
   since `player.c`'s arrays are declared anew; the Mac, the Apple TV
   simulator, the browser with its touch and pause checks, both Linux
   widths and the aarch64 container; CI on the branch, started by hand.
8. **The owner's play and the record.** The Windows x64 play folder made
   anew with a short list, then the stage's record, the inventory, the
   status row, FORK-148 and what is left for UPS-008.

## What was done

On the branch in one merge commit, `bf307e85`.

**Task 1, the merge.** The four conflicts are settled and the 32-bit game
builds with no warning. The two carried menu files, 15,500 lines, are gone.
What stays is the multiplayer set-up in `src/game/ups_menus_mpsetup.c`, on
upstream's menu state, until UPS-010.

**Tasks 2 and 3, the pages, the keyboard and the watch.** The fork's pages
and rows are on upstream's six files. The hooks that stand by themselves are
in `port/src/port_front_hooks.c`. Three things came out of it:

- **The Achievements and Updates rows were missing** from the Options folder
  on the branch since UPS-002, with the pages behind them. The switches that
  build them were set for a list of files, and upstream had split those
  files. They are now set for the whole build. The comparison with the
  branch's own earlier game could not show it; the one with `main`'s game
  did, so later stages compare with `main`'s too.
- **Numbers:** upstream's pages now open a list of values for a number. On
  the fork's own pages a number keeps its slider in place (FORK-028).
- **Multiplayer Options:** each row had opened the Scenario list on the
  branch. The merge mends it.

**Task 4, the difficulty page.** As decided. With LTK Difficulties off the
page is the one from before, and with it on the six rows, the times, the
badge and the foot line fit. A pad opens and closes the record card on both.

**Task 5, settings and checks.** Skip Intro's row is on Port Options >
Tweaks in both menus. The settings checks pass, with one line still held:
the multiplayer Cheats page, which nothing opens before UPS-010. The ledger
reads 802 rows back, 44 not needed and 1 carried. A published `midas.ini` of
190 keys, 133 of its switches turned, was loaded and saved with nothing
lost. Four values changed, and the published game changes the same four,
since the save file holds them.
Reset This Page on the new Tweaks page, tried by pad, asks first, puts every
row back and saves it.

**Task 6, every page by every input.** All 33 pages of the folder were
pictured beside `main`'s: the fork's pages have the same rows, and
upstream's have upstream's new ones.

| Input | How it was tried |
|---|---|
| Pad | The made-up controller (FORK-149), before and after: the difficulty page, the watch with a rebind, the Options folder, Achievements, Account, Updates, System and the multiplayer set-up |
| Keyboard and mouse | In Chrome, since a hidden Windows game gets no keys: rebind, unbind, cancel, toggles, a slider, a set's name typed, corrected and saved; the mouse audits pass |
| Browser touch | The touch audits pass: lists, rebind and unbind, a slider, the 007 page, a weapon list, Player Options, a name by the phone's keyboard, Erase, the watch's arrows, saves |
| Text entry | A name by pad, keyboard and touch; a password by pad, hidden as it is typed; paste by its harness only |

Three of the touch audit's steps had been written against the old menu code
and were brought up to date; the audit can now run chosen steps alone.
Upstream's number pad for addresses is in the game, and nothing opens it
yet.

**Pictures and cost.** Of 19 pictures of missions, menus and the title, 12
are the same byte for byte as before the merge. Three show the title with its
build number. Archives was the same when repeated, and Cradle's two and the
four-player match differ as much between two runs of one build. The four menu pages counted draw 79 to 268 calls, none more
than on `main`.

**Task 7, 64 bits and the other platforms.** The gate compiles 454, 576 and
529 files with 0 failed and its other checks pass. All 75 harnesses pass at
both widths, the four of the achievements' memory map among them. One check
found a fault of this stage: the 64-bit comparison's settings profile still
listed Skip Intro as the fork's. It is mended.

| Platform | Result |
|---|---|
| Windows x64 | Builds |
| Mac | Builds; 73 harnesses pass, 2 skipped by name; mission smoke 20 of 20 |
| Apple TV simulator | Builds, starts, no ROM in the app; mission smoke 19 of 20 at 10,000 frames, twice. Frigate draws 29 pictures where the check asks for 30, as at UPS-005, and has no other fault |
| Browser | Builds; the pause check and the audits above pass; 320 unit tests pass |
| Linux x86_64 | Builds and starts; the stage and menu sets pass, 61 of 61 |
| Linux 32-bit | Builds and starts; the stage and menu sets pass, 61 of 61 |
| Linux aarch64 | The gate and its checks pass, with four harnesses; 38 cases match the Mac's game in state, pictures and sound (100 of 100 streams) |
| CI on the branch | Passes at `bf307e85`: gate, link, harnesses and the Mac's tests |

**Task 8, the play folder.** `build_win64\upstream-1.1.0-play` in the main
checkout has build 1463 of `bf307e85`. Only the program's files were
replaced; the owner's saves, settings and controller records there are
untouched. A copy of the folder starts and runs Dam hidden.

**The owner's play (2026-12-31).** The owner played build 1463 on Windows x64
and tried most of a list of six: both menus by pad and by mouse, the
difficulty page with LTK Difficulties on, a rebind, a typed and a pasted
name, Reset This Page, and a multiplayer set-up. All of what was tried
worked; which items were left out was not said. The play's log shows no
crash, failure or refusal. It covers the menus only: no mission was loaded in
the last run.

**Not checked:** how any of it feels on another platform; paste into the running
game; the menus on a real Mac, Apple TV or iPad. The Linux packages were not
rebuilt.

**Left for UPS-008:** whether the other Tweaks and Fixes pause achievements,
since some change play. **Left for UPS-010:** the carried set-up, the
multiplayer Cheats page, and Cheat Hints, which is greyed until then.

## Verification

- **Every page and row of both menus before the merge is there after it,**
  or is named with its reason: a list of rows is taken from the running
  game on both sides and compared.
- **Every setting** can be changed and saved from its row, and a
  `midas.ini` from the published game loads with nothing lost.
- **A mission's pictures** match the branch's from before the merge.
- **The four settings checks** pass with no line held that this stage could
  settle, and `test_tvos_menu_rows.py` passes.
- **The ledger** has no carried row but those for UPS-010.
- **Text entry:** a name, an address and a password by pad, keyboard and
  paste.
- **The 64-bit checks** pass, and every platform builds and passes its
  smoke checks.
- **No benchmark:** nothing new is drawn in a mission, and no pass or
  shader changes. The menus' draw calls are compared once.
- **The owner plays** on Windows x64: both menus by pad and by mouse, the
  difficulty page with LTK Difficulties on, a multiplayer set-up, and a
  setting they use often.

**What a session cannot check:** how the menus feel, and touch on a real
phone or iPad. The touch checks run in a browser on this laptop. The iPad
showed two faults in UPS-004 that only it could show, so a short sitting
there is worth having before the landing, with this stage's menus in it.

## Stops

The builder stops and asks the owner when:

- a page or setting of the fork's cannot be put on upstream's files without
  changing how it works for a player;
- a saved setting would be lost or change its meaning;
- the multiplayer set-up cannot work beside upstream's files before
  UPS-010;
- a page cannot be used by an input that could use it before;
- a sitting on the Mac, the Apple TV or the iPad turns out to be needed;
- any download is needed. None is expected.

## Estimate

Three to five working sessions, then the owner's play. It rests on the
trial, which compiled in one sitting, and on UPS-002's Tasks 6 to 8, which
put back a similar number of changes. It is larger than UPS-006, whose
tasks took one evening. The unknown is Task 6: the browser's touch controls
and the Apple TV's remote were written against the old menu code, and what
they need of the new one shows only when each page is walked.

## For the landing

- For players: the new pages, License to Kill and Dark LTK, Cheat Hints and
  the other new Tweaks and Fixes, the number pad, and Skip Intro's new place
  each get their `WHATS_NEW.md` line then.
- Menu paths in the README, the help text and other documents that name
  Iron Sights > System > Skip Intro change with it.
