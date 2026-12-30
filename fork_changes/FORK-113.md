# FORK-113 — Pose Lab: a development build for placing the gun, hands and arms

**Status:** the first slice (fixture, figures, export, pictures), the second
(the orbit camera) and the third (drag handles on the grip points, the hip
fit's offsets and the elbows) were implemented on 2026-12-03 at the owner's
request, built for Windows in the lab's own tree (`build_win/pose-lab`) and
checked by its own hidden run. The owner used it on 2026-12-04, said it works
nicely, and exported its first change, the Klobb's trigger grip, which was
applied (FORK-003 has the figure). The same day, at the owner's request, the
panel became a sidebar and the picture moved right to clear it (Layout,
below), drags are kept to thousandths, and loading an export the game
already has changes nothing. The build with the Klobb's figure was installed
as the owner's game, and the owner then approved the work for `main`
(2026-12-04, "LGTM; please commit and push"). The owner has not said
whether the new layout was opened; this session drew it only in the hidden
self-test. That work is on `main` (commit 2ff319a6). Afterwards, at the
owner's request the same day, the lab skips the mission's intro (Start,
below), and then, when the owner had run that and asked for the remaining
second to go ("this is a lot better"), the fade to black between the two
intro cameras. The owner approved both for `main` (2026-12-04, "LGTM:
please commit and push"); they are on `main` as commit 3ced98f7, whose CI
run passed in every job. Handles that turn a hand and any new
figure (a free hand rotation) are not built; see Not built yet.

**Inherited behaviour:** upstream has no such tool and none of the figures:
the generated arms, grips and ADS poses are fork work (FORK-003, FORK-004,
FORK-075). Before this entry a figure that places a hand was changed by
editing a table in the source, rebuilding, and looking at the gallery
(FORK-022) or playing. The gallery shows three guns at the hip and at a
settled ADS, never part way up, which is where a hip fit has clipped before
(FORK-075's history).

**Now:** `-DGE_POSE_LAB=ON` configures the game as Pose Lab, and the variable
`GE_POSE_LAB=1` turns it on in a run; without the variable a lab build plays
as the ordinary game. It is the game itself, not a second renderer, by the
owner's decision (2026-12-03): the arm mesh builder, the hand layer's depth
and the draw order are the ones the player sees, so a finger that clips in the
lab clips in play. [The guide](../scripts/port/pose_lab.md) is the owner's
manual. The [README](../README.md)'s Contributing section tells a newcomer
about the lab (owner's request, 2026-12-04): what it is, the two commands,
and that a suggestion or a fix for a gun, hand or arm position comes as a
pull request that applies the export's changed rows as the guide says, with
`pose-lab-export.json` pasted into its description, and without the lab's
ROM-derived pictures. The paragraph is documentation only. In short:

- **Fixture.** The lab rides on the gallery's still scene
  (`portHandGalleryActive()` is true in it): a cleared background, no sway,
  recoil or bob, stopped watch hands. A Dear ImGui panel picks one of 21 guns
  (`sItems`, `tools/pose_lab/pose_lab.c`; the taser, watch laser and throwing
  knife turn native models by their own paths and are left out), the
  wardrobe, Hip-Fire Arms, Original models, and the ADS blend from 0 to 1.
  The default view is the KF7 at the hip with Hip-Fire Arms on.
- **Start.** The lab launches Runway directly and ends the mission's two
  intro cameras at once, the overview and Bond's walk-on, as the weapon-icon
  worker (FORK-019) does: they took about ten seconds of every start (in a
  logged run 302 fields, 5,037 ms, and then 274 fields) and now take 1 and 3
  fields. Between them the game fades the overview to black over 60 fields
  (`CAMERAMODE_FADESWIRL`), which the icon worker sits through unseen; the
  owner saw it as a second of Runway before the scene, so the lab ends that
  mode at its first field too. The fixture's `GE_SKIPINTRO=1`, which taps A, never ended them in
  the lab; its log said the overview ended `by its timer`. With the intro
  gone, the fade in from black after it and the announcements of the
  fixture's cheats (`INVISIBILITY ON` and the others, about a second in)
  would land on the scene, so the lab's fixture ends the fade at its first
  tick and keeps the player's HUD messages off (`hudmsgsSetOff`).
- **Orbit camera.** Off, the view is the player's and the game draws in its
  own order. On, the gun, native hand and generated arms are turned about the
  gun's origin and every surface is depth tested, so a finger inside the wood
  is seen from the side. A left drag on the scene turns, a right or middle
  drag moves the subject, the wheel steps back; the panel has side buttons
  (Left, Right, Top, Below, Front), the same figures as rows, and Player's
  view. The first drag or side button also steps back 60 view units; the
  checkbox alone keeps the player's eye and only adds the depth test. The
  stock models have only the faces the player sees, and their lighting does
  not follow the camera.
- **Handles.** Six three-part figures can be dragged on the scene: the two
  grip points and the hip fit's support offset at a palm, the two elbow
  targets and the hip fit's elbow offset at an elbow. The panel picks one;
  three arrows appear at that palm or elbow, red for the figure's x, green
  for y and blue for z, each pointing the way that part moves the hand or
  elbow in the current view, and a drag along an arrow changes the figure so
  the hand follows the pointer. An arrow that points at the camera (under
  0.75 pixels a unit) is a faint ring and is not draggable. White dots mark
  the generated arms' palms and elbows. They work in the player's view and
  the orbit camera's. A drag that starts off an arrow still turns the
  camera. A dragged figure is kept to thousandths of a unit, so an export
  reads as a table row is written. A pistol has none. The hip fit's two act
  only toward the hip, since the game fades those figures out by the blend.
- **Layout.** The panel is a sidebar fixed down the window's left edge, and
  the game's whole picture is moved right by half of what the window has
  beside a 4:3 (`portPoseLabSceneShift`: 200 pixels at 1600x900). The
  picture is a wide view whose middle 4:3 is the gallery's review frame, so
  that frame then ends at the window's right edge and fills the 1200 pixels
  beside a 400 pixel sidebar, with none of it covered; before, the panel
  floated over the frame's left 228 pixels. The sidebar is as wide as the
  strip, kept between 30 and 40 font heights, and cannot be moved or
  resized; its title bar's arrow folds it away. What was right of the frame
  is off the window. A picture is taken with the frame in the middle, as the
  gallery's are: the shift is 0 while one is pending or a raise is being
  captured, so the scene jumps left for those frames. The owner asked for
  the scene to hug the right edge; the fixed sidebar is this session's
  addition to it.
- **Figures.** Every figure the game uses to place that gun's hands is a row
  that can be dragged or typed: the two grip points (`sAdsGrips`), the
  support hand's hip fit (`sAdsHipGrips`: offset, cant, elbow offset, behind,
  tilt, girth, wrist depth and width), the arm scale and the two elbow targets
  (`adsArmScale`, `adsElbow`), and the gun's ADS pose (`sAdsPoses`: sight
  height, eye distance, pitch, sight X) and roll (`portAdsWeaponRoll`). A
  changed row is marked and can be reset.
- **Export.** `pose-lab-export.json` lists each gun with a changed figure:
  what the game had, what the owner set, the gun's table rows written as C,
  and the pictures taken. The lab loads the file when it starts. The guide
  says how an agent takes one into the game; a class rule (arm scale, elbow
  targets, roll) or a wrist scale is applied only after asking the owner.
  A figure in the file that the game already has, within 0.0006 of each
  part, is left as the game's and counted as `already in the game`, so an
  export that has been applied (rounded to thousandths) stops marking its
  gun as changed once the lab is rebuilt.
- **Pictures.** Picture saves the view without the panel (the game's own
  screenshot, taken before the panel is drawn); Pictures of the raise saves
  five, at blends 0, 0.25, 0.5, 0.75 and 1. `pose_lab.py png` converts them.
  A picture from the orbit camera has `_orbit` in its name, and the export's
  `view` records the camera.
- **Launcher.** `python scripts/port/pose_lab.py build | run | png |
  selftest`. `build` uses the main tree's CMake options without Sentry (a
  lab never reports) through `worktree_build.py`'s helpers; `run` plays a
  copy of the executable in `build_win/pose-lab-run` with its own
  `midas.ini`, silent, and removes the copy when the window closes. The
  player's executable, settings and saves in `build_win` are never touched,
  so the lab can be built and run while a game is open.

**How the figures are overridden.** The game's tables stay `const`. Each
lookup passes what it read through `portPoseLabFilter`
(`port/include/port_pose_lab.h`: the macros `PORT_POSE_LAB_F` for one float
and `PORT_POSE_LAB_V` for a `coord3d`), which records it as the game's own
figure and hands back the lab's if the owner changed it. In a build without
`GE_POSE_LAB` both macros expand to `((void)0)` and `portPoseLabActive()` to
`0`. At its first tick the lab asks for every gun's figures once
(`joyPortPoseLabPrime`, `portAdsPoseLabPrime`), so the panel and the export
know the game's figures for guns that have not been shown.

**How the handles are placed.** The lab does not redo the arm maths; it asks
the game. Straight after the hand layer begins, `PORT_POSE_LAB_HANDLES`
(`gunfire.c`) runs `portAdsPoseLabHandles` (`ads_hands_lab.h`), for the right
gun slot only. It emits a `G_NOOP` tagged `0x6B` (`0x6A` is Enemy X-Ray's,
FORK-110) and then runs `adsDrawHands`, both of its passes, as up to four
probes: the figures as they are, and the picked figure with its x, y and z
one unit larger in turn. During a probe `PORT_POSE_LAB_PROBE`, in
`adsDrawHands`'s hand loop after the pose is worked out, gives the lab that
hand's palm and elbow and skips to the next hand, so a probe draws nothing;
the figure is saved before a probe and put back after it. At the tag the
renderer (`gfx_pose_lab_screen_map`, `port/fast3d/gfx_pc.cpp`) gives the lab
the projection in force and a linear map from clip space to fractions of the
window, worked out from the aspect correction, the viewport, and the
framebuffer's presented rectangle when the game draws to one. It reads the
renderer's own variables and asks the driver nothing. The panel
(`pose_lab_ui.cpp`) projects the probes' points, draws with Dear ImGui's
background list, and converts the pointer's travel along an arrow to the
figure's units by the arrow's pixels a unit as they were when the drag
began. A new three-part figure gets a handle by one row in `sHandles`
(`pose_lab.c`).

**Shared hooks, for later merges.** All six files are strict-tier gallery
inputs.

- `port/src/ads_hands.c` (fork file): the macros in `portAdsHandGrips`,
  `adsArmScale` and `adsElbow`; `adsHipGrip` passes its row through
  `PORT_POSE_LAB_HIP`, which is `adsPoseLabHip` from
  `tools/pose_lab/ads_hands_lab.h`, a header only a lab build includes; and
  `adsDrawHands` has `PORT_POSE_LAB_PROBE` in its hand loop. The filter, the
  prime and the handles' probe runs live in that header because
  `ads_hands.c` is at 626 of the 628 lines the standards check allows.
  `PORT_POSE_LAB_PROBE` is a whole statement (`if (...) continue` in the
  lab, `((void)0)` otherwise) on purpose: written as `if (MACRO) continue;`
  with the macro `0`, the ordinary build's object came out with other
  register choices through 634 lines of disassembly. `adsElbow` reads the
  gun through `portPoseLabContextItem()`, since its callers do not pass one.
- `port/src/joy_port.c` (fork file): the pose table's type has a name
  (`AdsPose`); `joyPortAdsPose` copies an item's row and filters it, and
  `portAdsWeaponPose` and `portAdsWeaponPitch` read that copy;
  `portAdsWeaponRoll` filters its result; `portHandGalleryActive`,
  `portHandGalleryStock` and `portHandGalleryHipArms` answer for the lab;
  `joyPortPoseLab` (lab builds only) equips the panel's gun and wardrobe,
  refills the magazine and sets the ADS blend, ahead of the gallery driver in
  `portAdsTick`; at its first tick it also ends the screen fade, and every
  tick it keeps HUD messages off.
- `src/game/bondview2.c` (upstream file, strict tier): the two places where
  FORK-019's icon worker ends the intro's overview camera and the Bond swirl
  now read `portWeaponExportEnabled() || portPoseLabActive()`, and the file
  includes `port_pose_lab.h`. A third place, new and the lab's alone, is an
  `else if (portPoseLabActive())` after the test that ends the fade between
  the two cameras (`CAMERAMODE_FADESWIRL`) when the screen fade is complete:
  the lab ends that mode without waiting, and the icon worker still waits.
  In an ordinary build `portPoseLabActive()` is
  the constant 0. The swirl's own guard, which holds its end until an AI
  pass has seen it, still applies.
- `src/game/gunfire.c` (upstream file, in the fork's gallery still-pose
  branch): the still pose follows the blend. Pitch and roll are multiplied by
  it and the gun's offset moves from the hip to the ADS pose by it; at blend 1
  the offset is assigned as before. The gallery captures only blends 0 and 1,
  where the result is unchanged (Checks). Play never takes this branch.
  In `gunRenderFirstPersonGunModels`, three macros for the orbit camera:
  `armDepth` also takes `PORT_POSE_LAB_ORBIT_ON()`, so every gun uses the
  depth-tested hand layer; the projection given to `portAdsBeginHandLayer`
  passes through `PORT_POSE_LAB_ORBIT(projection, pivot)`; and the long gun's
  painter's-order tag is `!PORT_POSE_LAB_ORBIT_ON()`. A fourth, for the
  handles, follows `portAdsBeginHandLayer`: `renderdata.gdl =
  PORT_POSE_LAB_HANDLES(renderdata.gdl, item, handnum, gun matrix)`. In an
  ordinary build they are `0`, the projection itself, `!0` and the display
  list pointer itself. That one projection carries
  the gun, the native hand and the generated arms, and the hand layer's depth
  squeeze is a change to the projection's columns, so putting the orbit
  before the projection is the same as putting it before the hand layer's:
  `ads_hands.c` is not touched by it. The orbit's matrix
  (`portPoseLabOrbitProjection`, `tools/pose_lab/pose_lab.c`) is `(x - pivot)
  R + pivot + move` for a camera-space point, R a turn about the view's up
  and then its right.
- `port/fast3d/gfx_sdl2.cpp` (upstream port file), three `#ifdef
  GE_POSE_LAB` blocks: the panel sees each SDL event, a picture takes the
  lab's name, and the panel is drawn after the screenshot is read and before
  the swap.
- `port/fast3d/gfx_pc.cpp` (upstream port file), three `#ifdef GE_POSE_LAB`
  blocks: `gfx_pose_lab_screen_map` before `gfx_calc_and_set_viewport`;
  one branch for tag `0x6B` in `gfx_run_dl`'s `G_NOOP` chain, before
  FORK-110's `0x6A` (a later fork tag must not reuse `0x6B`); and, in
  `gfx_start_frame` after the pillarbox block, the layout's shift. It sets
  the pillarbox's own two outputs, `gfx_current_game_window_viewport.x` and
  the present rectangle (`g_GfxPresentX`, `g_GfxPresentW`), to the shift and
  the window's full width, and only when no pillarbox has set them. A change
  to how the pillarbox places a frame has to keep that block working; the
  handles' window map reads the same two.
- `CMakeLists.txt`: the option, refused unless the tree is a native
  `GE_VIDEO` one, and `tools/pose_lab/pose_lab.cmake`, which adds the lab's
  sources and Dear ImGui as an object library. The packagers
  (`package_windows.py`, `package_linux.py`) refuse a tree whose cache has
  `GE_POSE_LAB=ON`, as they refuse a comparison build.

**Third-party code.** Dear ImGui 1.93.1 (MIT) is vendored unmodified under
`tools/pose_lab/third_party/imgui` with the owner's permission (2026-12-03):
the core, the SDL2 and OpenGL 3 backends and the licence.
`VENDORED.md` there gives the release archive's URL and sha256 and the files
taken; `tools/THIRD_PARTY_NOTICES.txt` lists it as part of lab builds only.
`.gitignore` excepts the folder from its `third_party` rule. The export is
read and written with the picojson already in `port/fast3d/third_party`.
ImGuizmo (also permitted) is not vendored and not used. Its gizmo edits one
transform matrix, and none of the lab's figures is one: a grip point or an
elbow target reaches the screen through the arm builder, in the weapon's or
the arm's own space, and the hip fit's fade with the blend. The handles
instead measure what each part of a figure does (How the handles are
placed) and draw their own arrows, about 100 lines in `pose_lab_ui.cpp`.
If a free hand rotation is added later, a rotation gizmo is the case
ImGuizmo fits.

**Variables.** `GE_POSE_LAB=1` (on), `GE_POSE_LAB_FILE` (the export's path,
`pose-lab-export.json` by default), `GE_POSE_LAB_SCALE` (the panel's size),
`GE_POSE_LAB_SELFTEST=1` (the check below). No `midas.ini` key and no menu
row: the lab has no player setting.

**Deliberate exceptions.**

- *Input.* The lab is for the mouse and keyboard only. A gamepad and browser
  touch are unsupported on purpose: it is a development tool with number
  fields, it is not in the browser build, and the game takes no input while
  it runs (`GE_NOINPUT=1`).
- *Driver queries.* Dear ImGui's GL backend reads driver state back every
  frame, and the panel asks for the bound framebuffer, which the game's own
  per-frame code must never do. Both are in lab builds only, and the lab's
  settings turn the render thread off, because the panel draws on the thread
  that owns the GL context. A lab build is not one to measure frames with.
- *Per-frame work in the lab.* With the lab on, each frame runs the arm pose
  code one extra time for the anchors' dots and three more while a handle is
  picked (each run is `adsDrawHands`'s two passes, without the mesh build or
  any drawing), and the renderer works out the window map once. None of it
  is in an ordinary build, and a lab build run without `GE_POSE_LAB` skips
  it at `portPoseLabActive()`.
- *Late loads.* A lab run's log has the `ge: late load:` shader lines the
  gallery's fixture already logs when a gun is first drawn; the lab adds the
  panel's own shader and font texture at its first frame. Neither is in an
  ordinary build.

**Cost to the ordinary build.** An ordinary build compiles none of the lab. What
it does run differently each frame is small: `joyPortAdsPose` copies one
five-member table row for an ADS pose lookup, and `adsArmScale`, `adsElbow`
and `portAdsWeaponRoll` hold their result in a local before returning it.
Measured on 2026-12-03 against a build of the commit before (`stock.py --ref
HEAD --name before`, a40e0776), `bench.py run --smoke`, three repeats, visible
window:

| Preset | Scenario | Before fps | After fps | Runs' own range | Render ms before, after |
| --- | --- | ---: | ---: | --- | --- |
| default | cradle-fight | 560 | 557 | 11%, 11% | 1.04, 1.04 |
| default | dam-walk | 894 | 872 | 9%, 7% | 0.53, 0.55 |
| default | temple-4p | 661 | 661 | 8%, 8% | 0.89, 0.89 |
| matched | cradle-fight | 916 | 910 | 2%, 5% | 0.88, 0.89 |
| matched | dam-walk | 1369 | 1355 | 5%, 7% | 0.48, 0.48 |
| matched | temple-4p | 1043 | 1029 | 4%, 4% | 0.83, 0.87 |

Every difference is inside the runs' own range. One profiled run of each
build at matched cradle-fight (`GE_PROFILE`, read with `bench_profile.py`)
put its largest differences in the driver and system modules, lower in the
after build, and 0.011 to 0.013 ms a frame more in the first-person arm
functions (`portArmMeshBuildJoinedSurface`, `armCopyPart`, `paNativeSurface`),
which are in files the change does not touch. A second pair at
`GE_PROFILE_HZ=4000` reversed the modules' sign and left those functions
within 0.006 ms either way (`armCopyPart` 0.091 and 0.097, `paWristJoin`
0.021 and 0.017, `portAdsTick` 0.015 and 0.019), so no cost is recorded. The
scenarios' routes walk, turn and fire and never aim down sights, so they do
not time the row copy itself, which is 20 bytes a lookup while aiming. The browser build was not
measured: it compiles the same hooks to the same nothing and none of the lab.
No late-load audit was run for the ordinary build, which loads nothing new.

The orbit camera's three hooks came after that measurement, and it was not
repeated, because they compile to the code that was measured:
`gunfire.c`'s object from the ordinary tree was disassembled before and
after them (`objdump -d`, 14,060 lines each) and differs in one instruction,
a compare before a `jne` in `gunRenderFirstPersonGunModels` whose two
operands are in the other order; its data sections are the same.

The handles' hooks were checked the same way, the ordinary tree's objects
before and after them: `gunfire.c` and `ads_hands.c` disassemble to the same
text, 0 lines different, and `gfx_pc.cpp` differs in six instructions, each
a source line number its messages carry, 30 higher (the lines the `#ifdef`
block takes above them). The data sections of all three are the same. So
the benchmark was not repeated for them either.

After the layout's block and the Klobb's figure (2026-12-04) the same
comparison gave: `gfx_pc.cpp` 0 lines of 47,673 different and the same data;
`ads_hands.c` 0 lines of 2,050 different, and its data different in the
three floats of the Klobb's trigger grip and nothing else.

**Not built yet.** Handles that turn a hand, and any new figure. Two
questions are open with the owner: whether a hand's rotation stays within
cant, tilt and elbow or the game gets a free per-gun rotation, and which
guns to start with. The guide lists what the lab cannot do: pose fingers,
turn a hand freely, drag a figure that is one number, or show the far side
of a stock model. From the orbit camera a gun's coplanar overlays (the rocket
launcher's lettering) can flicker, since they are depth tested there, and
the subject can run past the review frame, under the sidebar on its left
and off the window on its right.

**Source paths:** [contract](../port/include/port_pose_lab.h),
[gun list, figures and store](../tools/pose_lab/pose_lab.c),
[export and load](../tools/pose_lab/pose_lab_file.cpp),
[panel and self-test](../tools/pose_lab/pose_lab_ui.cpp),
[lab part of ads_hands.c](../tools/pose_lab/ads_hands_lab.h),
[build](../tools/pose_lab/pose_lab.cmake),
[Dear ImGui](../tools/pose_lab/third_party/imgui/VENDORED.md),
[launcher](../scripts/port/pose_lab.py), [guide](../scripts/port/pose_lab.md),
hooks in [ads_hands.c](../port/src/ads_hands.c), [joy_port.c](../port/src/joy_port.c),
[gunfire.c](../src/game/gunfire.c), [gfx_sdl3.cpp](../port/fast3d/gfx_sdl3.cpp),
[gfx_pc.cpp](../port/fast3d/gfx_pc.cpp) and
[CMakeLists.txt](../CMakeLists.txt); tests
[test_pose_lab.sh](../scripts/port/test_pose_lab.sh) with
[test_pose_lab.cpp](../scripts/port/test_pose_lab.cpp),
[test_pose_lab.py](../scripts/port/test_pose_lab.py) and
[test_distribution.py](../scripts/port/test_distribution.py). `AGENTS.md` has a
Repo-Local Guidance line for it, [the arm contracts](../scripts/port/arm_rendering.md)
a paragraph, and the release workflow runs the two ROM-free tests.

**Checks of the skipped intro (2026-12-04, after commit 2ff319a6):**

- `pose_lab.py selftest` on the rebuilt lab: PASS with the same verdict
  line, in 7.2 s where it took 16.9 s. Its log has `overview camera ended
  at 1.0 fields` and `Bond swirl ended after 3 fields of AI passes`. Its
  first picture, 40 frames after the fixture starts, was looked at: full
  brightness and no message. Before the fade and the messages were turned
  off, that picture was dim and had `INVISIBILITY ON` on it.
- The ordinary build's `bondview2.c` and `joy_port.c` objects, disassembled
  before and after: 0 lines of 25,038 and 0 of 5,502 different, and the
  same data.
- `hand_gallery.py generate` from the rebuilt ordinary executable: `Changed
  image cells: 0`; `verify` passes. `test_pose_lab.sh`, `test_ads.sh`,
  `test_wardrobe.sh` and `test_harness_widths.sh` pass.
- Not checked: the start in a window the owner sees, and whether anything
  else on Runway shows itself in the seconds the intro used to cover (the
  self-test's first picture shows nothing; its later ones were not looked
  at this time). The owner then ran it and reported the second of Runway
  that the next list removes.

**Checks of the skipped fade between the intro cameras (2026-12-04, after
the list above):**

- The owner's own lab log from before this change had the swirl's end
  after the `frame 60` line, about 50 pictures after the overview's end;
  the self-test's log on the rebuilt lab has it before that line, with the
  same two `intro:` lines. `pose_lab.py selftest`: PASS in 6.4 s where the
  list above had 7.2 s. Its first picture was looked at: full brightness
  and no message.
- The ordinary build's `bondview2.c` object, disassembled before and after
  the third place was added: 0 lines of 25,037 different, and the same
  data.
- `hand_gallery.py generate` from the rebuilt ordinary executable: `Changed
  image cells: 0`; `verify` passes.
- The owner ran the rebuilt lab and approved it ("LGTM: please commit and
  push"). This session has not seen what the few pictures drawn before the
  scene show (the overview and a black screen each last a field or three).
- **The overlay line.** CI on commit 2ff319a6 failed in `tests
  (harnesses)`: `test_lp64_overlays.py` found 1,006 `record` sites where it
  pins 1,005, the new one being the lab's `PORT_POSE_LAB_ORBIT`, which
  casts `portPoseLabOrbitProjection`'s 16 floats to a `const Mtxf *`
  (`port/include/port_pose_lab.h`). That commit's inventory said
  `lp64_overlays.py check --no-defects` passed; it had not (see the list
  below). The site now has its line in
  `scripts/port/lp64_overlays_reviewed.txt`, verdict `same` on the probe's
  "Mtxf and RenderPosView are 16 floats", and the test pins 1,006. No game
  file changed for it. `lp64_overlays.py check --no-defects`: `OK: 1635
  sites, all reviewed`, exit status 0; `test_lp64_overlays.py`: 88 tests
  pass.
- The steps of that CI job after the failed one, which it never reached,
  run here: `test_lp64_overlays_check.py`, `test_lp64_model_scan.py`,
  `test_lp64_setup_scan.py`, `test_compare_win32.py` and `hand_gallery.py
  verify --allow-pending` on the host, and `test_lp64_pointer_types.py`,
  `test_pointer_bits.sh` and `test_headless_configure.sh` in the container:
  all pass. The steps before it had passed in CI.
- The 64-bit gate over `build/lp64/gate`, `gate-video` and `gate-mingw`,
  with both of the day's later changes: 381, 424 and 422 files compiled, 0
  failed; 0 narrowings; 3 unprototyped calls, all allowed; 121 pointer-only
  types as pinned. `test_pose_lab.sh` passes at 32 and 64 bits,
  `test_pose_lab.py` and `lp64_casts.py check` (24 casts) pass, and
  `bright-builds-check.ts all` has 0 findings. `test_ads.sh` and
  `test_wardrobe.sh` were not rerun for the fade's one added branch.

**Checks of the 2026-12-04 changes** (the layout, the thousandths, the
load, and the Klobb's figure; the list after this one is the day before's):

- `pose_lab.py selftest` on the rebuilt lab: `selftest PASS (panel=1 click=1
  orbit=1 handle=1 export=1 reset=1 load=1 same=1 pictures=1)` and `handle:
  part 1 by 3.763 for 60 pixels (3.761 expected)`. Its saved window was
  looked at: the sidebar takes the left 400 pixels, the review frame the
  other 1,200 with both hands in it, and the Trigger grip's arrows are on
  the palm, 200 pixels right of where they were. Its orbit picture has the
  frame in the middle, as before.
- `test_pose_lab.sh` PASS at 32 and 64 bits, with new assertions: no shift
  with the lab off, 200 at 1600x900, 0 at 4:3 and narrower, 0 while a
  picture of the raise is pending, and an export the game already has
  loads as `Loaded 0 figures` and `1 already in the game`. `test_ads.sh`,
  `test_wardrobe.sh` and `test_harness_widths.sh` pass;
  `test_pose_lab.py` and `test_hand_gallery.py` pass.
- `hand_gallery.py generate` from the rebuilt ordinary executable: `Changed
  image cells: 6`, the Klobb's ADS cell in each of the six wardrobes, and
  `verify` passes. The blue one was compared with the image before: the
  trigger fist sits lower, and the fingertip that came over the corner of
  the gun's body is gone. The Klobb's hip cells are unchanged; the trigger
  hand is below the frame there.
- `lp64_casts.py check`, the settings placement and reset checks and
  `bright-builds-check.ts all` (0 findings) pass. `lp64_overlays.py check
  --no-defects` was recorded here as passing and did not: the session read
  its last output line, `106 measured lines`, and not its exit status. It
  failed on the orbit macro's cast, and so did CI on commit 2ff319a6 (the
  overlay line, under the skipped fade's checks above). The 64-bit gate over
  `build/lp64/gate`, `gate-video` and
  `gate-mingw`, rerun before the push: 381, 424 and 422 files compiled, 0
  failed; 0 narrowings; 3 unprototyped calls, all allowed; 121 pointer-only
  types as pinned.
- Not checked: the new layout in a window the owner sees, in a window of
  another size, or at a larger panel scale; a folded sidebar; the Picture
  button's one-frame jump by eye; and loading the owner's own export in the
  rebuilt lab (its three parts are 0.0004, 0.0005 and 0.0002 from the
  applied row, inside the 0.0006 the load allows).

**Checks (2026-12-03, on the sources of that day):**

- `python scripts/port/pose_lab.py selftest`, a hidden run of the lab on the
  ROM: `selftest PASS (panel=1 click=1 orbit=1 handle=1 export=1 reset=1
  load=1 same=1 pictures=1)` and `selftest handle: part 1 by 3.763 for 60
  pixels (3.761 expected)`. It changes the KF7's hip offset, clicks the
  panel's ADS button with mouse events sent through SDL's queue and the
  game's event loop, takes pictures before and after the change and at the
  settled ADS, drags the scene 150 pixels right and 50 up and takes a fourth
  from the orbit camera, picks the Trigger grip handle and drags the middle
  of its longest arrow 60 pixels along it with the same mouse events,
  exports, resets, loads the export back and compares. The handle passes
  only if the dragged part moved by the travel over the arrow's pixels a
  unit, within a tenth of it, and the other two parts not at all. The
  launcher also fails the run if the changed hip fit, or the orbit camera,
  draws the same picture as before. The pictures and the saved window were
  looked at: the panel is drawn, the support hand moves with the figure, the
  lab's view of a gallery case matches the gallery's image of it, the orbit
  picture shows the KF7 from its left side with both hands and the sleeve
  in front of and behind the gun as their depths put them, and the saved
  window has the three arrows at the trigger hand's palm and a dot at its
  elbow, inside the pillarboxed picture.
- `bash scripts/port/test_pose_lab.sh` (the store and filter, export and
  load, the raise pictures, the orbit's matrix: the game's projection
  when off, the pivot fixed, the quarter turns' directions, the step back
  and the move; and the handles: which figures have one, the probes' four
  steps, that a probe changes one part by one unit and puts the figure
  back, the window map, the anchors and the arrows; no ROM): PASS at 32 and
  64 bits, with the lab off and on. `python scripts/port/test_pose_lab.py`
  (launcher options, environment, PNG conversion): 7 tests pass.
- The ordinary build draws the same: `hand_gallery.py generate` from the
  final ordinary executable reported `Changed image cells: 0` over the 108
  cells and 38 icons, after each slice, and `verify` passes. `review/hand-gallery/index.html`
  and `manifest.json` changed only in their input fingerprints.
- `test_ads.sh`, `test_wardrobe.sh` and `test_harness_widths.sh` pass;
  `test_hand_gallery.py` 31 tests pass.
- The 64-bit gate over `build/lp64/gate`, `gate-video` and `gate-mingw`: 381,
  424 and 422 files compiled, 0 failed; 0 narrowings; 3 unprototyped calls,
  all allowed; 121 pointer-only types as pinned. `lp64_casts.py check` (24
  casts) and `lp64_overlays.py check --no-defects` (1,634 sites, 0 defect
  lines) pass.
- `bun scripts/bright-builds-check.ts all`: 0 findings. The settings
  placement and reset checks pass.
- `test_distribution.py`: the new refusal test passes. One other test fails
  in each place it was run, for reasons the change does not touch: on the
  Windows host `test_bundling_copies_strips_and_relinks_every_library`
  (38 tests, that 1 failure, 3 skipped), and in the container, on the first
  slice's sources, `test_every_ci_build_folder_is_ignored_by_git`, whose Git
  cannot open a linked worktree.
- Timings on this machine: a fresh lab tree builds in 1 min 36 s, the
  self-test runs in about 15 s.
- Not checked: the lab on Linux or at 64 bits as a running program (the
  launcher is Windows-only for now); the side buttons, the right-button move
  and the wheel by a run (the drag and the matrix they share are); guns other
  than the KF7 from the orbit camera or with a handle; the five handles
  other than Trigger grip by a run (they share its code and differ by a row
  of `sHandles`); a handle in a window of another shape or size than the
  self-test's 1600x900; and the owner has not used the panel.

**The lab never has the RetroAchievements client (2026-12-26,
[FORK-136](FORK-136.md)).** The lab's tree takes the main tree's `GE_`
options, and `CMakeLists.txt` refuses the client in a lab. Since the
releases have the client, a main tree may too, and the lab's configure
would then have stopped at that refusal. `lab_options` in
`scripts/port/pose_lab.py` now sets `GE_RETROACHIEVEMENTS`, `GE_RA_TEST` and
`GE_RA_STUDY` off whatever the main tree has
(`test_a_lab_never_has_the_retroachievements_client`). No lab was built
for this change.

On the `upstream-1.1.0` branch (FORK-148, UPS-002 Tasks 9 and 10) the lab is
on SDL3. The vendored Dear ImGui's SDL2 backend is replaced by its SDL3 one
from the same tag (`imgui_impl_sdl3.cpp`, `.h`; `VENDORED.md` has their
hashes), `pose_lab_ui.cpp` uses SDL3's event names and float mouse
coordinates, and upstream's soft-reset table tool
(`scripts/port/gen_softreset_ranges.py`) counts the labs' files under `tools/`
as port state, without which the lab's link failed. The lab was built in the
worktree's own `build_win/pose-lab`; `test_pose_lab.sh`, `test_pose_lab.py`
and `pose_lab.py selftest` pass, and the self-test's picture shows the panel,
the orbit view and a handle. The text above describes `main`.

**On the `upstream-1.1.0` branch (FORK-148, UPS-004 Task 6):** the Mac
branch of `tools/pose_lab/pose_lab.cmake` names `SDL3_MACOS_ROOT`'s
`include` where it named SDL2's, so that a Mac video tree still configures
with the lab's rules read. Pose Lab is the Windows laptop's tool and was
not built on a Mac; its Windows build on SDL3 is UPS-002's.
