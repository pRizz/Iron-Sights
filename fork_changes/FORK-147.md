# FORK-147 — Mission Status Mark: a check when the mission can be finished, a cross when it has failed

**Status:** implemented on 2026-12-26 at the owner's request, who chose the
two animations from six browser prototypes (the check that draws itself and
flashes, and the cross that lands with a thud, made gentler at their word).
The owner play-tested it twice the same day and asked for its edges, its
strokes' join and outline, and its place among the achievement marks, the
objective card and the achievement pop-ups to be changed; those are made
(the last as one grid for the four, chosen from mock-ups, which the owner
then played and approved), and the challenge marks to hide with the mark
during a hit; a play-test of that last change is not done. See Validation for what was and was not run.

**Inherited behaviour:** the game shows an objective's new status once, as a
line of text, and lets play go on after an objective has failed: nothing on
screen says the mission can no longer be completed, or that everything but
the exit is done, unless the player opens the watch. FORK-008's Objective
Alerts say both when they happen, on a card that is gone after 3.5 seconds.

**Now:** **Iron Sights > HUD Additions > Mission Status Mark**, on by default,
is the row under Objective Alerts in the Options folder and the watch
(`[display] mission_status_mark`). In a solo mission it draws one small mark,
11 units across, at the top right of the view, and at the right end of an
objective card while one is up:

- A green check in a circle (`0x6edc7d`) while every main objective is
  complete and the mission can be finished: the state FORK-008's "All main
  objectives complete" cue announces, worked out by the same
  `portMainObjectivesComplete`.
- A red cross in a circle (`0xe23c38`) while an objective the difficulty asks
  for reads failed (`portMissionObjectiveFailed`). A failure wins over the
  check, since that state is never ready.
- Nothing otherwise, in multiplayer, and wherever the fork's HUD additions
  are hidden (cutscenes, the watch).

The game works both states out again every frame, so the mark follows them:
a check goes when Natalya stops following on Bunker 2, and a cross would go
if a script ever cleared a failure. A mark that is no longer true fades over
300 ms; a check gives way to a cross by fading first. The mark shows only
what the game itself declares: a dead end the game never flags (no remote
mines left for Facility's tanks) shows nothing.

**The entrances.** The check's circle is drawn round from the top over 0.4
s, then its short and long strokes by 0.72 s; the finished mark flashes
white, swells by a seventh and sends a thin ring outward to 1.8 radii, all
over by 1.2 s. The cross arrives whole, half as large again and transparent,
lands in 0.16 s, gives by a twentieth, sways by a twentieth of its radius
and sends a fainter ring to 1.6 radii, over by 0.6 s. Either dims to 55%
between 2.3 and 2.9 s and stays. The prototypes' thud began at 2.4 times its
size with a shake of a seventh of a radius; the owner asked for a gentler one.

**The mark waits for its card.** With Objective Alerts on, the cue or the
failure's card can be waiting behind another alert; the mark then waits too
and makes its entrance as its card appears. A mark already drawn stays
through a later card's wait. With Objective Alerts off there is no card and
the mark comes at once. Its animation advances where it is drawn, so a mark
earned while the HUD is hidden makes its entrance when the HUD returns. A
restored suspend point starts it again, since the restore resets the HUD.

**Place.** Its corner box is 8 units in from the view's right edge and 7
under its top, 3 under the NOCLIP label (FORK-072) and the subtitle bar
while they show. With HUD Layout Wide the corner is at the window's right
edge, as the ammo is, and moves in by the browser's right safe-area inset
there. The browser's touch controls have nothing at the top right.

**On the objective card.** While an objective card (FORK-008) is up, any
card, the mark is drawn on it: 5 units in from the card's right end, on its
middle line, over the card. It makes its entrance there when its own card
brings it. It stays through a card's change to the next one waiting, and as
the last card fades (its last 300 ms) the mark moves to its corner over the
same 300 ms, eased at both ends; a card that comes later brings it back the
same way. With Objective Alerts off there is no card and the mark is always
in its corner. Under HUD Layout Wide the card stays in the 4:3 area and the
corner is at the window's edge: the mark's anchor reaches the edge by the
share of the way it has gone, so it travels in one line. The card's text is
cut 19 units short of its right end, clear of the mark.
The owner chose this ("A") from four mock-ups after the second play-test,
where the mark sat in the band above the card: the card began 28 units down
and ended 24 from the right edge, so the mark and the challenge marks
floated over its corner with three right edges among them.

**One grid for the top right** (owner request, 2026-12-26; "Grid 1" of two
mock-ups, the other being the objective card as a card of the pop-ups'
column). The mark, FORK-136's challenge marks, the objective card and the
achievement pop-ups and cards now share one margin and one top line:

- **One margin, 8 units** from the view's right edge: the corner's row, the
  objective card's right end and the pop-ups' column all end there. The
  card had ended 24 units in; it is now the view's width less 16, from 8
  units in on the left.
- **One top line, 24 units** under the view's top
  (`PORT_HUD_OBJECTIVE_TOP`), for the objective card and, as before, the
  pop-ups. The card's had been 28. The mission clock, the FPS counter and
  the subtitle bar still push the card down as they did, and so does the
  corner's row when the NOCLIP label or the subtitle bar has pushed that
  down to it (`portHudObjectiveTop`), since the card now reaches under it.
- **The corner's row**, 7 to 18 units down, holds the mark and the
  challenge marks' panel, never the column. The panel ends at the margin
  while the mark is away (none, or on a card) and 4 units left of the mark
  while it is in its corner, moving over by the mark's share of the corner
  (`portHudMissionMarkRow`) as the mark arrives or leaves, in whole units.
  The pop-ups start on their top line, or 3 under an objective card.
- **One panel.** The objective card takes the pop-ups' and the Suspend
  Points notice's shade (`0x10171a` at 230 of 255; it had been `0x10171c`
  at 218) and their 7 units of padding before its text (8). Text sizes are
  as they were.
- **HUD Layout Wide.** The row and the pop-ups' column are both at the
  window's right edge (the column had stayed in the 4:3 area); the
  objective card stays centred, so its right end is not theirs there.

- **The row hides as one** (owner decision, 2026-12-26). The game turns its
  HUD messages off for the health display after a hit, and for scripted
  moments, and the fork's HUD, the mark with it, is not drawn then. The
  challenge marks were, so a hit left the H alone in the corner. They now
  follow the same switch (`portHudCornerRowShown`, the player's
  `hudmessoff`), so the whole row goes and comes back together. The
  pop-ups and the challenges' open cards stay, as notices. The other
  choice put to the owner was the mark kept through a hit.

`portHudDrawFpsCounter` lays the corner out every gameplay frame, mark or
no mark, and hands it on with the mark's share and whether it is anchored;
`portRaToastRender` takes it (`portHudTakeMissionMark`) and anchors its
whole column at 2. In a frame with no gameplay HUD the challenge marks head
the column as FORK-136 first had them. Left as they are: the panel's left
end can meet the centred Suspend Points notice for the moment that shows,
and the FPS counter is at the window's left edge, not the card's.

**Drawing.** Four new shapes of the HUD's shared line drawer
(`G_HUD_VECTOR_EXT` 10 to 13, `gfx_ge_vector_overlay`): a circle drawn over
a share of its round and, in it, a check (10) or a cross (11) drawn over a
share of its two strokes, in one stroke width; 12 and 13 are the dark
outlines that go under them. Each frame the mark is two commands, the
outline at 55% of the mark's opacity and the colour over it, and a third for
the spreading ring during an entrance.

- The check and the cross are each one shape: a square where the strokes
  meet and an arm for each stroke that leaves it, as quads that share whole
  edges, with the soft edge as one band round the outline, mitred at its
  corners. No part is drawn twice. The first version drew two strokes that
  abutted, each with its own soft sides; where a side ran along the other
  stroke the two added up, and the owner saw a stronger line at the join of
  the check at 55%. While only the first stroke is drawn it is one
  rectangle, and the cross's second stroke is a rectangle of its own until
  it reaches the first.
- An outline is the same shape with every edge 7/18 of the stroke's width
  further out (0.35 units for the stroke of 0.9): the circle's stroke wider
  by that on each side, the square larger, the arms no shorter, so the
  strokes' ends and the corners where they meet have their dark edge too.
  The first version drew the dark stroke only wider, 0.7 units, and it
  stopped where the coloured stroke did, which the owner saw as the outline
  cut off at the check's ends and the cross's corners.
- The soft edge is half a raster pixel and a quarter of the stroke's half
  width, between 0.7 and 1.6 (1.0 for the colour and 1.4 for the outline at
  1080 lines); the other shapes keep 0.7. At 0.7 the colour ended against
  the dark stroke in steps, which the owner saw as aliasing at 1080 lines.
- The strokes' lengths use the height's scale both ways, so they stay at
  right angles in a stretched frame.
- With multisampling on, some pixels along a stroke's edge are a little
  brighter than its body: 153 to 157 against 140 in the dimmed cross's red
  at MSAA 2x, none at MSAA off, in hidden 1920x1080 runs. The soft band is
  shaded at a pixel's centre when only one of its samples is in the band,
  which reads its opacity past the stroke's. The overlay's other shapes
  build their soft edges the same way. Left as it is: the fix is a shader's
  interpolation or a GL state, which the render rules ask a benchmark of.

**Cost.** Not timed: a mark of a fixed shape through the existing overlay,
which the render rules ask no benchmark of. Its circle is the overlay's
arc, a segment every 4 raster pixels and never under 24: 144 triangles at
720 lines, 216 at 1080, 426 at 2160. The check adds 22 and the cross 34
(30 and 42 as two strokes). At rest that is two draw calls and 476 (check)
or 500 (cross) triangles at 1080 lines, 0.08 ms at FORK-111's 155 ns a
triangle, and 0.14 ms at 2160; an entrance's ring adds a third call and one
more circle for about half a second. Nothing is drawn until a mission can
be finished or has failed, and Mission Status Mark off draws nothing. It
adds no texture, shader or GL state; a run that drew both marks logged no
`ge: late load:` line, and with `GE_GLSHADOW_CHECK=1` reported 0 mismatches.
The challenge marks' panel, the objective card and the pop-ups are the
triangles they were, drawn elsewhere; under HUD Layout Wide the pop-ups'
column adds two anchor commands, and the mark's own anchor is the one
command it was.

**Achievements and the pool stress test.** It does not pause achievements:
it draws what the watch's objectives page already says. The pool stress
test leaves it out (`none`): one mark the renderer draws, kept in no pool.

**Hooks and overlap for later merges.**

- `src/game/front.c`: one row in `port_sheet_rows_is_hud`. No other
  upstream-owned file changes: the game's objective pass already calls
  `portHudObjectiveProgress` (FORK-008), which now also records the two
  states.
- `port/src/port_hud.c` is at the standards' 628-line limit, so the mark's
  glue is [`port_hud_mission_mark.inl`](../port/src/port_hud_mission_mark.inl),
  included before `portHudDraw`, and the `GE_HUD_AUDIT` log line that was
  inline in `portHudDraw` moved, unchanged in what it logs, to `phAuditDraw`
  in `port_hud_audit.inl`.
- `portHudSafeArea` is now a wrapper over a helper that takes the corner;
  the browser's `portWebSafeAreaTopLeft` likewise, beside the new
  `portWebSafeAreaTopRight`.
- `GE_OBJTEST` (FORK-104) gained `s<flags>`, which sets stage flags, so a
  hidden run can fail an objective with no route played.
- `port/src/port_ra_game.c` (FORK-136): `raChallenges` takes the corner's
  box, the mark's share and the state, and `portRaToastRender` asks for
  them and anchors the column. It includes `game/options.h` for the HUD
  anchor.
- `port/src/port_hud.c` (FORK-008's card): its width, left edge, shade,
  padding and text width, and the mark drawn after it rather than before.
  `port/src/port_mission_clock.c` (FORK-015's corner layout): the card's
  top line by name, and its clearance of the corner's row.

**Sources:** [state and animation](../port/src/port_mission_mark.c)
([header](../port/include/port_mission_mark.h)),
[target, colour and drawing](../port/src/port_hud_mission_mark.inl),
[the failed test](../port/src/port_objective_progress.c)
(`portMissionObjectiveFailed`), [HUD state and hooks](../port/src/port_hud.c),
[place and the top-right reservation](../port/src/port_mission_clock.c)
(`portHudMissionMarkLayoutTop`, `portHudMissionMarkBox`,
`portHudMissionMarkRow`, `portHudTakeMissionMark`, `portHudObjectiveTop`),
[the challenge marks on its row and the anchored column](../port/src/port_ra_game.c),
[the card on the grid](../port/src/port_hud.c),
[the four shapes](../port/fast3d/gfx_pc.cpp) and
[their command](../port/fast3d/gbiex_compat.h),
[the browser's right inset](../port/web/lifecycle.c), the setting in
`port_options.c`, `port_watchpages.c`, `port_option_help.c`,
`port_settings_reset.c`, `video.c` and `tools/midas_ini_help.txt`,
[the harness step](../port/src/port_objtest.c) and
[the tests](../scripts/port/test_hud_mission_mark.inl).

**Validation:**

- `bash scripts/port/test_hud.sh` passes at 32 and 64 bits in the
  `goldeneye` container. `test_hud_mission_mark.inl` covers the failed test
  and its difficulty filter, the wait for a card, both entrances' bounds
  frame by frame, leaving and returning, the place, the move between the
  card and the corner, the row it gives the challenge marks at every share,
  its fit on the card, the colours and the setting's default.
  `test_hud_corner.inl` and `test_hud.c` hold the card's top line at 24.
- The settings placement, settings reset, achievements fair-play, pool
  stress settings, PERF marker and Bright Builds checks pass, as does
  `test_harness_widths.sh`.
- The 64-bit gate in the `goldeneye` container: `lp64_diagnostics.py gate`
  (412 and 513 files compiled, 0 failed), `narrowing --check`,
  `unprototyped --check` and `lp64_pointer_types.py check` over
  `build/lp64/gate` and `gate-video`; on the host `lp64_casts.py check`,
  `lp64_overlays.py check --no-defects` (1670 sites, all reviewed) and
  `test_lp64_overlays.py`. The `gate-mingw` tree was not built.
- Seen in the Windows build, in hidden runs of Runway on Agent with
  `GE_OBJTEST="1100:c2,2000:s1024"` (the ignition key, then the flag that
  fails "Escape in plane"; 1024 is that objective's fail flag, read with a
  temporary log line): at 1280x720 with HUD Layout Wide, a frame in five
  showed the circle drawn round, the strokes, the flash and ring as the
  "All main objectives complete" card appeared, the dimmed check, then the
  cross arriving large, its flash and ring with "Objective B failed", and
  the dimmed cross, clear of both cards. At 960x720 with Objective Alerts
  off both marks came at once, at the band's top right. An earlier run
  that took the key during the intro, where FORK-104 notes the script does
  not see a collect, read "Find plane ignition key" as failed and showed
  the cross with that card.
- The same run logged no `ge: late load:` line, and one with
  `GE_GLSHADOW_CHECK=1` reported 0 mismatches.
- `python scripts/port/web_build.py video` built the browser target and
  its pause check passed (23 of 23 reviewed), so `portWebSafeAreaTopRight`
  compiles and links; it was not run in a browser.
- The owner's first play-test (2026-12-26, 1080 lines, HUD Layout 4:3,
  MSAA 2x) found the edges stepped, the mark oddly placed beside the
  achievement challenge marks (FORK-136), a stronger line where the dimmed
  check's strokes met and the dark outline cut off at the strokes' ends and
  corners. Each change was looked at in hidden 1920x1080 runs of the route
  above with the owner's settings, the mark's pixels enlarged 8 and 20
  times: the wider soft edge before and after; the one-shape check and
  cross through the draw-on (the first stroke alone, the elbow, the long
  stroke growing), the flash, at rest and dimmed, with one even colour
  across the join and the crossing and the dark edge round every end and
  corner.
- The first row beside the challenge marks (the panel left of the mark
  while it was drawn, in the column otherwise) was seen in the same runs
  with a temporary harness step that began a challenge and raised a pop-up.
  The owner's second play-test found the mark and the panel floating over
  the objective card's corner at the key pickup; a hidden run with the
  owner's settings showed why (the card's 28 and 24 above).
- The grid and the mark on the card were seen in hidden 1920x1080 runs of
  the same route with that temporary step (removed afterwards), with the
  owner's settings and with HUD Layout Wide: "Objective A completed" with
  the panel in the row at the margin, flush with the card's right end, and
  the pop-up 3 under the card, flush right; the check drawing itself on
  the "All main objectives complete" card; the card fading as the mark
  moved to its corner and the panel made room, the pop-up rising to the
  top line; the check fading and the cross landing on "Objective B
  failed", then moving to the corner. In Wide the mark travelled from the
  card in the 4:3 area to the window's edge, where the row and the pop-ups
  were. A pop-up with a badge was not seen there: a harness run has no
  achievements client.
- The row hiding was seen in a hidden 1920x1080 run with the owner's
  settings and two temporary harness steps (a challenge, and the health
  display started as a hit starts it; both removed afterwards): with the
  check in its corner and the H beside it, the hit took both away with the
  ammo while the pop-up stayed, and both came back together. `test_hud`
  holds `portHudCornerRowShown` for a clear switch and the hit's flag.
- Not done: the owner's play-test of the pushed grid's later change (the
  row hiding); a browser or touch run; the macOS
  and Linux builds; a view with the NOCLIP label or a subtitle bar beside
  the mark or over a card, whose spacing only the layout test and
  `portHudObjectiveTop` cover; the mission clock with the card at its new
  line; the Suspend Points notice beside the panel; a stretched frame.
