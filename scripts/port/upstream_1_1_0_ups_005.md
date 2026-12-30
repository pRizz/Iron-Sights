# UPS-005: Upstream's Rendering commit

The sixth milestone of the
[upstream 1.1.0 merge plan](upstream_1_1_0_merge_plan.md) (FORK-148):
upstream's commit `172bc0d3`, "Rendering: Vulkan, HDR, HD Font", on the
`upstream-1.1.0` branch. It follows [UPS-004](upstream_1_1_0_ups_004.md),
which left every platform the fork ships building and played on SDL3.

**Status:** accepted by the owner on 2026-12-30 with its recommendations.
Done on the branch the same day: all eight tasks
([Tasks 1 and 2](#tasks-1-and-2-done), [Tasks 3 and 4](#tasks-3-and-4-done),
[Tasks 5 to 7](#tasks-5-to-7-done), [Task 8](#task-8-done)), with the
owner's play on Windows x64. The plan below was measured in a throwaway
worktree, since removed.

**What the measuring found** ([What was measured](#what-was-measured)): this
is a small merge. Six files conflict, and a trial of it built at 32 and at
64 bits the same day. Most of its 11,000 lines are the Vulkan renderer,
which the fork builds off, a font library and documents. What needs
settling is where both sides built the same thing: two font systems, two
owners of two settings, and a table of 123 new settings most of whose
features come in later commits. Two of the fork's settings, Skip Intro and
HDR Paper White, already misbehave on the branch because of this.

## What the stage does

- **Takes HD Font:** the player's own font files in place of the
  cartridge's letters, beside the fork's Fonts setting
  ([decision 1](#decisions)).
- **Takes the Vulkan renderer's sources and builds them nowhere,** as the
  merge plan decided (its decision 5). Upstream's HDR belongs to that
  renderer, so the fork's HDR Output stays the only HDR.
- **Takes upstream's drawing changes:** cut-outs such as fences drawn
  straight away from the room cache, and glass kept together with the
  bullet holes on it, so that the holes do not flicker.
- **Takes VSync's two new choices,** Adaptive and VRR, where a platform can
  do them.
- **Gives each shared setting one owner,** which mends Skip Intro and HDR
  Paper White on the branch.
- **Keeps every platform building:** Windows and Linux at both widths, the
  Mac, Apple TV, the browser and the aarch64 container.

It publishes nothing, does not try the Vulkan renderer, and does not take
upstream's next commit.

## What was measured

On 2026-12-30, with the branch at `b89c4850`, on the Windows laptop.

**The merge.** Upstream's commit changes 31 files. Six conflict:

| File | What meets | Settled as |
|---|---|---|
| `.github/workflows/main.yml` | Upstream's workflow, which the fork deleted | Stays deleted |
| `port/fast3d/gfx_cc.cpp` | The line of the cut-outs, on the branch since UPS-004 (FORK-057) | One copy |
| `port/src/port_options.c` | HD Font's row beside the fork's display rows | Both, but for the shared keys below |
| `port/src/port_watchpages.c` | Upstream's three Vulkan rows beside Reset This Page | Both; the three compile only with `GE_GPU` |
| `src/game/bg.c` | A guard upstream removed around the fork's near-depth tag (FORK-101) | The tag without the guard |
| `src/game/textrelated.c` | The outline of text, which each side draws in its own way | By hand (Task 3) |

**The trial.** With those settled roughly, the 32-bit Windows game built
and linked in 1 minute 46 seconds, and all 567 files of the Linux x86_64
tree with video compiled at 64 bits. The 64-bit narrowing check passed. Not
clean yet:

- `lp64_overlays.py` stops at 65 reads it has no reviewed line for, 57 in
  `bg.c` and 8 in `textrelated.c`. That may be one repeated key and its
  neighbours rather than 65 new reads; it was not looked into.
- `unprototyped --check`, run on that one tree alone, named three calls of
  the icon stage in files this commit does not change. CI runs it over
  three trees together. Task 1 runs it that way on the branch first.
- The file-length check names `stb_truetype.h` (5,079 lines) and
  `gfx_sdlgpu.cpp` (2,408).

**The two font systems.** The renderer's half of HD Font came with the
Core commit and is on the branch. Six hidden runs of the trial, two with
the player's folder holding two of Windows' own fonts under the names HD
Font looks for (used on this laptop only), showed on the difficulty page:

| Fonts (the fork's) | Font files present | What is drawn |
|---|---|---|
| Original | no | The cartridge's letters |
| Original | yes | The files' letters, sharp, on the fork's own rows too |
| Enhanced | no | The Enhanced letters |
| Enhanced | yes | The files' letters; Enhanced has no visible effect |

With both on, each letter's rectangle is grown by both systems. The
difference on that page is at most 8 steps of 255. Without files HD Font
does nothing, though it is on by default. **Not seen:** outlined text, as
on the HUD (the run made for it showed no text), split screen, and what
the letters cost to make at a level's load.

**Two settings with two owners.** Upstream's `video.c` answers
`skip_intro` and `hdr_paper_white` before the fork's code is asked. UPS-002
noted it and left it.

- **Skip Intro does nothing on the branch.** With it on, `main`'s game is
  at the file select at frame 300; the trial, whose
  `video.c` is the branch's, is still at the Nintendo logo, with a picture
  identical to the one with it off. The code that would act on upstream's
  copy comes with its Menus commit.
- **HDR Paper White does not keep its value.** (Corrected in Task 1, by a
  run; the draft said, by reading, that the setting does nothing.) The menu
  still reaches the fork's HDR Output, but the saved value goes to
  upstream's figure at the next start: with 300 in `midas.ini` the game
  answers 200.

The merge adds a second row for each key to the options table.

**The table of settings.** The commit rewrites the options table for all
of 1.1.0, not for its own features:

- 123 keys are new. 99 of them are named in no other source file yet; their
  code comes with Input, Menus, Gameplay, Co-Op or Multiplayer.
- 7 keys go: the multiplayer cheats `mp_dk_mode`, `mp_invisibility`,
  `mp_no_radar`, `mp_paintball`, `mp_tiny_players`, `mp_turbo_mode` and
  `mp_unlimited_ammo`. The fork's menus and `video.c` still use them, and
  what replaces them comes with the Multiplayer commit (UPS-010).
- The fork's four settings checks take every new key for a setting of the
  fork's: the placement, reset, fair-play and pool-stress checks all fail.

**The Vulkan switch turns itself on.** Upstream's `CMakeLists.txt` builds
the renderer whenever it finds two shader libraries on the machine. None
of the fork's images has them. The owner's Mac has one of the two, so
installing one package there would change what a build contains.

## Decisions

1 to 4 are the owner's. The rest are the builder's, written down so that
the owner can change one.

1. **HD Font beside Fonts.** Three ways:
   - **Keep both rows; the player's own files win (recommended).** HD Font
     stays on upstream's Video page, Fonts stays under Iron Sights >
     System, and whoever puts font files in the folder sees them whatever
     Fonts says. A letter the files lack is drawn as Fonts says. Both help
     texts name the other. It follows the rule that an upstream setting
     stays where upstream put it, and later upstream changes merge.
   - **One row.** Fonts gains a choice, Own Files, and HD Font's row goes.
     Tidier for a player, but the fork then carries a change to upstream's
     setting for good.
   - **Leave HD Font out.** Its code is already half on the branch, so
     this is the most work for the least.
2. **Where HD Font is offered.** Recommended: Windows, Linux with the
   Steam Deck, and the Mac, where a player can reach the folder. On Apple
   TV and in the browser nobody can put a file there, so the row is hidden.
   The files are never bundled, fetched or named for download, as
   the [font styles plan](font_styles_plan.md) has it for Enhanced.
3. **The seven multiplayer cheats** that upstream's table drops here.
   Recommended: their rows stay until UPS-010 brings the replacements, so
   that no stage of the branch is without them.
4. **More of SDL3 in the Linux release,** a question UPS-003 left for this
   stage. Recommended: no. The renderer that wanted it is off, and the
   game runs through X11 as `main`'s does. Native Wayland is worth its own
   look after the landing.
5. **The Vulkan switch is off unless asked for.** The fork's default is
   `OFF` on every platform, whatever is installed. Upstream's workflow
   steps and its two scripts for shader libraries are not run.
6. **The fork owns both shared keys** in a build without the Vulkan
   renderer. Upstream's reading of `hdr_paper_white` goes under `GE_GPU`;
   `skip_intro` goes to FORK-121's code. Which page shows Skip Intro is
   still the owner's, at UPS-007, where upstream's Tweaks page arrives.
   This is made first, as a commit of its own.
7. **How the checks know upstream's settings.** A second list, made from
   upstream's `9930e8cc` as the first is from the baseline, names 1.1.0's
   keys as upstream's. The baseline list is not changed; the two become
   one at the landing. The merge plan's open question about fair play
   (decision 8 there) is not answered by it.
8. **Rows without code** are taken with the table and shown nowhere until
   their commit arrives. A page of upstream's that would show one hides it
   on the branch.
9. **Upstream's new labels are taken** for its own settings: More
   Explosions, Start Armed, Enemy Rockets Fix.
10. **Outlined text.** Upstream draws a file font's outline from a picture
    of its own; the fork's renderer traces the outline of every other
    font. Each keeps its way, with a file font's outline drawn once, in
    the outline pass, so that it never covers the letter before it.
11. **VSync.** Upstream's four choices are taken. On a platform that
    cannot do Adaptive, and while Windows' HDR Output presents the
    picture, what the choice does is measured, and the help text says so.

## Tasks

1. **Ready the branch.** Merge `main`. Run the 64-bit checks over the three
   trees as they are, so that a later failure is this stage's. Mend the two
   shared settings (decision 6), with a check that each reaches the code
   that acts on it.
2. **The merge.** `172bc0d3` with its six conflicts, the Vulkan default,
   one row a key, the seven cheats kept, the second list of upstream's
   keys and the two file-length lines. The 32-bit Windows game builds and
   starts hidden.
3. **HD Font.** One place in the renderer decides which system draws a
   letter, so that only that one grows its rectangle; the outline
   (decision 10); the row in both menus, hidden where decision 2 says; its
   help, its reset line and `tools/midas_ini_help.txt`. A harness for the
   choice between the systems. Pictures of menus, the watch, the HUD's
   outlined text, tabs on their side and split screen, with files and
   without.
4. **Drawing.** Pictures of Dam's fence and of bullet holes in glass from
   several angles, before and after. VSync's choices on each platform.
5. **64 bits.** The gate, the narrowing, prototype, pointer-type, cast and
   overlay checks. Each new read gets its reviewed line.
6. **Cost.** A hidden smoke benchmark and one profile each of the game
   before and after, on routes that draw cut-outs; the late-load audit,
   with font files and without, since a letter's picture is made at the
   load and sent to the graphics card when first drawn.
7. **The other platforms.** The Mac, Apple TV in the simulator, the
   browser, both Linux widths and the aarch64 container build and pass
   their smoke checks; the browser's touch audit runs with
   `MIDAS_TABLET=1`. CI on the branch, started by hand.
8. **The owner's play and the record.** The Windows x64 play folder is
   made anew. The stage's record, the inventory on the branch, the status
   row, FORK-148, and what is left for UPS-006.

### Tasks 1 and 2, done

Done on 2026-12-30: `151bfa80` (Task 1) and `0f70f0af` (the merge).

**Task 1.** The gate, narrowing, prototype, cast and overlay checks passed
over the three trees before any change; the three prototype lines of the
trial came from running one tree alone. `skip_intro` and `hdr_paper_white`
answer to the fork's code again. A hidden run with Skip Intro on is at the
file select at frame 300 where it had been at the Nintendo logo, and the
console answers 300 for a saved Paper White of 300. The new
`scripts/port/option_owners.py`, in the pre-commit hook and CI, fails when
upstream's code would answer one of the fork's keys first; it named exactly
these two before the change. How Paper White looks was not seen: there is
no HDR display in a hidden run.

**Task 2.** The 32-bit Windows game builds with `GE_GPU` off, which is now
the default everywhere, and starts hidden.

- **Pictures.** 52 frames of four benchmark routes (Dam, Depot, Cradle,
  four-player Temple), without font files, are the same before and after,
  pixel for pixel, as are two runs of one build. These routes do not look
  at Dam's fence closely or shoot glass: that is Task 4.
- **Speed.** In the same hidden runs, two of each, average frame rates
  moved between -3% and +6%, and the draw counts are the same. Task 6
  measures it properly.
- **A fault of upstream's, on the branch since UPS-002.** The watch's
  Tweaks and Fixes pages opened empty, without a Back row, because
  upstream's page table left them out until its `01e739bd`. Those four lines
  are taken early, and `settings_placement.py` fails when a page that a row
  opens has no table.
- **Decision 8, done differently on the watch.** LTK Difficulties and Player
  Floor Snap, whose code comes later, are greyed there as N/A and cannot be
  changed. Leaving them off the page means editing upstream's tables, and
  such an edit could outlive the reason for it. A third, Overhead Names, is
  on no page yet.
- **Both menus** show HD Font on the Video page, and VSync's four choices.
  HD Font is not yet hidden on Apple TV and in the browser (Task 3).
- **Checks.** The placement, reset, fair-play and pool-stress checks pass.
  Of the shell harnesses, all but the one that needs the browser's compiler
  pass (72 of 73). Of the 113 Python tests, 107 pass, four need
  a package or a built driver as an argument, `test_lp64_overlays.py` waits for Task 5, and
  `test_tvos_menu_rows.py` fails as it did before the merge: upstream's
  watch has its tweaks on a page of their own, the folder not until UPS-007.
- **Left for Task 5.** All three 64-bit trees compile, and the narrowing,
  prototype and cast checks pass. The overlay check stops at a repeated key
  in `bg.c` and `textrelated.c`, and the pointer-type check names two new
  types, `fontpic` and `fontset`. CI on the branch would fail on these, so
  it was not started.

### Tasks 3 and 4, done

Done on 2026-12-30 at `4e79b642`. The font files of these tests were Windows'
own Arial Bold and Verdana, used on the laptop only.

**HD Font and Fonts.**

- One place decides which system draws a letter
  (`port/fast3d/glyph_source.h`): a letter the player's file has is drawn
  from it, and any other is drawn as Fonts says.
- Six scenes were pictured: two pages of the folder, the watch, Dam's HUD
  twice (once with the infinity sign) and four-player Temple. Without font
  files each is the picture of before the merge, under Original and under
  Enhanced. Two are not equal to the pixel: the Video page has its new row,
  and the watch's opening differs by up to 577 pixels, by at most 9 of 255,
  which two runs of one build do too.
- With files, the picture is the same under both Fonts choices. With files
  and HD Font off it is the picture without files. A font made without a
  lowercase q draws the q of Fonts, and so does the infinity sign.
- The outline is upstream's picture, drawn once, and only when the file has
  all 94 letters; other fonts keep the traced one (decision 10).
- The row is hidden on Apple TV and in the browser, where the code also
  opens no file (decision 2). Both help texts name the other setting.

**A damaged font file.** Upstream's font library trusts the file it is
given, and a damaged one could overrun the stack. A file is now checked when
it is loaded (`port/src/port_font_check.inl`), and the new
`test_port_fonts.sh`, in CI, feeds it 2,000 damaged copies of a TrueType and
an OpenType font at 32 and 64 bits under AddressSanitizer. With the check
taken out the harness fails. Arial Bold, Verdana and an OpenType font of
Windows' each survived 600 damaged copies as well. This was one of the
plan's stops; a check at loading does catch it.

**Fences and glass.** Ten still views are the same before and after to the
pixel: Dam's tunnel gate from four places, and Archives' panes from six,
three of them with bullet holes. In 90 frames with the camera moving, one
pixel differs. There are no black boxes. So upstream's two drawing changes
do not show in these views, and no gain from them was seen either.

**VSync,** measured on the laptop's 300 Hz screen in hidden, uncapped runs:

| Choice | Frames a second | With HDR Output presenting |
|---|---:|---:|
| Off | 375 | 392 |
| On | 296 | 296 |
| Adaptive | 294 | 296 |
| VRR | 297 | not run |

- While HDR Output presents, Adaptive is On; the help text says so.
- VRR was plain On from the start of the game until a setting was changed,
  a fault of upstream's, now fixed. With Max FPS at 60 it does not wait.
- By SDL's source: the Mac has an Adaptive of its own, the browser falls
  back to On, and X11 needs a driver extension. None of these was timed.

### Tasks 5 to 7, done

Done on 2026-12-30 at `736d3bf7`.

**64 bits (Task 5).** The gate compiles 448, 567 and 520 files over the
headless, video and Windows x64 trees with none failed; 0 narrowings, 1
unprototyped call and 56 casts, all allowed as before. The overlay check
got five reviewed lines and the pointer-type list two types, all in
`port_fonts.c`. The repeated key of Task 2 came from the merge being
unfinished: Git lists a file in conflict more than once. Of the 74 shell
harnesses 73 pass in the container and the browser's own passes in its
toolchain image.

**Cost (Task 6).** Hidden runs on the laptop, the game from just before the
merge against `4e79b642`, two presets, three repeats:

| Route | Preset | Average fps | Render ms | Draws |
|---|---|---:|---:|---:|
| Dam | default | 708 to 714 | 0.51 to 0.51 | 125 to 125 |
| Dam | matched | 1199 to 1190 | 0.44 to 0.44 | 125 to 125 |
| Cradle | default | 602 to 628 | 0.79 to 0.76 | 238 to 238 |
| Cradle | matched | 801 to 794 | 0.79 to 0.78 | 238 to 238 |
| Temple, four players | default | 468 to 465 | 0.69 to 0.71 | 155 to 155 |
| Temple, four players | matched | 1026 to 1035 | 0.59 to 0.58 | 155 to 155 |

All of it is inside the runs' own range. In one profile each of Dam and
Depot, no function of the game moved by more than 0.03 ms a frame. The
browser was not timed: no file of its GL backend, no shader and no render
pass changed.

**Late loads.** The audit toured all 26 stages three times: before, after,
and after with font files.

- Without files the 20 missions load the same things late, by kind and
  name. The six arenas log one more small letter, in the build number that
  the first screen prints: the two builds' numbers differ by one letter.
- With files a stage sends 16 to 49 more letters to the graphics card when
  they are first drawn. On Dam, Depot and Stack, timed again with no build
  running, that is 1 to 2 ms in all over the tour.
  This is left on first use, as the cartridge's own letters are.
- One run showed a 105 ms frame on Stack. The three audits had run side by
  side with a browser build and the laptop had 630 MB of memory free. Twice
  again with no build running, no frame of Stack, Dam or Depot went over
  the 4 ms budget with files.

**The other platforms (Task 7).** The Vulkan renderer is off in every tree.

- **Mac:** builds; 72 harnesses pass and 2 are skipped by name; the 20
  missions run with video.
- **Apple TV:** the simulator and device trees build, its Python checks
  pass, and the app holds no ROM, starts in the simulator and reaches the
  Home screen check. All 20 missions run there with video for
  10,000 frames; the check passes 19 and fails Frigate, which draws 29
  pictures where it wants 30, one short as in UPS-004. At 6,000 frames, the
  first try, Depot and Jungle fell short too.
- **aarch64 container:** the gate and its two checks pass, both comparison
  builds build, the boot check runs 600 frames, 15 of 15 demo and menu cases
  run with video, and the font harness passes.
- **Browser:** the core and video builds pass their checks, the pause check
  among them; 320 unit tests pass; the touch audit passes at tablet size in
  Chrome with `MIDAS_TABLET=1`, dragging the menu cursor included.
- **Linux:** plain builds at both widths in the branch's images. The
  64-bit game passes the boot check and 61 of 61 stage, multiplayer and menu
  cases with video; the 32-bit one passes the same 61. The 32-bit tree needs
  `-DCMAKE_CXX_FLAGS=-D_scheduler_h_` in that image, as the 64-bit rules
  say. The release packages were not built again: their tool fetches from
  GitHub, and their last check is UPS-003's.
- **CI on the branch,** started by hand at `736d3bf7`: the native workflow's
  three test jobs and its macOS job pass, and so does the browser workflow.
  The jobs that package, sign or publish run only on `main` and were
  skipped, so no release package was built from this commit.

**Not checked:** HD Font on a Mac or a Linux desktop with real font files, a
VRR display, and HDR Paper White on an HDR display.

### Task 8, done

Done on 2026-12-30 with the branch at `fb21fcef` (build 1445).

**The folder.** The Windows x64 play folder,
`build_win64\upstream-1.1.0-play` in the main checkout, was given the new
game with the owner's saves and settings from their play of UPS-003 left in
place, and copies of two of Windows' own fonts under the names HD Font looks
for, for the owner's trial on this laptop only. Hidden runs of a copy
reached the file select past the intro, loaded the save, showed HD Font's
row and its letters in the menus, and played Dam.

**The owner's play:** "Mostly good; the only issue we have is that I did
reproduce the fast animation when switching to and from windowed." The
owner did not go through the list line by line. The play's log shows about
six minutes: Dam twice and Archives, at 120 frames a second in play and 60
with the watch up, HD Font drawing both fonts from the files and then turned
off, HDR Paper White changed from 200 to 480 and saved, display settings
saved seven times, no error and a clean exit.

**The fast watch animation is the original game's, not a fault.** The watch
rises and falls at `watch_transition_time`, which is 0.91 at each level load
and which `trigger_solo_watch_menu` multiplies by 1.1 at every opening, up
to 1.7. By the seventh opening in a mission the raise takes 0.6 of its first
time, and it starts again at the next level load. The first upstream release
the repository holds (`718a122f`) has the same lines, from the game's own
data, and nothing in them reads the window or the frame rate. Changing the
display mode from the watch takes openings of it, and the owner's log has
six in Archives.

Measured hidden on Dam, the watch opened ten times, ticks of the raise at
120 a second:

| Game | Openings 1 to 10 |
|---|---|
| The branch, x64, build 1445 | 80, 74, 66, 60, 56, 50, 48, 48, 48, 48 |
| The same, `set fullscreen` to full screen and back during the first opening | the same ten figures |
| `main`'s 32-bit game, build 1271 | the same ten figures |

The middle row says little of a real switch: its window was hidden, and the
log does not show that Windows changed anything. The case rests on the code,
on `main`'s game doing the same and on the pace of the owner's own log,
which is right after each switch. The unpaced frames noted in UPS-002 are
not the cause. Nothing was changed. Fast Pause (Port Options) holds the
watch at the fastest rate from the first opening; no setting holds it at
the first rate.

**Verification, item by item:** pictures, fonts, the settings checks, the
64-bit checks, the cost and the platforms are Tasks 3 to 7's; Skip Intro
was on for the owner's play. **Not verified:** HDR Paper White on an HDR
picture, since the play's log has no line of HDR Output starting and
Windows' HDR was off when the game started; VRR on a VRR display; HD Font
with real files on a Mac or a Linux desktop. The log does not say which VSync
choices or which glass the owner tried. The Linux release packages were
not rebuilt since UPS-003.

**Left for UPS-006**, which merges `002c4b4a`, "Input and sound":

- Its new settings may already have rows held on the second list of
  upstream's keys, from this stage's table of 123. A row whose code arrives
  leaves the list, and one that a fork setting already covers gets one
  owner, as decision 6 did here.
- Input that a page or a watch row needs is checked for keyboard, mouse,
  gamepad and browser touch; anything new on the page's side of SDL3 speaks
  pointer events (FORK-028).
- The browser's sound has a pump of its own since UPS-004.

**Left for a later stage or the landing:** HDR Paper White and VRR on a
display that has them; which page shows Skip Intro (UPS-007); Frigate's one
missing picture in the Apple TV simulator; what UPS-004 left, but for the
watch-raise fault, which is closed.

## Verification

- **Without font files and at the same settings,** pictures match the
  branch's from before the merge, except where the fence and glass changes
  are meant to show. Each difference is looked at.
- **Fonts:** each of the four rows of the table above draws what it says,
  and a letter missing from a file falls back to what Fonts says.
- **The two settings:** Skip Intro reaches the file select as on `main`,
  and HDR Paper White reaches HDR Output's own figure.
- **The four settings checks** pass with no line held that this stage
  could settle.
- **The 64-bit checks** pass at every width, and the harnesses.
- **Cost:** render time within the runs' own range, or stated with its
  reason. No new late load without font files.
- **Every platform** builds, and no build contains the Vulkan renderer.
- **The owner plays** on Windows: HD Font with font files of their own if
  they have any, HDR Paper White, Skip Intro, VSync's new choices, and
  glass that has been shot. HDR Paper White can be judged only there.

Not checked in this stage: the Vulkan renderer, upstream's HDR, and the 99
settings whose code has not arrived.

## Stops

The builder stops and asks the owner when:

- a picture without font files changes for a reason that is not one of the
  two drawing changes;
- the drawing changes cost more per frame than the runs' own range and the
  cause cannot be fixed;
- a font file can crash the game in a way a check at loading cannot catch
  (upstream's font library trusts the file it is given);
- a sitting on the Mac, the Apple TV or the iPad turns out to be needed;
- any download is needed. None is expected.

## Estimate

Two to four working sessions. It rests on the trial, which settled the six
conflicts and built both widths in one sitting, and on UPS-004, whose
platform builds and checks were most of its time. The unknown is Task 4:
UPS-004's faults were all in pictures nobody had looked at. A Windows
build takes about two minutes and the 64-bit gate about one a tree.

## For the landing

- The two lists of upstream's settings become one when the baseline moves.
- For players: HD Font, VSync's two choices and the glass fix are new, and
  each gets its `WHATS_NEW.md` line then.
- The Vulkan renderer: a plan of its own, if the owner wants it.
- The font folder is named in the README, with a word that a font file
  should come from someone the player trusts.
