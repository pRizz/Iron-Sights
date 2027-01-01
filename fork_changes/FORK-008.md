# FORK-008 — Named objective notifications

**Status:** Implemented.

Added default-on **Objective Alerts** for solo missions. Queued notifications
show the objective letter, name and updated status, with completion/failure
colors. Disabling the setting restores the original messages. Notifications
reset with mission state and do not run as multiplayer objective alerts.
When every difficulty-active prerequisite is complete, a separate queued alert
says **All main objectives complete** and, on its second line, names what is
left: **To finish:** and the exit objective's own name, as the briefing gives
it (Dam's "bungee jump from platform", Runway's "escape in plane", Bunker 2's
"escape with Natalya"). The line is **Finish the mission** where the stage has
no exit objective (Bunker 1, Frigate, Statue, Control) or its last objective
is a casualty safeguard (Facility, Silo, Caverns); Streets names its pursuit.
Until 2026-12-26 the line was "Finish the mission" on every stage (owner
decision that day, with the hold below).
The progress check excludes listed final actions (including Dam's
bungee jump and Depot's train) and the casualty safeguards in Facility, Silo,
Streets and Caverns; Streets' pursuit objective is also an exit action. Any
failed objective suppresses the cue. Missions with no earlier prerequisite do
not show it at mission start. This is guidance only: the inherited objective
rules still decide mission success, and Objective Alerts still control whether
the cue appears. If progress becomes invalid, a queued cue is removed.
An exit objective that asks for more than reaching the exit holds the cue
(owner report, 2026-12-26). Bunker 2's and Archives' "Escape with Natalya"
pair the exit room with a stage flag: Bunker 2's is set once Natalya's cell
door has been opened and she starts to follow (`ai_12` in
`assets/obseg/setup/UsetupsevbZ.c`), and Archives' is set while she follows
and cleared when a shot scares her off (`chrAI_7` in `UsetuparchZ.c`). Both
stages' exit scripts end the mission on reaching the exit whatever the flag
says, so with every other objective done and Natalya still in her cell the
cue told the player to finish a mission that then failed. The rule reads the
stage's own objective records, with no table of stages: an exit objective
that has an enter-room record and a complete-condition flag waits for the
flag (`portExitStepUnmet`). One with a flag and no room is left alone, since
there the flag is the exit itself, and a prerequisite's flags are judged by
its status as before. On Bunker 2 the cue now appears when the last other
objective completes if Natalya is already out, or when her door is opened if
she was left for last. On Archives it is withdrawn while she has run off and
shown again when she rejoins. A listing of all 20 solo setups' objective
records found these two exit objectives only; the other stages' exit scripts
were not each read for a requirement that only the script knows.
The cue draws through the alert panel's existing text path, with no new draw
call. Its second line is at most 24 glyphs longer than "Finish the mission"
(Cradle's "settle the score with Trevelyan"), 48 triangles, about 7
microseconds a frame at FORK-111's 155 ns a triangle for the 3.5 seconds the
cue shows; Objective Alerts turns it off.
The description is normalized to lowercase only in its display copy: Bank
Gothic renders these as uniform small capitals, avoiding the taller initial
capital in sentence-case objective names. Original localized strings and queue
contents keep their spelling; native two-byte glyph codes are preserved. The
panel leaves space below the optional mission clock, including taller font
metrics (FORK-015). Alerts appear immediately during dialogue, below the actual
measured subtitle bar with a four-unit gap, so multiline subtitles (including
Statue Park's Janus conversation) stay unobscured without delaying the completion
signal used by speedrunners. With Mission Timer enabled, subtitles sit below
the complete elapsed/cheat-target/BEST block (FORK-015), and alerts sit below
those subtitles. Native subtitle rendering reports its final bar
bottom after HUD scaling, including regional fonts and camera offsets, and resets
that bound each render so hidden/expired dialogue reserves no space. Queue order,
alert lifetime and other HUD timers keep their normal behavior.
An expiring alert now fades out over its last 300 ms (18 timer units) instead of
disappearing abruptly: its panel, accent bar and both text lines share one opacity.
The fade sits inside the alert's lifetime, and the next queued alert appears at
full opacity as soon as the fade ends. Native and browser builds share this.
At the owner's 2026-11-02 request, each alert now shows for 3.5 seconds instead
of the original 4.5 seconds. `HUD_TOAST_LIFETIME` is 210 timer units, including
the 300 ms fade. Queued alerts still each receive the full lifetime, in game
time. The HUD audit's `-ToastFade` capture derives its mid-fade frame from the
same constant.
Objective descriptions now join briefing-wrapped strings into one line: the
original text breaks long objectives with a newline plus an indent (for example
Facility's "destroy all tanks in bottling\n    room" and Bunker's "disrupt all
surveillance\n   equipment" and "get personnel to activate\n    computer"), which
previously left a run of spaces inside the alert. Only queued objective text
collapses whitespace runs; other HUD labels keep deliberate spacing. An audit of
the English objective strings found only space-indented wraps of this kind and no
hyphenated word splits. The **All main objectives complete** cue now queues after
pending alerts instead of jumping ahead of them, so the objective that completed
the set (for example Silo's satellite photograph) is announced first. The
queue's eight-alert cap still drops the oldest pending alert.
Alerts now take priority over stage-script top-of-screen messages that only
restate the same objective result (owner request, 2026-11-14). An audit of every
solo stage's `text_print_top` calls against its objective flags found twelve
such echoes: Dam's "Covert modem installed.", "Off-site data backup completed."
and "... backup failed."; Surface 1's "Communications dish powered down.";
Surface 2's "Communications link damaged." and "Bomb placed on Hound MI-4.";
Aztec's "Q's guidance data has been uploaded."; Bunker 1's "Finished
download."; Frigate's tracker-bug and both bomb-defused lines; and Cradle's
"Control console destroyed! Antenna inoperative." These live in one table
keyed by stage and text ID. Scripts often print before setting the objective
flag, so `AI_TextPrintTop` holds a listed message (at most two, matching the
native top window) until the end of that frame's objective pass. If an alert for
that objective and status is then shown or queued, the message is dropped;
otherwise it shows unchanged, at most one frame later than upstream. That covers
alerts being off, multiplayer, objectives above the selected difficulty
(Dam's modem and backup on Agent) and a different outcome (Cradle's console
destroyed after the antenna failed). Mission reset clears held messages.
Failure lines that explain a cause stay, for example "Covert modem incorrectly
installed.", "Satellite communications link destroyed...", "Mainframe
destroyed!", "Radio damaged", "Plane destroyed!" and the "Mission Failure"
casualty lines. So do dialogue lines that coincide with a completion and the
generic "Picked up ..." messages. The audit also noted, without changing them,
Statue Park's Valentin failures queueing five failure alerts at once and Bunker
2 printing "Natalya has died." at both top and bottom.

**Sources:** [objective updates](../src/game/objective_status.c),
[mission reset](../src/game/objective.c), [notification queue](../port/src/port_hud.c),
[progress rules](../port/src/port_objective_progress.c),
[scripted echo table](../port/src/port_objective_messages.c) with hooks in
[AI top text](../src/game/chrai.c), the objective pass and mission reset,
[shared layout](../port/src/port_mission_clock.c),
[native subtitle bounds hook](../src/game/bondview2.c).
**Checks:** HUD queue/filter/timing, display-case/buffer/native-glyph tests and
main-objective progress cases for final actions, casualty failures, difficulty
filtering and once-per-completion/reset behavior in `scripts/port/test_hud.sh`.
The suite also covers wrapped Bunker/Facility objective text, preserved label
spacing and the summary cue queueing behind a pending objective alert.
The cue's cases are in `scripts/port/test_hud_objective_cue.inl`, whose
fixture objectives are runs of setup records (start, conditions, end) walked
with a stubbed `sizepropdef`: an exit room with an unset flag holds the cue
on Bunker 2 and Archives, setting the flag shows it with "To finish: Escape
with Natalya", clearing it withdraws it, a flag with no room and a room with
no flag hold nothing, and the second line names Streets' pursuit and falls
back to "Finish the mission" on Facility, Frigate and an unnamed objective.
`test_hud.sh` passes at 32 and 64 bits in the `goldeneye` container with
them, and the walk's two record casts have their lines in
`lp64_overlays_reviewed.txt` (`lp64_overlays.py check --no-defects`: 1670
sites, all reviewed). The 64-bit compile gate passes over `build/lp64/gate`
and `gate-video` (411 and 465 files compiled, none failed), with the
narrowing, unprototyped and pointer-type checks. The owner approved the
installed build on 2026-12-26; no capture of the cue in a live mission was
taken.
It checks every echo-table text ID against the English text bank, confirms that
the cause-giving failures stay unlisted, and tests hold/release. Release drops
an echo with a matching alert, shows it without one or with a different outcome,
never holds with alerts off, in multiplayer or when full, and resets with the
mission. These tests live in `scripts/port/test_hud_objective_messages.inl`.
The ROM-free HUD and ADS suites and an isolated Windows build pass in the
`goldeneye` container. A two-pass gallery regeneration verified 108 cells with
no changed image cells and refreshed its source fingerprint. The echo
suppression has not yet been play-tested in a live mission.
The ROM-free HUD and ADS suites and an isolated Windows build pass in the
`goldeneye` container. Gallery regeneration verified both capture passes;
no image cells changed, and its HTML/manifest source fingerprint was refreshed.
The shorter cue copy passed the ROM-free HUD suite; a fresh two-pass gallery
verified 72 views and 35 icons with no changed image cells.
Prior checks include completed/failed objective captures. Subtitle/clock
clearance across font metrics, line counts, HUD scales and viewport offsets,
plus immediate queueing and normal alert duration during dialogue, have
regressions in `scripts/port/test_hud.sh`.
`scripts/port/audit_hud.ps1 -Dialogue` reproduces simultaneous native Statue Park
dialogue and its objective alert in an isolated capture; add `-MissionTimer`,
`-SmallHud` or `-Aspect Classic` to check the adjacent clock, scaled subtitles
and alternate viewport. `-ToastFade` adds a capture halfway through an alert's
fade-out. A native Dam capture with it logs opacity 0.50 and shows the whole panel
half-faded over the scene, then the next alert fully opaque. `test_hud.sh` covers
the fade curve, unchanged lifetime and queue order. The two-pass gallery changes
zero image cells, because its fixture disables objective alerts. The browser build
was not captured separately. The visual-audit fixture moved unchanged from
`port_hud.c` into [`port_hud_audit.inl`](../port/src/port_hud_audit.inl), keeping that
file within the 628-line standard.
Native Statue Park captures at 960x540 and 800x600 (small HUD) verify the actual
three-line Trevelyan subtitle and completion panel are visible together, with
clear space between them. The Windows build and HUD regressions pass.
The raised-initial appearance was reproduced in native and Edge actual-ROM
captures before the presentation fix. Matched Edge
pixel bounds show the first capital five screen pixels higher before the fix;
the normalized description's measured letters share top/bottom bounds afterward.

The card's place changed with [FORK-147](FORK-147.md)'s grid for the top
right (owner request, 2026-12-26). It is the view's width less 16, from 8
units in (it had been less 48, from 24), and starts 24 units under the
view's top (28), the achievement pop-ups' line, so its right end is theirs
and the Mission Status Mark's. Its shade and padding are the pop-ups'
(`0x10171a` at 230 of 255, 7 units), and its two lines of text are cut 19
units short of its right end, where that mark is drawn while a card is up.
Its text sizes, lifetime, fade and queue are unchanged.

On the `upstream-1.1.0` branch (FORK-148, UPS-009, 2026-12-31) upstream's
Co-Op plays a mission with two to four players. This entry's toasts, messages
held for reading and objective card stay solo's, as in multiplayer, and Co-Op
shows upstream's own objective lines and its watch's Objectives page.
