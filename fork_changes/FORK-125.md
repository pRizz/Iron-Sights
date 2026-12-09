# FORK-125 — Hide Touch With Controller

**Status:** Implemented on 2026-12-08 for
[issue 11](https://github.com/pRizz/Iron-Sights/issues/11) ("Disable touch
controls when controller connected"), with the owner's choice of "last input
wins" over hiding while a controller is merely connected. Not yet tried on a
phone or tablet with a real controller, or with the real ROM in the browser.

**Inherited behaviour:** Upstream has no browser target. Before this entry the
browser touch overlay (FORK-028) stayed on screen whenever touch mode was on,
even while a controller drove the game; the only way to remove it was the
page's "On-screen touch controls" checkbox, behind F2 on the launcher page,
which also changes touch mode's menus and picture density.

**Now:** **Gameplay > Iron Sights > HUD Additions > Hide Touch With
Controller** (`[display] touch_hide_with_controller`, On/Off, default On,
browser only):
- A button press or stick push (past half way) on player 1's controller
  hides every touch control and menu touch aid, in gameplay, menus and the
  watch alike. A hint reads "Controller in use · Tap the screen for touch
  controls" for five seconds.
- The overlay's bare surface stays over the canvas. The first touch (or
  click) on it brings the controls back and does nothing else, so a tap to
  wake never fires, selects or reaches SDL as a mouse press.
- A key press, or unplugging the controller, also brings them back: the
  game then shows keyboard prompts (`portInputP1PromptDevice`), and the
  controls follow them.
- Off: the controls always show while touch mode is on, as before.
- While hidden, native prompts name the controller's controls rather than
  the overlay's (the bind capture's "Del or Hold to Unbind" instead of "Tap
  Unbind or Cancel"), and the corner ammo is no longer raised for the hidden
  buttons.
- Hiding is not the page checkbox: touch mode, its saved preference, its
  menu behaviour and picture density are unchanged.

Why "last input wins": browsers report a controller only after its first
press, so "connected" means "used" anyway; a paired controller left aside must
not take touch away; and a tap brings the controls back without a menu.

**How.** `port/src/input_pc.c` already records which of player 1's devices
pressed last, for prompts; where it records a controller press it now calls
`portWebTouchPadUsed` (`#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)`,
one line). `port/web/touch.c` keeps the setting beside Touch Controls Opacity
and a lead flag: `portWebTouchPadInCharge` answers it, dropping it when touch
or the setting is off or the prompts are keyboard ones again, and
`portWebTouchWake` clears it. `portWebTouchEnabled`, which native prompts ask,
and the HUD corner report now mean "touch controls showing". The overlay
(`web/src/touch-controls.tsx`, through `createControllerLead` in
`web/src/touch-controller.ts`) reads the flag each frame next to the opacity.
While it is set the overlay root keeps its surface and marks itself
`data-controller`; one rule in `touch.css` hides every child but the hint,
the phone-keyboard field closes, every held touch is released, and the
root's own `pointerdown` wakes it. The hint wording moved from the component
into `touchHintText` in `web/src/touch-hints.ts`, unchanged, which keeps
`touch-controls.tsx` under the 628-line limit.

**Setting placement.** Browser-only like FORK-079 and FORK-080: the option
entry (`port_options.c`), folder row (`front.c port_sheet_rows_is_hud`), watch
row (`port_watchpages.c sIsHud`) are inside the same guard; `joy_port.c`
already hands every `touch_` key to `portWebTouchOptionGet/Set`. The key is
in HUD Additions' Reset This Page list (`port_settings_reset.c`). Help text:
`port_option_help.c` (row and the HUD Additions page summary),
`tools/midas_ini_help.txt` and the README touch paragraph.
`scripts/port/lp64_equiv_profile.py` turns it on in the all-features profile.

**Input idioms.** The setting is an ordinary On/Off row. The hidden overlay
wakes on a touch or a mouse click, and a key press shows it too; nothing
waits on an input another device cannot send.

**Performance and loading.** One more exported call a frame from the overlay's
existing monitor loop, and no drawing, texture, shader or file read: no
benchmark or late-load audit applies.

**Sources.** `port/web/touch.c`/`.h`, `port/src/input_pc.c`, the rows above,
`web/src/touch-controller.ts` and its test, `touch-controls.tsx`,
`touch-hints.ts`, `touch.css`, `runtime-types.ts`, the
fixture switch in `web/tests/touch-driver.tsx`,
`web/tools/touch-controller-audit.mjs` (run by `touch-ui-audit.mjs`) and
`scripts/port/test_web_touch.c`.

**Validation.** The touch bridge regression (`test_web_touch.sh`, in the
pinned `emscripten/emsdk:6.0.13` image) passes with a new case: default on,
a controller press hides, prompts and the HUD corner follow, a wake, a key
press, unplugging, the setting or touch turned off each show them, and an
off setting never hides. The ROM-free touch UI audit (`MIDAS_BROWSER=chrome
node tools/touch-ui-audit.mjs`) passes with a new step: a held Fire is
released on the handover, every control and the stick leave, the hint shows,
the corners uncover, the centre of the screen still hits the overlay, the
waking tap presses nothing, and a menu hides and wakes the same way.
`touch-controller.test.ts` (5 tests: following the game, waking, a touch
on showing controls left alone, no game yet, the hint words) and all 305
web unit tests pass, as do TypeScript and Prettier on the changed files.
The browser game builds (`web_build.py video`). `test_lp64_equiv_cases.py`
passes; `test_lp64_equiv_video.py` cannot run on a Windows host (it starts
a Linux program). No native build was run: every native-visible line is
inside `#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)`.
