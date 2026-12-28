# FORK-072 — Noclip: Quake-style flight through walls

**Status:** Implemented on 2026-11-10 at the owner's request. They play-tested
the first Windows build and asked for rise / fall controls and faster flight,
then play-tested the revised build; committed and pushed to `main` on
2026-11-10. Flying around Dam they saw much of the map vanish slightly too
high or low, so the view distance below was added; they play-tested it and it
was committed and pushed to `main` on 2026-11-10. The room-matrix range fix
for the stray polygons it caused at Dam's spawn was committed and pushed on
2026-11-11 after the owner reviewed it. Linux, Steam Deck and browser builds not
run locally.

Inherited behaviour: Bond always stands on a stan floor tile. `MoveBond`
(`bondview2.c`) turns the head animation's step into a move offset and
`bondviewCalcUpdatePlayerCollision` tests it against the tile edges (walls),
objects, doors and characters; `bondviewUpdatePlayerY` then sets his height
from the tile and applies gravity. The tile also gives his room, which
drives room registration, the rooms drawn and room objectives. The game's
own debug "collisions" switch (`obj_collision_flag`) only drops object,
door and character collision; walls stay.

**Iron Sights > Aiming and Movement > Allow Noclip**
(`[display] allow_noclip`, default 0) lets the new **Noclip** control
(`[input] noclip`, keyboard default N, pads unbound, rebindable in Controls
on the watch and in the Options folder) toggle flight for the player whose
control pressed it:

- While flying, the walk step has its forward part tilted along the view's
  pitch (`portNoclipFlyStep`): looking up climbs, looking down dives,
  sideways stays level. It is then scaled to 3x (`PORT_NOCLIP_SPEED`), or 12x
  while Walk / Sprint is held (`PORT_NOCLIP_SPRINT_SPEED`), at the owner's
  request after play-testing the first version. `portJoyPortMoveScale` returns
  1 while flying, so the
  walk animation (and its head bob) keeps its normal speed and Sprint,
  Ludicrous Sprint and ADS slowdowns do not apply. Bond moves there with no
  wall, object, door or character test and no gravity.
- Held **Noclip Up** (`[input] noclip_up`, keyboard default Space) rises and
  **Noclip Down** (`noclip_down`, unbound) or Crouch Hold (Left Ctrl) falls,
  at 10 units a field times the same 3x / 12x (`PORT_NOCLIP_CLIMB`,
  `portNoclipClimbFor`); both together cancel. While flying, the crouch step
  (`portJoyPortCrouchStep`) keeps Bond standing instead of crouching, and a
  crouch toggle press is dropped.
- Each tick the highest floor tile below his feet
  (`stanFindTileBelowPos`) becomes his tile, with
  `bondviewUpdatePlayerRoom` and `objectivestatusCheckRoomEntered`, so his
  room, the drawn rooms and room objectives follow him. Above no floor (under
  the level or outside it) he keeps the last tile and room.
- Pressing it again drops him onto the floor below through the normal
  gravity, or, with none below, puts him back where he last flew over one.
- A **NOCLIP** label shows at the top right of his view while flying; a
  press when Allow Noclip is off pops up where to turn it on.
- Never in demo playback, in the tank or once dead (each of those lands him);
  turning the setting off lands every flier; each stage starts on foot
  (`initBONDdataforPlayer`). Tank entry is unavailable while flying.
- **View distance while flying.** Inherited, the rooms drawn come from a
  portal walk from the camera's room (`bg.c`): portals behind the camera's
  side, outside the parent's screen box or past 0.9 of the far distance are
  dropped, and the walk stops at 16 hops. A flier's room is the floor's below
  him, so above the walls or under the floor whole rooms dropped out, and
  Dam's far distance (15,000, fog from 99.5% of it) cut off the rest. Now,
  while any player flies, every room is appended to the drawn set with a
  full-screen box after the walk (`portNoclipAllRooms`, beside the inherited
  `GE_FORCEROOM` diagnostic; at most 150 rooms, inside the 204-entry table),
  and **Noclip View Distance** (`[display] noclip_view`, Normal 1 / Far 4,
  default / Maximum 10) multiplies the level's far distance in
  `fogLoadCurrentEnvironment` before its fog, room cull radius and character
  fade are derived, so they stretch together; fogless levels scale their
  fixed 15-10,000 range. The fog reloads (`portFogReapply`) when
  flight starts or ends or the setting changes. The fog is shared, so in
  split-screen one flier stretches it for everyone.
  The owner then saw the screen fill with stray polygons when flying started
  at Dam's spawn. A room's matrix stores its offset from the camera anchor as
  16.16 fixed point (`setupRoomTransformationMatrix`), so a room more than
  32,767 units away on any axis wraps and draws at the camera; the stock far
  cull never reaches such rooms, but the raised far distance did. While flying,
  rooms outside +-32,000 on any axis (`portNoclipMatrixOffsetFits`) are now
  dropped from the drawn set, whether the walk or the append added them (121
  of Dam's 136 rooms remain at its spawn).
- Mission records and unlocks are unaffected, as with the game's own cheats,
  which do not block saving either.

**Hooks:** `MoveBond` calls `portNoclipTick` after `bondviewProcessInput`;
the on-foot branch calls `portNoclipMove` and jumps past the collision and
step-height code (`port_noclip_moved`) while flying; `bondviewUpdatePlayerY`
is skipped while flying; `initBONDdataforPlayer` (`player.c`) resets the
player; `portHudDraw` draws the label; `bg.c`'s visible-room pass appends
every room while flying; `fogLoadCurrentEnvironment` (`bgfog.c`) loads with
the view multiplier and keeps the unscaled record for `portFogReapply`,
defined beside it. All game-side hooks are inside
`#ifndef TARGET_N64`. The actions are appended as `PORTACT_NOCLIP` (28), `PORTACT_NOCLIP_UP`
(29) and `PORTACT_NOCLIP_DOWN` (30; 33 to 35 on the `upstream-1.1.0` branch, where
upstream 1.1.0's 28 actions come first, FORK-148) in `joy_port.c`, with
`portJoyPortNoclipPressed` and `portJoyPortNoclipControls`, the pad-map names in
`input_pc.c` (`PM_PORT_LAST` + 30) and Controls rows in
`port_watchpages.c`'s shared `sBindsAllExtra`. The option registers in
`port_options.c`, the folder (`front.c`) and watch rows, help
(`port_option_help.c`, which also names noclip in the page description),
`tools/midas_ini_help.txt`, the default midas.ini writer (`video.c`) and
README.md.

**Input:** keyboard (N, Space, Left Ctrl), mouse (bind buttons) and gamepads
(bind `padN_noclip`, `padN_noclip_up`, `padN_noclip_down`) can toggle it and
rise or fall; a pad's crouch hold also falls. Browser touch has no Noclip control: the
touch overlay sends only the controls it draws, and adding a button needs a
native touch context, overlay control and fixture audits; deliberately left
for later. A browser keyboard's N works. The optional launcher, whose bind
list did not have it, was removed on 2026-12-27 ([FORK-148](FORK-148.md),
UPS-001).

**Sources:** [header with the pure rules](../port/include/port_noclip.h),
[setting, flight and hooks](../port/src/port_noclip.c), the
[ROM-free test](../scripts/port/test_noclip.c) (included by `test_ads.c`) and
the [in-game audit](../scripts/port/audit_noclip.ps1). `GE_NOCLIPDBG=1` logs
flight starts, landings and positions; `GE_NOCLIPDBG_PITCH=deg[,ticks,deg2]` holds the
view pitch while flying (switching after that many ticks), for the audit only;
the audit's `-View` and `-MaxFps` set the view distance and frame cap,
`-UserIni` copies `build_win\midas.ini` and links its HD texture pack (the
junction is removed when the run ends), `-Intro` plays the mission intro and
`-Set` overrides midas.ini keys.

**Checks:** in the `goldeneye` Docker image, `test_ads.sh` passes with the
new test: the fly step (level, climbing, diving, sideways and turned
facings); the gates; the default, toggle row, bind slot 28 and default N; a
press while not allowed only pops the hint; flight follows the floor below
and keeps the last tile above none; landing with no floor restores the last
footing and with one leaves him to fall; 3x flight and 12x with Walk /
Sprint, with the native move scale held at 1; Space rises, Crouch Hold or
Noclip Down falls, both cancel, and Crouch Hold does not crouch while flying;
binds 29 and 30 default to Space and unbound; demo playback, the tank,
turning the setting off and a stage reset land him. `test_hud.sh`,
`test_states.sh`, `test_upstream_merge.sh`, `test_wardrobe.sh`,
`settings_placement.py` and `bright-builds-check.ts all` pass. In game
(isolated Windows build, `audit_noclip.ps1` on Dam; the first version, at
1x, unless noted): walking at a point
about 3,200 units away, noclip went straight through to it while the same
walk without it (press refused) stopped against a wall at x 17,410; held at
+30 and -30 degrees, Bond climbed and dived about 272 units over 502 along
the ground; turning it off in the air dropped him back to the floor (feet
-107), and turning it off under the terrain put him back at his last
footing. With the 3x speed, an unheld flight covered about 1,760 units a
second where the first version covered about 590, and ten one-poll Noclip Up
presses raised his feet 300 units (30 a tick). A capture showed the NOCLIP
label and the level drawn around him
high on the cliff. The hand gallery was regenerated for the `bondview2.c`
and `port_hud.c` input changes with no changed image cells, and
`hand_gallery.py verify` passes. View distance (ROM-free): every room while flying, the
multiplier's clamp and default, fog reloads at 4 on take-off, at 10 and 1 as
the setting changes and at 1 on landing. In game, climbing at 25 degrees and
then diving at -35 over Dam: the stock build drew only fog-blue sky where
this one draws the cliffs and terrain; `GE_ROOMLIST` showed 2-10 rooms
before and all 136 of Dam's while flying, `GE_FOG_AUDIT` the far distance
reloaded at 150,000 for Maximum, and no fatal or table errors. At the spawn
point (60 FPS cap, `GE_HITCHMS=1`) GL time per frame went from 6.5 ms on
foot (about 370 draws) to 12.4 ms flying at Maximum (about 656). Not checked:
split-screen, other stages, guards' reactions, rooms far outside the level,
and slower GPUs. Stray polygons at the spawn: reproduced with the owner's
settings (HD pack, MSAA, reflections, 120 Hz, render thread) by skipping the
intro and flying at once, and also with defaults, but not at Normal view;
unaffected by reflections, the HD pack or 16 times the room memory; drawing
only rooms near the camera removed it. With the range check, the same runs at
Far and Maximum draw cleanly and the dive over Dam still shows the cliffs.
The hand gallery was regenerated for the `bg.c` and
`bgfog.c` input changes with no changed image cells.

**RetroAchievements (2026-12-23, [FORK-136](FORK-136.md)).** In a build with
RetroAchievements, achievements pause while Allow Noclip is on, and until the
next mission once it has been on in one, since the ground flown over is kept.
