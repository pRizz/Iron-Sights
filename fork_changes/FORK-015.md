# FORK-015 — Mission timer cheat-target comparison

**Status:** Implemented.

Extended the inherited **Gameplay > HUD > Mission Timer** toggle rather than
adding a second timer. The inherited solo elapsed clock and fixed digit cells
remain; a saved best time for the live mission/difficulty appears beneath it
as `BEST 02:03`. No record and 007 mode omit that row (007's saved flag is not
a time). Campaign times have whole-second precision and a 1023-second ceiling,
shown as `BEST 17:03+` when capped (since FORK-098 only for a recorded
completion; the cap a harder completion leaves on an easier difficulty shows
no BEST). Since FORK-115 (2026-12-05) the row shows the time the debrief
compares the run with: the stock best, the Headshots Only record in a
Headshots Only run, or at a Relentless level that level's own best, which is
never capped. Records come from the selected campaign
folder, not a menu hover or a suspend point's older campaign contents. The
clock now occupies a dedicated top-left area at 4:3 and wide aspect ratios.
This replaces the inherited bottom-left placement, where elapsed/best rows
overlapped gadget names such as Bunker's watch magnet. Measured font height
(including the required trailing newline) determines row spacing and objective
panel clearance. The clock remains visible at its fixed top-left position during
dialogue. Native subtitles move below the complete clock block, including the
optional BEST row, with a four-unit visible gap above their background bar;
objective alerts appear immediately below the subtitles (FORK-008). This replaces
the earlier dialogue-time hiding behavior for speedrun timing. With the timer
disabled, subtitles retain their native position. Legacy half-size HUD scaling
shrinks the clock about the top-left corner; clearance rounds its bottom outward
before reserving the gap, so odd font heights cannot produce an overlap.
An applicable timed cheat-unlock target appears beside elapsed time as
`00:42:50 / CHEAT 02:40`. The target is green within time, amber during the last
ten whole seconds, and red beyond the deadline. Lookup uses the live stage and
difficulty with upstream's mission-folder mapping and target-time table, so
only the matching difficulty shows a target. Other difficulties omit that
target; supported difficulties can still show a best record. Already unlocked
cheats still have a practice target.
The comparison follows the existing whole-second inclusive unlock deadline.
This changes presentation, not objective, cheat eligibility or unlock rules.
The inherited mission clock supplies pause and suspend-restore behavior.
Existing solo/HUD visibility rules remain, including drawing independently of
Ammo On Screen. Pickup messages no longer reserve bottom space for the relocated
clock; gadget/ammo/weapon-strip spacing still applies.
The setting remains off by default (`[display] mission_timer=0`); the INI guide
now matches the actual video default, correcting its inherited claim of 1.

**Shared top-left corner (2026-11-15).** The browser's safe-area inset
(FORK-025) moved the show_fps counter into the clock, and HUD Scale already
halved the clock's 30-unit offset to 15, onto the counter. One layout in
`port_mission_clock.c` now places everything at the top left, so none of it
draws over another:
- **FPS counter:** `portHudDrawFpsCounter` replaces the body of bondview2.c's
  `portDrawFpsCounter`. It keeps the counter's place (three units in, window
  edge), adds the safe-area inset, and reserves at least three digits' width.
- **Mission clock:** starts four screen units after the counter's right edge,
  after HUD Scale (`portHudClockOffsetX`), and inside the safe area when it sits
  at the window edge (Wide HUD). On a desktop with a two- or three-digit counter
  and full-size HUD it does not move.
- **Subtitles:** also clear the counter when the counter reaches the text's
  columns (`portHudSubtitleTop(textX, textY)`); the bar spans the width, so a
  counter left of the text still draws over the bar as before.
- **Objective alerts:** also stay four units below the counter.
- **Debug readouts:** the testing-man position strip (`GE_DEBUGPOS`), show_input
  and `GE_WATCHDBG` rows start below the counter, the clock (BEST row included)
  and the NOCLIP label (`portHudDebugRowsTop`), where they used to start at a
  fixed `top + 0x11` and could cross the BEST row and the label.
- **Console notices:** messages shown while the console is closed (hotkey
  toggles) start below the lowest of these edges for the
  frame and inside the safe area (`conNoticeOrigin`, `port_console.c`); they
  used to draw on the counter and the clock. `port_hud.c` records the objective
  card's bottom (`portHudObjectiveCardBottom`) for this.
- **The top right:** `portHudTakeTopWideReserved` gives the lowest edge of
  what reached the view's right side at the top that frame (the subtitle bar
  and the objective card, which span the width, and the NOCLIP label), read
  and cleared like the edge above. The RetroAchievements pop-ups
  ([FORK-136](FORK-136.md), in no release yet) start below it; nothing else
  reads it.
- **Checked, already separate:** mission hints (mid-left), the NOCLIP label,
  the stock countdown and weapon strip (bottom centre), ammo, gadget names and
  pickup messages (bottom corners, existing clearances) and the weapon cards.
- **`GE_HUD_SAFE=x,y`:** simulates a safe-area inset in HUD units on native
  builds, for audits.

**Sources:** [timer rendering/layout](../port/src/port_mission_clock.c),
[clock interface](../port/include/port_mission_clock.h),
[console notices](../port/src/port_console.c), [FPS/debug-row hooks](../src/game/bondview2.c),
[small ammo-render hook](../src/game/gunfire.c),
[pickup-message spacing](../src/game/bondview2.c),
[target lookup/format/colors](../port/src/port_mission_clock.c), [HUD
API](../port/include/port_hud.h),
[campaign time API](../src/game/file2.h),
[setting/default](../port/src/video.c), [README](../README.md),
[INI guide](../tools/midas_ini_help.txt).
**Checks:** [HUD tests](../scripts/port/test_hud.c) cover stage/index resolution,
difficulty exclusions, saved-record stage/folder lookup and missing records,
formatting, deadline boundaries, warning colors and
restored-clock comparisons. Clock layout/visibility regressions cover regular
and taller fonts, saved-best presence, shifted viewports, Ammo On Screen off,
menu/multiplayer gating and visibility during dialogue. Full-stack layout tests
cover odd/even font metrics, one to six subtitle lines, saved-best presence,
shifted viewports, both HUD scales, native camera offsets and timer-off placement.
Native Statue Park captures verify simultaneous elapsed/cheat target, BEST,
three-line Trevelyan dialogue and immediate objective completion at 960x540 and
800x600 with the small HUD. A timer-disabled capture retains the native subtitle
position. The Windows build and HUD regressions pass.
The shared corner adds `testTopLeftCornerNoOverlap` in
[test_hud_corner.inl](../scripts/port/test_hud_corner.inl), which also takes the
objective/subtitle clearance test to keep `test_hud.c` in its length limit (2 to 5 digit counters,
four font heights, inset or none, both HUD scales, best row or none). Dam
captures at 1280x720 with show_fps and the timer: desktop (layout unchanged),
`GE_HUD_SAFE=24,0`, that inset with HUD Scale, desktop HUD Scale, and the inset
with `GE_DEBUGPOS` plus a Baked Lighting toggle notice. None overlap. The HUD
and ADS tests, the Windows build and `web_build.py video` pass.
[HUD audit](../scripts/port/audit_hud.ps1)
accepts a
mission, difficulty and timer switch plus an optional RAM-only `-BestSeconds`
fixture (`GE_HUD_AUDIT_BEST`) for targeted captures. Whitelisted gadgets can be
equipped through the native watch-selection path in this isolated diagnostic,
after opening AI finishes resetting equipment. Explicit ammo visibility and
retained stdout/stderr make gadget captures reviewable; temporary audit
executables are removed after exit (FORK-001). HUD, ADS and suspend-state
regression tests and Windows/Linux builds passed. Windows captures checked
the Dam Secret Agent 02:40 target at wide and 4:3 aspect ratios alongside text
and icon weapon strips, and elapsed-only output on Facility Agent. Warning
and expired colors are covered by unit tests; runtime captures cover the green
target. Linux was compile-checked. The main Windows executable was replaced
without retaining a previous build.

The 2026-10-25 spacing/typography follow-up passes HUD/ADS regressions and native
Windows/optimized Wasm builds. Native wide/4:3 and Edge captures verify Bunker's
watch magnet with elapsed/cheat/best rows separated above the objective panel.
Edge also checks half-size HUD, Ammo On Screen off and no saved best time,
without page errors. All four clock lookup/format/color helpers are unchanged
after extraction. Type checking, 146 browser unit tests and site/logo policy
checks pass. Both independent gallery passes reproduce 72 views/35 icons
unchanged; gallery integrity and eight workflow tests pass, with only source
fingerprint metadata refreshed. Private reproduction/capture evidence stays
under `build/hud-layout`.
