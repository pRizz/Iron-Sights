# FORK-028 — Browser touch controls

**Status:** Implemented; browser acceptance recorded in WEB-011.

Adds keyboard-free browser input requested for iPhone, iPad and Android. Touch
mode defaults on for coarse touchscreens or touch devices without Pointer Lock;
an on-screen checkbox saves an explicit override independently of game files.
While player 1's controller pressed last, the overlay hides until the screen
is touched ([FORK-125](FORK-125.md), Hide Touch With Controller).
The saved **Touch layout** selector defaults to **N64 controller** for new or
unset preferences. Its right-hand cluster has a circular blue A, circular green
B, circular red Start and gray rectangular Z. Their colored fills use 50% alpha
beneath the existing highlight/shadow treatment so the game remains visible
through them, while white labels retain full opacity. This replaces the original
opaque fills, preserving controller colors and shapes. Z is now a much larger
upright rectangle at the right edge: 80 CSS pixels wide and 184 high at the base
size, or 72 wide on narrow phones. Start, B and A share a
vertical centerline at every size, with Start on top and A at the bottom. A gray
rounded rectangular **R** spans both columns above Start and Z, replacing the
former 64×48 placement beside Start (or above only Start on narrow phones).
It retains the same
ADS toggle action and pressed state, with a highlighted border while aiming.
Modern actions retains its Aim label. R shares the translucent gray controller
finish used by Z. All touch buttons, the gadget icon, gaps, labels and stick grow
with the shorter viewport dimension above 600 CSS pixels, capped at 150% of the
phone button sizes. A 1024×768 tablet uses 128% button sizing; phone-sized
landscape viewports retain their base targets. R spans 152 pixels at the base
size, or 144 on narrow phones, before tablet scaling.
Initial R-only presentation validation: TypeScript, scoped formatting, production assembly/
allowlist and Chromium/Windows WebKit touch fixtures pass; portrait/landscape
captures and existing toggle/reset checks were reviewed. Native render inputs
were unchanged in that presentation-only update. Evidence is
`build_win/mobile-r-*.log` and private touch captures.
This replaces the former 104×48 horizontal Z; the stick, safe areas and remaining
button hit targets stay separate. Existing press/release and drag-to-fire/look
behavior is retained; FORK-079 adds Double-Tap Fire on the look area. On the
Files screen the N64 cluster and Modern Select/Back
buttons are hidden, superseding the earlier upper docking that made the N64
buttons jump. Direct cursor/tap navigation and Import/Export remain available.
All controller buttons and the stick now stay hidden throughout startup,
Files/mission selection, briefings and cutscenes in both layouts. The full cursor
surface handles menu taps and permitted intro skipping. A browser-only
`portWebTouchContext` query uses existing stage/watch/live-input predicates;
gameplay controls fade in over 240 ms when native input becomes live, including
after later cinematics. Reduced motion disables the animation. The fully open
in-mission watch retains directional and action buttons for navigation/resume.
This supersedes controller arrows/A/Start on premission screens. Context or Files
changes release held actions/Aim and cancel old menu gestures, preventing a
release from selecting or skipping in a new context. Cinematics suppress hints.
The touch overlay never renders browser Pause or Options in either layout or
menu mode; Start/Watch opens the native pause menu, while browser focus-loss
pause and Resume remain. This supersedes the original top Pause/Options pair.
Shared safe-area-aware insets now leave at least 28/36/40 CSS pixels on the
left/right/bottom. These replace the earlier extra 10-pixel right/bottom rule
and also inset the stick, gadget button and menu arrows. On 320-pixel phones,
a 96-pixel stick, tighter N64 column gap and higher menu arrows keep targets
separate. The Modern Watch button is inset at the upper left.
The gesture background now fills the viewport in gameplay and menus. Transparent
button-group containers and helper/status text pass touches through; only the
actual buttons and movement stick claim their visible control areas. This
supersedes the restricted right-side look rectangle, which excluded the top and
bottom and left dead space between controls. Owned movement is routed by pointer
ID at document capture phase, so walking, look/fire dragging and menu panning
remain independent when native pointer capture fails or the finger crosses a
button. Existing release, cancellation and focus-reset rules remain.

Instruction text sits eight CSS pixels below the top safe area and stays visible
for five seconds on pre-mission menus/Files, replacing the three-second menu
deadline. Missions, cutscenes and the in-mission watch have no instructional
helper text; this removes the former movement/watch banner, Drag to look label
and MOVE stick label. Timers follow
semantic context changes, preserving their deadline across ordinary playing
state updates; pause/resume and mode changes reset them. Generic mobile startup
instructions use this overlay instead of a duplicate app banner. Status/error
messages retain their message lifecycle but also pass input through.
Timed menu helper text and app status hints use the shared `HelperText` component
to fade out over 350 ms before removal. Reduced
motion shortens the opacity fade to 80 ms; hidden hints stop announcing at the
start of the fade. A new hint cancels pending removal.
Watch arrows now issue one digital direction edge per contact, with no repeated
hold or duplicate full-strength stick input in the watch. Fire/other holds and
analog movement retain their ownership. The Wasm bridge regression covers all
four directions held for 120 polls, duplicate downs and a subsequent short tap.
Options folder sliders (ranged rows such as Music Volume) are adjustable by
touch. Tapping one opens the native locked edit as before; the edit previously
needed D-pad/C left-right, the stick or the mouse wheel, none of which the menu
cursor surface sends, so a touch user could open it but never change the value.
While `port_sheet_edit_row` is open, `portSheetValueEditOpen` (src/game/front.c)
makes `portWebTouchContext` report a new value-edit context (4). The overlay then
shows − / + buttons at the lower left and Done (A) / Cancel (B, which restores
the opening value) at the lower right, and a sideways drag on the cursor surface
steps the value once per 18 CSS pixels. A tap still keeps the edit. Steps queue
through `portWebTouchStep` (bounded to ±40) and the open edit takes them each
tick via `portWebTouchTakeSteps`, a web-only hook in the edit loop. Unlike the
wrapping D-pad press, touch steps stop at either end of the scale, so a drag
past Music 100% stays at 100%; on the deferred Video sheet they pend like any
other step. Queued steps are dropped once the edit closes.
Cancel/B now also restores a deferred Video row's pending pick (Field of View,
Weapon FOV), which the edit previously left pending and Apply Changes would
apply; this fixes desktop and controller B as well as touch Cancel.
Sources: `port/web/touch.c`/`.h`, `src/game/front.c`, `touch-context.ts`,
`touch-input.ts`, `touch-menu.tsx`, `touch-controls.tsx`, `touch-hints.ts`,
`touch.css`, runtime types, the context/bridge/unit tests and the touch fixture,
plus the private real-ROM `web/tools/touch-slider-audit.mjs`. Validation: the Wasm
bridge regression, 156 browser unit tests, TypeScript, the Edge touch fixture
(−/+, drag, tap-to-keep, Done/Cancel) and Edge's real-ROM audit (Music 50 → 55
via −/+ and Done, a long drag stopping at 100, Cancel restoring 100, a leftward
drag stopping at 0) pass; the gallery regenerated with zero changed images.
The other Options folder states a menu tap could not answer now have touch
controls too, each reported as its own native context ahead of the value edit:
an open pick list (5, now `portMenuPickListOpen`) shows ▲ / ▼ and Cancel, and the
list takes the step queue as rows to scroll (three per tap, clamped like the wheel;
the next tap picks by hover even where the finger last rested). A bind row's
capture (6) previously soft-locked touch, since only B, Delete or a three-second
hold ended it; it now shows Cancel (B) and Unbind, which `portWebTouchUnbind`
latches and the sheet reads as its Delete key. Input Device's wait (7) shows a
Cancel that `portWebTouchTakeBack` delivers to the wait, which listens to real
devices only, instead of its ten-second timeout. Both waits hide the cursor surface.
Latched steps, Unbind and Back are dropped once their screen closes. On the Files
screen the Erase prompt (upstream: defaults to cancel, switched only by left/right)
now follows the cursor and a pointer press on cancel or confirm answers with that
word, on desktop as well as touch; a press elsewhere keeps the current choice.
Its hit boxes (`port_erase_box`) are recorded where the words draw. In the watch,
a touch Left/Right held past about 0.3 s (`portWebTouchHeldSide`, read only by
`watch_adjust_volume_slider` in `src/game/options.c`) moves a volume bar like a
held D-pad; other watch screens keep one step per contact. Sources add
`src/game/options.c` and `web/tools/touch-options-audit.mjs`. Validation: the Wasm
bridge regression (contexts, list steps, latches, held sides), 201 browser unit
tests, TypeScript, the Edge touch fixture and Edge's real-ROM Options audit (Max
FPS list scrolls to its end and closes, a rebind row cancels, re-arms and
unbinds, Input Device's wait cancels at once, Erase taps answer Cancel, Confirm
and Cancel) pass, and the gallery regenerated with zero changed images. The
watch volume hold and gamepad captures have no real-ROM run.
A follow-up covered the menus outside the Options folder, and AGENTS.md now has
an Input idioms rule: every screen must work with keyboard, mouse, gamepad and
browser touch, prompts name the control the current input has, and an input left
unsupported is recorded here. 007 mode's sliders (Rare's idiom: hold A and move
the cursor) report a hold context (8, `portMenuHoldDrag`); there the cursor
surface holds A while a finger rests, starting 80 ms after touch-down so the
screen picks the touched bar first, and releases it on lift, so dragging along a
bar sets it (before, only a tap set it, and dragging did nothing). Multiplayer
setup's drop-down (weapon slots, Load Set, Load Settings, limit values) now joins
the pick-list context through `portMenuPickListOpen` (which replaces
`portSheetPickListOpen`), scrolling by touch steps and closing with Cancel.
Screens only a pad drives - multiplayer Player Options, Health, Teams and the
character picker, which have no cursor hit-testing - report a pad context (9,
`portMenuPadOnly`): the overlay hides the cursor surface and shows a D-pad with
A, B and Start, and an arrow there is a D-pad press only, without the one-frame
stick step menus otherwise get, which those screens would count twice. Before,
Player Options soft-locked a touch player on its first row. Player Options'
seating wait skips a seat on touch Cancel (`portWebTouchTakeBack`), as player 1's
key or click does, instead of its ten-second timeout. The rebind prompt reads "Tap
Unbind or Cancel" while touch controls are on (`portWebTouchEnabled`). The Erase
prompt's boxes are padded 10 native pixels and split halfway where cancel and
confirm would meet. `GE_MENU=k007` opens the 007 sliders for Dam (harness only).
Validation: the Wasm bridge regression (hold and pad contexts, D-pad-only arrows,
the enabled flag), 201 browser unit tests, TypeScript, the Edge touch fixture
(hold timing, pad buttons) and the Edge real-ROM audit (a drag sets Enemy Health
to 1000% and then about 250%, a tap still sets a bar, the weapon list scrolls and
closes, Player Options skips its seat on Cancel and Down moves player 1's row,
the Erase boxes do not overlap) pass; the gallery regenerated with zero changed
images. Not changed: leaving the Health screen still needs every player to
confirm (or L/R); a tap outside a multiplayer drop-down still picks its highlight,
as a mouse click does.
The name keyboards (Save Config / Layout As, Save Set As, Save Settings As) now
also take the phone's own keyboard. Their TYPE cell only starts SDL text input,
which never brings up a phone keyboard. While one is open, `portOskWebOpen` makes
the touch context report text (10); the overlay keeps the letter grid tappable and
adds a Phone keyboard button. Its tap focuses a field (`web/src/touch-text.tsx`)
that docks to the top of the visual viewport, above the phone keyboard, and shows
the keyboard's title, the name, Done and Cancel; the game canvas is never resized.
The field sits outside the overlay's gesture-suppressing surface so its taps and
focus behave normally, and it stops key events so typing never reaches the game's
bindings. Each edit rewrites the whole name (`portWebTextClear`/`Append`, one
character code at a time, so the runtime needs no string helpers), which keeps
autocorrect and swipe typing working; `portOskWebAppend` applies the typed
keyboard's rules (printable ASCII but '|', '<' and a leading '#', 21 characters),
mirrored by `sanitizeName` in `touch-text-bridge.ts`. Done/Enter and Cancel set a
request (`portOskWebFinish`) that the next `portOskTick` applies with the grid's
OK rule and sounds; hiding the keyboard keeps the text and returns to the grid.
The field follows the native title and name while not focused, so a "NAME IN
USE" retitle shows. Player Options' profile keyboard is a separate per-panel
implementation and still uses the on-screen D-pad. Validation: the Wasm bridge
regression (text context, character reads, rewrite, finish, closed keyboard), 206
browser unit tests (including the name rules and bridge), TypeScript, the Edge
touch fixture (launch, focus, title, '|' dropped, whole-name rewrite, no key events
reaching the game, Done, Cancel, Enter) and Edge's real-ROM audit (a New Set's Save
As typed "Touch Set" through the field and saved `Data/WeaponSets/Touch Set.gewset`)
pass. How the phone keyboard covers the screen is unverified: emulation shows no
soft keyboard, so iOS Safari and Android Chrome need a device check.
Gameplay buttons distinguish taps from looking: A/B/R/Start, Gadget, More and
discrete Modern actions activate only on tap-up within a 10 CSS-pixel slop.
Moving farther latches a look gesture, so returning to the starting point cannot
activate the button. Drags continue across other controls by contact ID. Fire,
Sprint and Zoom retain immediate held behavior; right Fire retains drag-look.
Watch-menu buttons keep their existing digital navigation rather than looking.
Cancellation, lifecycle changes, disappearing gadgets and removed More buttons
cannot activate stale taps. Focused sources are `touch-button-gestures.ts`, its
unit tests, `touch-controls.tsx` and `touch-button-audit.mjs`.

Input Device's wait and the watch's Control page device row start the same
"press a button" assignment (`portInputAssignBegin`, `ASSIGN_TIMEOUT_MS`; the
watch enters it through `portWatchAssignBegin`), all inherited from upstream.
Since 2026-11-19 a replayed attract demo's press on the watch row does not start
it, because its wall-clock timeout and the back press that cancels it made the
replay depend on the host's speed; keyboard, mouse, gamepad and touch start it
as before. That guard is this fork's change to inherited behaviour in the
upstream-owned `src/game/options.c`, which a later upstream merge must keep
(FORK-089, "LP64-005 task 11 fix round 1, a replayed demo's pad and the device
assignment").

Dragging the move stick well past its ring sprints, as holding the Sprint button
does. Sprint engages once the finger is farther from the stick's centre than
0.7 of the stick's width (the ring's edge is 0.5), in any direction, and stops
when the finger comes back inside 0.6, so a thumb resting at the boundary cannot
flicker. While it sprints, the stick and its knob brighten. It holds the same
Walk / Sprint bind natively, but only while the Sprint setting is on, so pushing
farther never becomes the half-speed walk; the Sprint button keeps holding its
bind either way. Releasing the stick, a reset or leaving gameplay ends it. The
thresholds are `STICK_SPRINT_ENGAGE` and `STICK_SPRINT_RELEASE` in
`web/src/touch-input.ts`; the native hook is `portWebTouchStickSprint` in
`port/web/touch.c`. Checks: the Wasm bridge regression (Sprint on/off, button,
release, reset), unit tests for the thresholds and hysteresis, and the touch UI
fixture audit (engage, visible state, release, lift).

A second gray Z trigger appears above the left stick in both layouts, beside the
conditional gadget shortcut. It fills the row when no gadget is available. Its
contact fires immediately without moving the camera; the right finger can look
from free space or a button. Both Fire contacts share an independent hold, so
releasing either trigger cannot stop the other. The row follows tablet scaling
and safe-area insets. Modern Watch moves clear of that row on short landscapes.
Sources: `touch-controls.tsx`, `touch.css` and touch layout/contact audits.
Validation: 173 unit tests, TypeScript, scoped formatting, production assembly
and exact artifact verification pass. Edge/Windows WebKit fixtures verify swipe
versus tap, independent trigger release, left-trigger aim isolation, hidden-target
cancellation and non-overlap through 1366×1024. The Modern More tray lifts clear
of left Z on narrow phones. Edge's actual-ROM audit holds left Fire while a
right-finger swipe from R turns and walks, preserving the existing aim latch;
watch navigation, focus/audio and rotation also pass. Native rendering inputs
are unchanged; gallery freshness/integrity pass. Private evidence:
`build/left-z-*.log` and `build/web-touch/left-z-*`. Physical iPad/Safari checks
remain distinct from browser emulation.
Controller/fade refinement validation: TypeScript, 167 unit tests, formatting, optimized Wasm build,
ROM-free logo exclusion and exact public-artifact verification pass. Edge and
Windows WebKit fixtures pass five-second hints/fades, gadget action and target
geometry through 1366×1024. Edge's actual-ROM audit reads watch indices through
an optional private heap observer and matching linker map: all four arrows move
one item and remain stable throughout 1.2-second holds. Gameplay, focus/audio and
rotation pass. Both gallery passes reproduce all 107 PNGs unchanged; standards
and freshness checks pass. Sources include `helper-text.tsx`/`.css`,
`touch-controls.tsx`, `touch-hints.ts`, `touch.css`, `port/web/touch.c`,
`test_web_touch.c`, and `touch-watch-audit.mjs`. Evidence remains private under
`build/web-touch/refinement-*` and `build/touch-refinement-*.log`; physical
iPad/Safari acceptance is not inferred from emulation.
Touch regressions exercise both ends of the enlarged Z hit target.
The controller background rule also wins over generic button-hover styling,
so hovering or holding a button keeps its translucent controller color.
These use existing raw native A/B/Start/Z button bits in gameplay and the watch,
respecting the game's controller mapping. Aim remains a toggle during gameplay;
the left analog movement stick and right-side drag-to-look remain. A gadget-icon
**Switch gadget** button calls the existing next-inventory action, replacing
the gun-icon weapon-cycle shortcut; A still cycles weapons in N64 mode. The
Modern More tray retains both weapon and gadget cycling actions.
The primary gadget shortcut appears only when the live inventory contains an
item on that cycle action's existing usable-gadget whitelist. A browser-only
`portWebTouchHasGadgets` query shares that whitelist, excluding guns, keys and
documents and hiding the shortcut outside gameplay or while driving the tank.
Availability is read each frame so item gains/removals update immediately. Losing
the last usable gadget releases that action alone, preserving held Fire, movement
and other contacts. Unknown/older runtimes conservatively hide the shortcut.
Availability/quiet-HUD validation: TypeScript, 168 unit tests, the Wasm bridge,
scoped formatting, optimized Wasm/site build and exact artifact checks pass.
Edge and Windows WebKit fixtures verify empty/restored inventory, hiding while
held without releasing Fire, quiet gameplay/watch and retained five-second menu
hints. Edge's actual-game audit verifies the quiet mission HUD and shortcut
visibility against the live getter, plus watch directions, movement/fire, audio,
focus recovery and responsive bounds. Both gallery passes leave all 107 PNGs
unchanged; standards and freshness pass. Evidence is private under
`build/mission-ui-*.log` and `build/web-touch/mission-ui-*`.
Dragging right Z turns while firing; left Z leaves aiming to the other finger.
**Modern actions** restores the previous Fire/Aim/Use/Reload/Crouch/Watch layout,
Select/Back menu buttons and More tray with weapon/gadget cycling, zoom,
detonation and sprint. Below 361 CSS pixels that tray uses three columns.
Both layouts retain directional watch controls and direct menu taps. Layout
changes release held buttons, movement, look and latched Aim; the preference
persists separately from game files and safely defaults to N64 if unavailable.
Touch mode bypasses mouse capture; keyboard/mouse mode keeps its existing policy.
Touch-enabled browser startup inserts `mouse_auto_aim=1` when absent, preserving
explicit saved On/Off values and the game's other auto-aim rules. Mobile defaults
fit the visible viewport to the existing 16:9 presentation and multiply by full
device pixel ratio (including 3x), rather than always rendering at 960x540.
A one-time browser-preference migration upgrades exactly that old resolution;
custom dimensions and explicit render-quality settings remain. The migration
marker is saved only after user-file synchronization succeeds. Fresh settings
receive the mobile defaults even if a previous migration marker remains.
The browser-only SDL window-fit bypass prevents CSS display bounds from clamping
the physical-pixel framebuffer. Browser windows also disable SDL resizability,
which otherwise replaces requested render dimensions with the canvas's CSS size.
These two hooks once depended on a `GE_WEB_FIXED_FRAMEBUFFER` startup flag set only
for touch; since 2026-11-11 they apply to every browser start (see the stage-filling
framebuffer under FORK-025). Touch play renders that framebuffer at the full device
pixel ratio, and a rotation or browser-chrome change now selects a new render
resolution for the new stage instead of shrinking the starting 16:9 picture
(portrait stages get 4:3, the narrowest shape the renderer draws unstretched).
The startup default above only sizes the first frames. The separate
introductory room keeps its existing pixel-ratio cap.
Controls respect safe-area insets and the game's aspect; browser panning is
disabled on the game surface while touch mode is enabled. The stage and the
controls take the box `visualViewport` shows (`--touch-view-left/top/width/height`,
`touch-viewport.ts`) where it differs from the browser's own fixed box, and the
page widens itself where the browser leaves it laid out for another window,
narrower than this one (see "Stage on what is visible" under FORK-025). Until
2026-11-29 the size was the smaller of `innerWidth`/`innerHeight` and the
`visualViewport` size, which Chrome on an iPad left 820 wide in a window 1180
wide after a turn to landscape.
Pointer gestures resume the pinned SDK's suspended SDL Web Audio context.
Canvas-only blur from touching native on-screen buttons no longer pauses touch
play; window blur and document hiding still pause/reset input. Touch pitch uses
the same Upright/Reverse policy as mouse look instead of bypassing inversion.

The menu touch surface forwards cursor motion without SDL's immediate synthetic
mouse press. A stationary release selects through the native Accept action;
movement beyond 10 CSS pixels cancels selection for that entire gesture, even
when the finger returns to its starting point. Arrows and native A (Modern Select)
remain available in the watch.
Non-passive touch/gesture cancellation on the overlay supplements `touch-action`
to prevent repeated Fire taps from zooming Safari; launcher zoom remains available.
The active overlay also owns gaps between controls so near-button taps cannot
fall through to SDL or bypass gesture cancellation.
Contact ownership now releases at document capture phase on pointer up/cancel
and owner capture loss. An empty touch stream recovers missing pointer terminals;
fresh downs reclaim stale uncaptured owners. Page hiding, pagehide, rotation,
pause and mode changes clear contacts and release captures. This closes the
missed-release path that could leave the movement owner and analog vector latched;
the exact interruption behind the reported physical-iPhone incident is unconfirmed.

`port/web/touch.c` owns player-one input, bounded motion and reset state, maps
semantic actions by existing binding names and combines with the ordinary game
input path. Small browser-only hooks in `libultra_shim.c` and `bondview2.c` merge
button/actions and analog movement/look. Keyboard bindings and saved action IDs
do not change. Reset on pause/focus loss, pointer cancellation, rotation, mode
changes and room return prevents stuck input; look is discarded during locked
controls. The module is selected only by the CMake web video target.

**Sources:** [touch state](../web/src/touch-input.ts),
[layout setting](../web/src/touch-layout-setting.tsx),
[launcher settings](../web/src/app.tsx), [player guide](../README.md), [web
guide](../web/README.md),
[contact lifecycle](../web/src/touch-contacts.ts), [menu gestures](../web/src/touch-menu.tsx),
[hint lifecycle](../web/src/touch-hints.ts),
[native context decoder](../web/src/touch-context.ts),
[context unit tests](../web/src/touch-context.test.ts),
[menu tap tests](../web/src/touch-menu.test.ts),
[overlay](../web/src/touch-controls.tsx), [layout](../web/src/touch.css),
[viewport fitting](../web/src/touch-viewport.ts),
[mobile settings defaults](../web/src/browser-settings.ts),
[SDL framebuffer hooks](../port/fast3d/gfx_sdl3.cpp),
[capture](../web/src/capture.ts), [browser capability gate](../web/src/engine.ts),
[native bridge](../port/web/touch.c), [bridge header](../port/web/touch.h),
[bridge regression](../scripts/port/test_web_touch.c),
[bridge runner](../scripts/port/test_web_touch.sh),
[UI fixture](../web/tests/touch-driver.tsx), [fixture page](../web/tests/touch.html),
[fixture build](../web/tools/build-touch-test.ts),
[UI audit](../web/tools/touch-ui-audit.mjs),
[context transition audit](../web/tools/touch-context-audit.mjs),
[N64 layout audit](../web/tools/touch-n64-audit.mjs),
[gesture-surface audit](../web/tools/touch-surface-audit.mjs),
[private game audit](../web/tools/touch-game-audit.mjs),
[its menu cursor check](../web/tools/touch-cursor-audit.mjs),
[Linux game runner](../web/tools/linux-game-audit.sh),
[Pages checks](../.github/workflows/web-pages.yml),
[web CMake](../cmake/emscripten.cmake), [focus reset](../port/web/lifecycle.c),
[input hook](../port/src/libultra_shim.c), [movement hook](../src/game/bondview2.c),
[accepted extension](../scripts/port/web_target_plan.md),
[milestone](../scripts/port/web_target_progress.md).
**Context visibility validation:** Synthetic Wasm tests cover every combination
of stage/watch/live-input flags. TypeScript, 163 unit tests, formatting,
production assembly/allowlist and Chromium/Windows WebKit fixtures pass. Both
layouts hide controls in navigation/cinematics, clear held actions and stale
menu gestures on transitions, retain watch controls and respect reduced motion.
Chrome real-ROM acceptance reaches Dam using cursor-only menus, observes zero
buttons before gameplay, checks the engine-ready fade and verifies movement,
look/fire, Watch, hint deadlines, focus resume, audio and rotation. Gallery
regeneration changes zero image cells; freshness/integrity pass. Private evidence
is `build/web-touch/mobile-context-*` and `build_win/mobile-context-*.log`;
physical iPhone remains a device check.

**Gesture/hint refinement validation:** The new free-space grid check fails on
the previous layout with 113 dead sample points in its first wide gameplay
case and passes after the fix. Chromium/Windows WebKit fixtures cover both
layouts in gameplay/menu/Files, non-primary and uncaptured cross-button drags,
release/reset, top hint placement, three/five-second deadlines and playing-state
updates that must not restart them. Chromium's native multi-contact stream
keeps walking through repeated right-thumb drags at the top/bottom and N64 grid
gaps. Chrome real-ROM acceptance verifies bottom-edge look while walking/firing,
A/Start menus, Watch, actual five-second hint dismissal, focus resume, audio and
rotation. TypeScript, 161 unit tests, formatting, site assembly/allowlist and
native gallery freshness pass. Evidence is `build_win/mobile-look-*.log` and
`build/web-touch/mobile-look-*`; physical iPhone Safari remains a device check.

**Overlay cleanup validation:** TypeScript, 161 browser unit tests, formatting,
production assembly/allowlist and Chromium/Windows WebKit touch fixtures pass.
The fixtures check hidden Pause/Options, vertical Start/B/A, shared insets and
separate targets across 320/390/568/844/1024 widths, including short landscape.
Chrome's assembled real-ROM check passes Files cursor/taps, native A/Start
navigation to Dam, movement/look/fire, Start watch, focus pause/Resume, audio and
portrait/tablet rotation. The audit now uses Start to launch from mission briefing
directly rather than relying only on repeated A presses. Native gallery freshness
remains verified; no native rendering inputs changed. Private evidence is under
`build/web-touch/mobile-layout-*` and `build_win/mobile-controls-*.log`.

**Earlier mobile-defaults validation:** Edge and WebKit fixtures pass the 2026-10-28 Files hiding,
state release, restored controls
and additional margins. The mobile refinement passes 161 browser unit tests,
Windows/optimized Wasm builds, production packaging, desktop launcher storage
checks and actual-ROM Chrome/WebKit touch acceptance. Measured canvas/WebGL
dimensions match full-DPR startup requests and survive rotation; the emulated
iPad case is 2048x1152 at DPR 2. Edge's actual-ROM save import/export/restart
regression also passes. Physical iPad sharpness/performance remain unverified;
WEB-011 records local headless measurements and private evidence paths.
Native gallery regeneration and verification pass with zero changed image cells.
Earlier acceptance includes the synthetic Wasm bridge, TypeScript and unit checks. Edge and
WebKit ROM-free UI checks cover independent contacts, cancellation, menu actions,
mode changes and portrait/tablet bounds. Chrome real-ROM acceptance reaches Dam
through touch menus, verifies simultaneous movement/look/fire, watch,
pause/resume, Options and live audio. Optimized Wasm and all 275 strict-callback
translation units pass. Linux WebKit additionally passes real-ROM menus,
thumbstick, Watch, Pause/Resume, Options, audio and layout integration using its
documented single-pointer/resize-driver accommodations. Native
ADS/HUD/wardrobe/upstream-merge/state regressions
pass; isolated native gallery regeneration changes no image cells. Physical
iOS/Android acceptance remains distinct from these automated checks.
The focus regression additionally dispatches canvas blur on every on-screen
pointer press: Chrome and audio-enabled Linux WebKit still reach Dam, move,
use Watch/Pause/Options and retain audio/layout. Chrome covers simultaneous
move/look/fire and genuine window-blur pause. The C fixture checks both pitch
directions; native gallery regeneration changes zero image cells.
The earlier primary weapon-button refinement passed 144 unit tests, TypeScript,
production assembly/allowlist and Edge/WebKit pointer UI checks. Those checks
cover repeated next-weapon press/release without opening More, retained +/−
buttons, hidden gameplay actions in menus and non-overlapping phone/tablet
layouts, including 320-pixel portrait. No native/render inputs changed.
The iPhone gesture corrections pass 148 unit tests, TypeScript, production
assembly/allowlist and Chromium/WebKit UI regressions for rapid Fire taps,
cancelled touch defaults, menu tap versus drag, missing pointer terminals,
descendant capture loss, document releases and successful stick reuse. These
automated checks do not establish physical iOS acceptance.
Chrome real-ROM touch acceptance also passes menus into Dam, simultaneous
movement/look/fire, Watch, pause/resume, Options, audio and portrait/tablet bounds
against the assembled frontend with the existing optimized runtime.

The N64-default refinement passes 154 unit tests, TypeScript, production
assembly/allowlist, native A/B/Z/Start tap-bit regressions in both game and menu
modes, and Edge/WebKit fixture checks for colors/shapes, saved layout reload,
layout changes while inputs are held, both menu layouts and phone/tablet bounds.
Chrome actual-ROM acceptance passes N64 A navigation into Dam, simultaneous
movement/look/Z, Aim, Start watch, Pause/Resume, Options, audio and portrait/tablet
layouts. Private evidence is `build/web-touch/n64-{edge,webkit,game}`. The existing
optimized runtime is reused; no native render inputs change and gallery freshness
verifies. These checks do not establish physical iPhone acceptance.

**Touch-cancel check under load (2026-11-06).** CI run 42279844036 failed
`touch-ui-audit.mjs` once while the room audit's software WebGL loaded every
core: right after a CDP `touchCancel` the fixture still reported the stick at
`[0, 1]`. Investigated as a possible real stale-movement bug: on cancel,
`touch-contacts.ts` ends the contact (from `pointercancel`, or the
`touchcancel` fallback) and the stick handler sends `move(0, 0)`; a later
`pointermove` is ignored once the contact is gone, and the per-frame monitor
never sends stick movement, so nothing can re-apply movement after a handled
cancel. Locally (Edge, 16 cores) the failure did not reproduce: 7 runs under
CDP CPU throttling at rates 1 to 40, 8 runs with 32 CPU-burning processes and
2 more with 24 all passed the cancel check, and a probe found that
`Input.dispatchTouchEvent` returned after the page had handled `pointercancel`
and `touchcancel` in all 600 rounds, idle and loaded. The remaining explanation
is the overloaded 4-core runner, whose input pipeline can acknowledge a touch
before the page handles it, letting the audit's snapshot overtake the queued
cancel; a device handles the cancel a moment later. So the audit, not the
controls, changed: every check that follows a dispatched touch in its CDP block
now waits up to 5 s for the expected state (`settled`), keeping its failure
message and reporting the last state, and the fire press is confirmed before
the simulated focus loss so a late press cannot follow it. The touch audit
passed 3 runs idle and 2 under load afterwards. Not reproduced on CI itself,
since CI no longer runs the audits side by side (FORK-024).

Corner ammo stays visible: the touch buttons rise above it. On a 4:3 iPad the
game's 4:3 HUD reaches the window corners, so the N64 cluster (or Modern
actions) covered the right-hand ammo icon and counts, and the stick a dual-wield
left-hand counter or a gadget name; on phone landscape the 4:3 band already kept
them clear. During gameplay and the watch the overlay tells the runtime which
bottom corners its controls cover (`portWebTouchHudCorner`). `gunfire.c`
brackets the right-hand ammo, the left-hand ammo and the gadget name with a
renderer tag (`portHudTouchClearTag`, G_NOOP `0x5F`,
`port/fast3d/hud_touch_clearance.h`). In a covered corner `gfx_pc.cpp` draws them
6 native pixels lower (3 at HUD Scale), so the row's lowest icon ends about 5
pixels above the bottom and the buttons need to rise less, and records where
each drew in full, after HUD Scale and HUD Centering. The overlay reads that box
each frame (`portWebTouchAmmoBox`, canvas fractions) and, where it overlaps a
corner's controls at rest, raises that corner by CSS variables
(`--touch-lift-left` for the stick and left Z/gadget row, `--touch-lift-right`
for the N64 cluster or Modern actions, with the More tray following) until their
bottom is 8 CSS pixels above the ammo's top (`web/src/touch-hud-clearance.ts`).
Ammo beside or wholly below the controls moves nothing. In a portrait window
(taller than wide, `isPortrait`) neither happens: on 2026-11-11 the owner saw
the bottom-right controls on an upright iPhone float up over the full-width 4:3
picture to clear its ammo, which looked strange, so in portrait the controls
stay at rest in their corners and the overlay reports no corner covered (the
ammo keeps its normal place). Turning back to landscape measures again and
restores the lift. A context, layout,
gadget, More or Files change measures the controls again, and so does any
change of the overlay's or the canvas's box (a `ResizeObserver` in
`touch-controls.tsx`, since 2026-11-29). Before that the window's and
`visualViewport`'s `resize` events did it, which came before the framebuffer
followed a rotation (150 ms later, FORK-025): the ammo was then placed on the
old canvas box, and the fixture audit's new step shows the lift staying wrong
(`touch-clearance-audit.mjs`: a canvas resized without a window event kept the
old ammo place, 682 against 728). For 30
frames after it a lift may also fall, and afterwards lifts only grow, so a
shorter icon, a weapon switch or a hidden counter never drops the buttons.
Menus, cutscenes and switching touch off uncover the corners: the drop ends, the
recorded boxes are forgotten and the controls return to rest. Desktop frames are
unchanged. This supersedes the first version of this fix, never pushed, in which
the renderer lifted the ammo above the buttons; the owner preferred the ammo to
keep its place. Not changed: other bottom HUD (pickup messages, mission timer).
Shared hooks for later merges: the three tag pairs in upstream
`generate_ammo_total_microcode`, and `gfx_draw_rectangle`'s new step beside the
text-offset tag. Sources also include `port/web/touch.c`, `port_hud_ammo.c`,
`port_hud.h`, `gfx_api.h`, `touch-controls.tsx`, `touch.css`, `runtime-types.ts`,
the touch fixture, `web/tools/touch-clearance-audit.mjs` and
`scripts/port/test_hud_clearance.c`. Validation: `test_hud.sh`, which now also
runs that check (box union, canvas fractions, pillarbox, empty box, drop range),
the touch bridge regression compiled with host gcc and a stub `emscripten.h` (the
pinned emsdk image was not available locally), 226 browser unit tests,
TypeScript, and the Edge touch UI fixture audit (at 1024×768 the N64 cluster,
the stick with its left Z row and the Modern actions rise to 8 pixels above a
reported box and stay up when it disappears; a new layout starts at rest; ammo
beside the actions at 844×390 lifts nothing; leaving play uncovers both corners)
pass; an isolated Windows build (`build_win/touch-clearance`) compiles, and the
render gallery regenerated from it with zero changed images. Not yet run: the
browser build with the real ROM, or a physical iPad, so the drop's look and the
lift's size on a device are unreviewed.

**On the `upstream-1.1.0` branch (FORK-148, UPS-004 Task 11):** a finger did
not move the menu cursor at all, found by the owner on an iPad. The overlay
gave SDL the finger's place as a `mousemove` event; SDL2 listened to that,
and SDL3 listens to the canvas's pointer events alone. `touch-menu.tsx` now
sends a `pointermove` of pointer type `mouse`, with no button and the ID -1,
which no finger has.

No check had seen it. `touch-game-audit.mjs` reached Dam by taps, and a tap
also presses A, on a row the menus highlight by themselves; the page fixture
listened to `mousemove` too. The fixture now listens as SDL3 does, and the
game audit first drags a finger over the Files menu and reads the game's own
`cursor_h_pos` and `cursor_v_pos` (`touch-cursor-audit.mjs`, which needs the
local `build/web/video` the site was made from). Before the change the cursor
stayed at (155, 128) under a drag through four points; after it, it is within
half a unit of each, of 440 by 330, in Chrome on Windows and in WebKit on the
Mac at an iPad's size, and in Chrome at a phone's. The owner confirmed it on
their iPad on 2026-12-30.
`touch-slider-audit.mjs` and the 007 slider, list, weapon-list and naming
steps of `touch-options-audit.mjs` pass too; that audit's Player Options step
fails on the published game as well, whose seats no longer wait, and its bind
and device steps were not run.

On the `upstream-1.1.0` branch (FORK-148, UPS-007, 2026-12-31)
upstream's Options pages open a list for a number (Music, FX, sensitivities)
where they opened the held-A slider; browser touch has that list's arrows and
Cancel already. This fork's own pages (Iron Sights and below) keep the
slider, whose effect shows while it moves: `portSheetListCount` in
`port/src/menu_sheet.c` asks which page is up. `touch-slider-audit.mjs` edits
Iron Sights > Graphics > Clarity now (`MIDAS_SLIDER_Y=180`), not Music.

On the `upstream-1.1.0` branch (FORK-148, UPS-009, 2026-12-31) the pause menu
of a split screen, Co-Op's watch and multiplayer's own, shows the watch's
touch arrows, Select and Back. Touch asked only whether the solo watch was up,
so player 1 could open either menu by touch and had no control to move in it
or to leave it but Start. `portWebTouchContext` (`port/web/touch.c`) now also
asks `portWebPauseMenuUp` (`port/web/runtime.c`) about player 1's menu.
`test_web_touch.c` covers it, and `web/tools/touch-coopwatch-audit.mjs` plays
it with the private ROM: in Chrome player 1 opens Co-Op's watch in a two-view
Dam, turns to Inventory, equips the Covert Modem, and leaves with Start and
with B. `main` has the same fault in multiplayer.

On the `upstream-1.1.0` branch (FORK-148, UPS-010, 2027-01-01) upstream's new
multiplayer set-up pages need nothing new from touch. Random Arenas, Music
and Cheats take a tap on a row, and the character page, head row included,
has the on-screen D-pad it had. `web/tools/touch-mpsetup-audit.mjs` plays all
four with the private ROM and reads back the arenas it left out.
