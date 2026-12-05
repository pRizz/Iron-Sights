# FORK-035 — Desktop mission-start control hints

Desktop solo missions show compact gadget and aim-down-sights hints, plus a
conditional sprint hint, for eight seconds of controllable gameplay, fading
smoothly during the last two seconds.
The inherited upstream HUD has no such onboarding. The timer waits for Bond's
actual control-unlock predicate, pauses while the watch, menus, console or
cutscenes take control, and hides with the HUD or on death. Mission starts and
restarts rearm it; generic HUD/inventory resets do not. Suspend-point restores
dismiss it. Multiplayer, browser, Xbox and headless targets omit the overlay.
**Gameplay > Iron Sights > HUD Additions > Mission Start Hints** is available in the desktop folder
and watch menus. It defaults on (`[display] mission_hints=1`) with a saved
completed-display count (`mission_hints_shown=0`). After three complete windows
that actually rendered a hint, the setting automatically turns off. Shortened
missions, hidden/unbound hints and suspend restores do not consume a display.
Explicitly re-enabling resets the count for the next mission. Counts/settings
stay outside suspend images, so loading an older image cannot reset the quota.

The first two rows describe tapping the live `next_inventory` binding and aiming
down sights through the current `r` (Aim) binding in ADS mode. They respect the
player's Hold/Toggle setting; a separately mapped `aim_down_sights` action is
the fallback when normal Aim uses the red reticle or is unbound. They use the
existing watch binding readback,
including mouse-button names and remapped keys. Keyboard alternatives show the
first mapped key; unbound actions disappear. Labels follow player one's most
recently used device. A button, trigger or decisive stick movement on player one's
pad selects its friendly button labels; a key press or mouse click selects key
labels. Before any input, the intro's player-one claim decides. With
`p1_hybrid=0` and a pad owning player one, pad labels always show. Previously a
keyboard/mouse intro claim kept key labels even while the player used a pad. N64-mode pads
omit these direct-action hints because their controls do not consume those
actions. A third row says to hold the live Walk / Sprint binding to sprint only
while the Sprint gameplay setting is on. When Walk / Sprint is unbound on the
current device but Sprint (Toggle) is bound, as on the shipped controller
layouts, it says to press that binding instead (FORK-006). It disappears when
Sprint is off or both actions are unbound, and follows remapped
keyboard/controller labels.
Bare text, with a one-pixel shadow and no rectangular background, is
vertically centered and starts slightly inside the left health arc. Its anchor
follows health centering/edge transitions independently of the ammo HUD, at wide
and 4:3 aspect ratios. Friendly mouse names include **Right Mouse Button**;
Mouse X1/X2 remain distinct as Mouse Button 4/5. Display aliases do not change
saved binding tokens. Text uses uniform small capitals at 0.60 scale (reduced
from 0.65 for a further, roughly eight-percent size reduction) and a
six-framebuffer-pixel rightward inset, including a matching shadow offset.

**Sources:** [overlay and timing](../port/src/port_mission_hints.c),
[interface](../port/include/port_mission_hints.h), small lifecycle/draw hooks in
`src/game/objective.c`, `src/game/bondview2.c` and `port/src/port_state.c`.
`port_options.c`, `port_watchpages.c`, `front.c`, `joy_port.c` and `video.c`
connect the menu setting, runtime defaults and persisted fields.
The renderer reuses `portHudLabel`; input labels come from the
existing `video.c`/`input_pc.c` binding APIs rather than a second key table.
**Validation:** The last-used-device rule (`port/include/port_input_prompt.h`,
tracked in `port/src/input_pc.c`) has ROM-free decision checks. It was built for
Windows but not exercised with a physical controller in this change.
[ROM-free checks](../scripts/port/test_mission_hints.sh) pass
control-lock timing, pause/resume without rearming, eight-second duration at
30/60/120/240 Hz, smooth final fade, live custom keyboard/mouse/controller
labels, conditional sprint visibility/remaps, health anchoring, uniform
typography, quota persistence and stage/HUD/death/multiplayer/restore gates. Existing
HUD, ADS and suspend-state regressions pass. The native release workflow runs
the new hint checks. [Isolated Windows captures](../scripts/port/audit_mission_hints.ps1)
cover default/remapped/unbound hints. An isolated four-process mission audit
verifies saved counts 1/2/3, automatic Off and continued Off after relaunch,
alongside the one-time ADS mouse migration retaining a custom alternative.
Windows/Linux and optimized Wasm builds pass. Windows wide/4:3 captures verify
the final inset, small-cap text, friendly/default/remapped bindings, fade and
disappearance; the folder HUD menu shows the new toggle. Unbound captures omit
the overlay. Browser artifact integrity, touch-bridge and menu-pointer checks
pass. The gallery fixture explicitly disables onboarding with its other HUD
overlays; its nine workflow tests pass. Both independent gallery passes reproduce
all 72 views and 35 icons with zero changed image cells, and integrity verification passes.
The additional 0.60 font-size refinement passes the hint regression and Windows
build, with legibility/alignment reviewed in wide and 4:3 mission captures.
Its gallery refresh again matches both independent passes with zero changed
image cells.
The three-row update passes the ROM-free hint checks and Windows rebuild.
Isolated wide/default, wide/Sprint-off and 4:3/remapped mission captures were
visually reviewed for text, conditional visibility and health-arc spacing.
The refreshed gallery passed two independent 72-view captures and 35 icons with
zero changed image cells.
