# Pose Lab

Pose Lab (FORK-113) is a development build of the game for placing the
first-person gun, hands and arms. It shows one gun on the review gallery's
still scene and lets you change the figures that place its hands while the
game draws them, then exports the figures you settled on.

It is the game itself, not a separate renderer: the arm mesh builder, the hand
layer's depth and the draw order are the ones the player sees, so a finger that
clips in the lab clips in play. It is never shipped: the packaging tools refuse
a lab build, and an ordinary build compiles none of it.

## Build and run

Windows, with the `goldeneye` Docker image and your `baserom.u.z64` in this
checkout or the main one:

```powershell
python scripts/port/pose_lab.py build
```

```powershell
python scripts/port/pose_lab.py run
```

`build` configures `-DGE_POSE_LAB=ON` in its own tree, `build_win/pose-lab`,
with the main tree's options and without Sentry. The player's executable in
`build_win` is never touched, so the lab can be built and run while a game is
open. A fresh tree takes about a minute and a half; a rebuild, seconds.

`run` opens a 1600x900 window. The game takes no input there: the mouse and
keyboard belong to the panel. There is no sound. Close the window to leave.
The scene is up as soon as the stage has loaded: the lab skips the mission's
overview camera, its fade to black and Bond's walk-on, which took about
eleven seconds together, and shows no fade in and none of the game's
messages.
`--env GE_POSE_LAB_SCALE=1.5` makes the panel larger.

The panel is a sidebar down the left edge, and the scene has the rest. The
game's picture is a wide view whose middle 4:3 is the gallery's review
frame; the lab moves the whole picture right until that frame ends at the
window's right edge, so at 1600x900 the frame fills the 1200 pixels beside a
400 pixel sidebar and none of it is covered. What is left of the frame is
under the sidebar: the arrow in the sidebar's title bar folds it away to
show it. What was right of the frame is off the window. A larger panel
scale, or a window narrower than 16:9, makes the sidebar cover the frame's
left edge.

Everything a run writes stays in `build_win/pose-lab-run`, which Git ignores:

| File | What it is |
| --- | --- |
| `pose-lab-export.json` | the export, which the lab also loads when it starts |
| `pose_ITEM_…_bNNN_….bmp` | pictures, named for the gun and the blend (`b050` is half raised); `_orbit` marks one taken from the orbit camera |
| `pose-lab.log` | the game's log |
| `midas.ini`, `pose-lab-panel.ini` | the lab's own settings and the panel's place |

`python scripts/port/pose_lab.py png` writes a PNG beside each picture, for a
viewer or an agent that does not read BMP. The pictures are ROM-derived: keep
them out of Git.

On another system, configure a video tree with `-DGE_POSE_LAB=ON` and start it
with `GE_POSE_LAB=1`, a windowed `midas.ini` holding `render_thread=0`, and
the variables `lab_environment` in `pose_lab.py` sets. Without `GE_POSE_LAB`
in the environment a lab build plays as the ordinary game.

## The panel

**Fixture.** The gun, the wardrobe, Hip-Fire Arms (FORK-075), Original models
(no generated arms or replaced sleeves, as the gallery's stock cells) and the
ADS blend, 0 at the hip to 1 settled. Scrub the blend slowly: a hip fit fades
out as the gun rises, and that is where hands have clipped before. The scene
is the gallery's: no sway, recoil or bob, a neutral background, and the
watch's hands stopped.

**Camera.** The orbit camera turns the gun, hands and arms about the gun's
origin (on the KF7, beside the trigger grip), so you can look at a grip from
its side, from above or from the muzzle.

- On the scene (anywhere off the panel): drag with the left button to turn,
  drag with the right or middle button to move the subject across the view,
  and roll the wheel to step back or in. The first drag or side button also
  steps the camera back 60 view units, since the gun is too near the eye to
  be seen whole from its side.
- Left, Right, Top, Below and Front are quarter and half turns. Turn, Tilt,
  Step back and Move are the same figures as rows, for exact views.
- Player's view turns the orbit off and puts everything back.
- The Orbit camera checkbox alone, with nothing turned, keeps the player's
  eye but depth tests every surface. That shows what the geometry itself
  hides, where the game's own draw order (the long guns below a settled ADS
  draw in painter's order, and a hip hand marked Behind the gun is drawn
  first so the gun covers it) would show something else.

Only the first-person gun pass is turned. What the orbit camera shows is the
same vertices the player's view draws, so a finger inside the wood there is
inside it in play. What it cannot tell you is what the player sees: check
that with the orbit off.

**Handles.** Pick one of a gun's three-part figures, then drag it on the
scene instead of by number:

| Handle | Figure it moves | Where its arrows sit |
| --- | --- | --- |
| Trigger grip, Support grip | the grip points | that hand's palm |
| Support offset | the hip fit's offset | the support palm |
| Trigger elbow, Support elbow | the elbow targets (shared by gun class) | that elbow |
| Elbow offset | the hip fit's elbow offset | the support elbow |

- Three arrows appear at the hand or elbow: red is the figure's x, green
  its y and blue its z. Each points the way that part moves the hand or
  elbow in the view you have, which is not always along a screen axis: a
  figure is in the weapon's or the arm's own space.
- Drag an arrow along its length. The figure's row changes as you drag, and
  the hand follows the pointer along the arrow. The row turns amber and can
  be reset or typed over as before.
- An arrow that points at the camera is a faint ring and cannot be dragged.
  Turn the orbit camera, or use the row.
- The white dots are the palms and elbows of the generated arms, shown
  whether or not a handle is picked.
- A drag that starts on an arrow moves the figure; one that starts anywhere
  else on the scene turns the camera. If a hand is under the sidebar, move
  the subject (right drag, or Move) or fold the sidebar away.
- A dragged figure is kept to thousandths of a unit, so an export reads as
  a table row would be written.
- The hip fit's two handles act where the hip fit does: at the hip. As the
  gun rises the fit fades, the same pointer travel changes the figure more,
  and at a settled ADS their arrows are rings.
- A pistol has no handles: its hands are the weapon model's.

There are no handles that turn a hand; see what the lab cannot do.

**Figures.** One row for each figure the game uses for that gun. Drag a figure
to change it; Ctrl+click types a value. A changed row is amber and has a Reset
button. The `(?)` beside a row says what the figure does, what the game has
and where the game keeps it. The gun list marks a gun with a change with `*`.

| Section | The game keeps it in | Figures |
| --- | --- | --- |
| Grip points | `sAdsGrips`, `port/src/ads_hands.c` | trigger and support palm centres, weapon-local |
| Hip fit of the support hand | `sAdsHipGrips`, same file | offset, cant, elbow offset, behind the gun, tilt, forearm girth, wrist depth and width |
| Arm, shared by gun class | `adsArmScale` and `adsElbow`, same file | arm scale, trigger and support elbow targets |
| Gun in ADS | `sAdsPoses` and `portAdsWeaponRoll`, `port/src/joy_port.c` | sight height, eye distance, pitch, sight X, roll |

A pistol shows only the last section: its hands are part of the weapon model
and are protected ([the arm contracts](arm_rendering.md)).

**Actions.** Export writes the file. Load reads it back. Reset gun and Reset
all return figures to the game's. Picture saves the view without the panel;
Pictures of the raise saves five, at blends 0, 0.25, 0.5, 0.75 and 1. A
picture is taken with the review frame in the middle of the window, as the
gallery's are, so the scene jumps left while one is taken and comes back.

## What the lab cannot do

- **Pose fingers.** Each generated hand is one rigid closed hand. The lab
  moves, rolls and scales it; it cannot curl a finger.
- **Turn a hand freely.** A hand's direction comes from its elbow, cant and
  tilt. A free rotation would be a new figure in the game, so the handles
  move a hand or an elbow and none turns one.
- **Change one gun's arm scale, elbow targets or roll in the game as it
  stands.** The game sets those by rules over groups of guns, not by a table
  row. The lab tries a figure for one gun so you can see it; taking it into
  the game means a new per-gun rule, which the export says.
- **Drag a figure that is one number.** Cant, tilt, girth, the wrist's depth
  and width, the arm scale and the ADS pose have rows only.
- **Show the far side of a stock model.** The game's gun and hand models have
  only the faces the player sees, so from the orbit camera a gun can be open
  on its right or at its muzzle, and a generated arm ends at its elbow. Their
  lighting also stays the player's: it does not follow the orbit camera.
- **Keep every overlay steady from the orbit camera.** A gun's coplanar
  overlays (the rocket launcher's lettering) are drawn in painter's order in
  play; depth tested, they can flicker. Parts that come nearer than the near
  plane are cut off; step back. The subject can also run past the review
  frame: under the sidebar on its left, and off the window on its right.
- **The taser, watch laser and throwing knife.** They turn native models by
  their own paths and are not in the gun list.
- **The sniper rifle at a settled ADS.** Its scope hides the gun and hands,
  as in play.

The lab is for the mouse and keyboard only. A gamepad and browser touch are
deliberately unsupported: it is a development tool with number fields, and it
is not in the browser build.

## The export

`pose-lab-export.json` lists each gun with a changed figure:

- `changed`: each changed figure with its `key`, the `source` the game keeps
  it in, `was` (the game's figure), `now` (yours) and `about`.
- `rows`: the gun's rows of `sAdsGrips`, `sAdsHipGrips` and `sAdsPoses`
  written as C with your figures, each marked `changed` or not.
- `figures`: every figure as the lab has it.
- `pictures`: the pictures taken of that gun in the run.

The file also names the build it came from, and its `view` records what the
lab showed when it was written, the orbit camera's figures included. Loading sets the `changed`
figures and nothing else; a figure whose `was` is no longer what the game has
is still set, and the panel says how many there were. A figure the game
already has, to the thousandth, is left as the game's and counted as
`already in the game`: that is what an export says once it has been applied
and the lab rebuilt.

### Taking an export into the game

Give an agent the file and ask it to apply it. It should:

1. Read [the arm contracts](arm_rendering.md) and the FORK-075 and FORK-113
   entries of `FORK_CHANGES.md`.
2. For each gun, replace the changed rows in `sAdsGrips`, `sAdsHipGrips` and
   `sAdsPoses` with the ones in `rows`. A gun without a row in `sAdsHipGrips`
   gets a new one. Keep the comments beside a row true. A figure with more
   than three decimals (an export from before drags were kept to
   thousandths) is rounded to three. Check the FORK entry that last set the
   figure: if the export undoes a change that entry made for a stated
   reason, tell the owner, with the gallery's images of that gun.
3. For `arm.scale`, `elbow.*` and `ads.roll`, stop and ask the owner: those
   need a new per-gun rule, and a wrist scale needs the owner's request.
4. Update the figures `scripts/port/test_ads.c` and
   `scripts/port/test_hip_arms.c` lock, and the prose in `arm_rendering.md`
   that names the old ones.
5. Run `bash scripts/port/test_ads.sh` and `bash scripts/port/test_wardrobe.sh`,
   run `python scripts/port/hand_gallery.py review` and look at the cells it
   lists, and record the change in `FORK_CHANGES.md` under the feature it
   refines.

## Checking the lab itself

```powershell
python scripts/port/pose_lab.py selftest
```

A hidden run of about 6 seconds in `build_win/pose-lab-selftest`: it changes
the KF7's hip fit, clicks the panel's ADS button with a mouse event sent
through the game's event loop, takes pictures before and after the change and
at the settled ADS, drags the scene to turn the orbit camera and takes a
fourth, picks the Trigger grip handle and drags its longest arrow 60 pixels,
exports, resets, loads the export back and compares, and saves the window
with the panel and the arrows on it (`pose-lab-panel.png`). The handle's
drag passes only if the figure moved by the 60 pixels divided by the arrow's
pixels a unit, to within a tenth, so it fails when the arrows are drawn
somewhere the hand is not going. The launcher also fails the run when the
changed fit, or the orbit camera, draws the same picture as before. It
prints `Pose Lab selftest PASS` or what failed. Delete the folder
afterwards.

Without a ROM, `bash scripts/port/test_pose_lab.sh` checks the figure store,
the export file, the raise pictures, the orbit camera's matrix and the
handles (the probes' steps and what they restore, the window map and the
arrows it gives) at both pointer widths, and
`python scripts/port/test_pose_lab.py` the launcher.

## How it is built in

- `port/include/port_pose_lab.h` is the contract. Each lookup of a figure
  passes what it read through `portPoseLabFilter` (the `PORT_POSE_LAB_F` and
  `PORT_POSE_LAB_V` macros), which remembers it as the game's own and hands
  back the lab's if it has one. In an ordinary build the macros expand to
  nothing.
- The hooks are in `port/src/ads_hands.c` (grips, hip fit, arm scale, elbows,
  and the handles' probe), `port/src/joy_port.c` (the ADS pose row and roll,
  and the fixture, which rides on the gallery's and turns off the fade in
  and the game's messages), `src/game/bondview2.c` (the lab ends the
  mission's two intro cameras at once, where the icon worker already does,
  and the fade to black between them),
  `src/game/gunfire.c` (the
  fixture's still pose follows the blend part way up, the orbit camera and
  the handles, below), `port/fast3d/gfx_sdl2.cpp` (the panel's events, its
  draw before the swap, and the picture's name) and `port/fast3d/gfx_pc.cpp`
  (where the gun pass lands in the window, and the picture's move to the
  right in `gfx_start_frame`, which uses the pillarbox's own offset and
  present rectangle at the picture's full width). A change to them that
  could move the gun, hands or arms in an ordinary build gets the hand
  gallery's before-and-after review.
- `tools/pose_lab/` holds the lab: `pose_lab.c` (the gun list, the figures
  and the store), `pose_lab_file.cpp` (export and load), `pose_lab_ui.cpp`
  (the panel), `ads_hands_lab.h` (the part of `ads_hands.c` only the lab
  compiles), `pose_lab.cmake`, and Dear ImGui 1.93.1 unmodified under
  `third_party/imgui` (MIT). Nothing there is a gallery input.
- The orbit camera is three hooks in `gunRenderFirstPersonGunModels`
  (`gunfire.c`), each a macro that is a constant or its own argument in an
  ordinary build. `PORT_POSE_LAB_ORBIT` puts the orbit before the projection
  given to `portAdsBeginHandLayer`, the one matrix the gun, the native hand
  and the generated arms are all projected through, so none of the arm code
  knows about it. `PORT_POSE_LAB_ORBIT_ON` makes every gun take that depth
  tested layer, and leaves the long gun's painter's-order tag off. The matrix
  is `portPoseLabOrbitProjection` in `pose_lab.c`.
- The handles work by asking the game, not by redoing its arm maths.
  `PORT_POSE_LAB_HANDLES` in `gunfire.c`, straight after the hand layer
  begins, runs `portAdsPoseLabHandles` (`ads_hands_lab.h`). It emits a
  `G_NOOP` tagged `0x6B`, then runs `adsDrawHands` up to four more times as
  probes: once with the figures as they are, and once each with the picked
  figure's x, y and z one unit larger. In a probe, `PORT_POSE_LAB_PROBE` in
  `adsDrawHands` hands the lab each hand's palm and elbow and skips the
  drawing; the figure is put back when the probe ends. At the tag the
  renderer (`gfx_pose_lab_screen_map`, `gfx_pc.cpp`) gives the lab the
  projection in force and the map from clip space to fractions of the
  window, pillarbox and render scale included. The panel projects the
  probes' points, draws each arrow from the plain point toward the one a
  unit away with Dear ImGui's background list, and turns the pointer's
  travel along an arrow into the figure's units by the arrow's pixels a
  unit, as they were when the drag began. Whatever the figure does to the
  arm, the arrow shows it, in the player's view and the orbit camera's
  alike. A new three-part figure gets a handle by a row in `sHandles`
  (`pose_lab.c`): its figure, its hand, and palm or elbow.
- A new figure: add it to `enum PortPoseLabParam` and `sParams` in
  `pose_lab.c`, pass the lookup through the macro, add it to the prime
  (`joyPortPoseLabPrime` or `portAdsPoseLabPrime`), and to `kRows` in
  `pose_lab_file.cpp` if it lives in a table row.
- The panel draws on the thread that owns the GL context, so the lab's
  settings turn the render thread off. Dear ImGui's GL backend reads driver
  state back every frame, which the game's own per-frame code must never do;
  the lab is not a build to measure frames with.
