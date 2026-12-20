# FORK-042 — Stray casing polygons in the browser

**Status:** Implemented; real-ROM acceptance recorded below.

The browser build drew large flat polygons, yellow or dark, for single frames
after Bond fired a pistol. Upstream's decompiled `casing->vel.z = frac * 0.0f`
multiplies an unset local by zero. GCC yields 0, as the N64 effectively did, so
native is unaffected. Clang folds it to a literal NaN. The casing's position then
stays NaN, so it never passes the `pos.y < floor` landing test and keeps its slot
until all 20 are stuck. Wasm converts the NaN translation to fixed-point 0, which
puts each casing on the camera, where it spins; at some angles its triangles cross
the camera plane and fill the screen. x86 converts NaN to 0x80000000, which throws
the casing out of view. The casing velocity is now an explicit 0.0 in both variants
of the ejection code, so native behavior is unchanged and browser casings now eject
and fall visibly. The hazard could return through an upstream merge, so a ROM-free
source test rejects the old expression.

`render-flash-audit.mjs` reproduces this by firing at the reported Dam position and
fails on a one-frame flash of 100 or more grid cells. `MIDAS_FLASH_MANUAL=1` keeps
the last 180 frames when a player presses F8, which is how the glitch was first
captured; `MIDAS_FLASH_TRACE_DRAWS=1` adds vertex data for draws reaching the camera
plane. Frames stay in ignored local directories.

**Audit repair (2026-12-19).** The audit had not got past startup since the
in-process icon stage (FORK-019, 2026-11-07), five days after it was written.
Each run starts a new browser profile, so each run plays that stage behind
the startup screen. The audit waited for 240 drawn frames, which the stage
reaches with about nine seconds of it left, closed the controls, which pauses
the game, and clicked Resume game. A page paused while it is still starting
shows Startup paused with its own Resume startup button, and the startup
screen covers Resume game, so the click timed out after 30 s. That is the
page as designed, not a page fault, and the page from before the start step
change of the same day (`ca1a7625`) does the same. The audit now closes the
controls, presses the button the page offers (Resume startup while the
startup screen is up, Resume game after it), waits for the startup screen to
come down, and judges no frame while `_portWebIconStageBusy()`: the stage
plays Dam with live controls too, which is what the audit waits for. The
start is `closeControlsAndResume` in `web/tools/audit-startup.mjs`, which
the other audits with this start share (FORK-019); this audit asks it for no
title frames, since its recorded taps pass the title themselves.

Past startup the audit failed its own check on the unchanged runtime: 25
flashes of 100 cells or more in 7,278 frames, the largest 161. None was stray
geometry. The PP7 is empty after about 105 shots, a minute into the 150 s,
and from then each scripted trigger tap is a slap: Bond's bare hand crossing
the picture differs from both neighbouring frames. The runtime of commit
`a64b3c53`, built again and run with its own audit, slaps from the same
moment, and there the hand measured at most 60 cells and the pistol's flashes
36. Its picture was 853x480 and checked at 59 frames a second; today's fills
the 1280x800 window and is checked at 48, and the hand covers more cells and
moves further between two frames. Which change since accounts for how much
was not isolated. The largest harmless flash was a slap all along, and the
threshold of 100 no longer cleared it. The scenario now runs with
`GE_CHEATS=invuln,guns` (all guns and infinite ammo), so every tap fires the
PP7 to the end: about 200 shots and casings in place of 105, the largest
harmless flash 48 cells, the threshold still 100. A new check fails a run
with fewer than 100 flashes of any size, so a run whose firing stopped cannot
pass by seeing nothing. `MIDAS_ANGLE` has no effect on this audit, which
starts the browser with its default backend.

This fix did not need depth clamp or mipmap changes: experiments with both left the
polygons.

A Clang `-Wuninitialized -Wsometimes-uninitialized` scan of the 287 web source files
reports 21 further warnings in decompiled game code. Each was reviewed for the same
hazard, and none needs a change. `gunfire.c` uses `#line`, so its warning is listed
by variable; line numbers elsewhere are as Clang reports them:

| Site | Variable | Verdict |
| --- | --- | --- |
| `chrprop.c:980` | `new_var` | Matching no-op; assigned 300 before its first real use |
| `front.c:1474` | `image` | Unreachable; the option icon is only ever 0, 1 or 2 |
| `front.c:17952` | `text` | Unreachable; three bit tests always count 0 to 3 |
| `gunfire.c` | `sp74` | Unreachable; inner branches cover the outer guard's four states |
| `image.c:420` | `indicesperbyte` | Paletted path only; see below |
| `model.c:1642` | `matrixPtr` | Matching no-op, `if (matrixPtr);` |
| `objecthandler.c:816` | `next` | Matching no-op, `if (next);` |
| `options.c:4461` | `sp60`, `sp5C` | Dead; `unused_draw_watch_inventory_page` has no callers |
| `options.c:5212` | `dpadtext` | Unreachable; the guard requires one of the four tested buttons |
| `options.c:5293` | `ctext` | Unreachable; the guard requires exactly one tested button |
| `othermodemicrocode.c:414` | `depth2`, `lrs`, `sp138`, `line` | Depth is a 2-bit GBI size; see below |
| `othermodemicrocode.c:681` | `line` | As above |
| `propobj.c:4824` | `previousOpenPosition` | Dead; both sides of the guard are set to 0, documented in source |
| `propobj.c:5175` | `sp63C` | Overwritten, or left unread with `hitGround` at 0, documented in source |
| `propobj.c:7606` | `tmp1` | No effect; only copied to `tmp2`, which is never read |
| `stan.c:1675` | `uninitialized` | Not a web defect; see below |
| `stan.c:2139` | `polygon` | Matching no-op, `if (polygon);` |

`texInflateZlib` reads a palette for every image, so `texAlignIndices` should only
see paletted formats, and Clang compiles it as 1 index per byte for CI8 and 2
otherwise. `tex->depth` is a 2-bit field, while `tconfig->depth` is a byte from game
data that is also passed to the RDP as a 2-bit size. `stan.c` is the one read that
can execute: when a walk fails before saving an edge, `stanSavedColl_pointI` gets
the unset value. Native reads an unwritten stack slot, which is garbage. Wasm reads
a zero-initialized local, which is a valid index, so the web build is the safer one
here. Temporary counters on an instrumented web build logged no non-paletted format,
out-of-range depth or unset `stan.c` read during walk-and-fire routes in Dam, Facility
and Statue. That is a sample rather than proof for all missions. The native `stan.c`
read is left as inherited behavior, with no observed failure to justify changing it.

**Sources:** [casing ejection](../src/game/gunfire.c),
[source regression](../web/tools/casing-velocity.test.mjs),
[flash audit](../web/tools/render-flash-audit.mjs).
**Validation:** In headless installed Chrome on one host, the firing scenario gave
6 flashes of at least 100 cells in 11,887 frames before the fix, worst 1,776 cells.
Two runs after it gave none in 14,623 frames, worst 70. Native gave none in 8,992
frames, worst 98, so the remaining flashes are ordinary muzzle effects. A web capture
after the fix shows a brass casing ejecting beside the PP7. The player's own F8
captures showed the same polygons before the fix; a by-ear-and-eye check on the
deployed build has not been done. Edge and Firefox were not rerun for this fix.
Web unit tests, TypeScript, native buffer, upstream-merge and HUD checks pass, and
two-pass gallery regeneration changes zero image cells.
The repaired audit, in headless Chrome on the development laptop against the
runtime of commit `fcc9d3b7`: four runs in a row passed, each 6,978 to 7,010
frames with 502 to 517 flashes, the largest 44, 48, 45 and 44 cells. With
`frac * 0.0f` put back in the two ejection lines and the runtime rebuilt, it
failed with 6 flashes of at least 100 cells in 6,877 frames, the largest
1,900, and the saved frame shows the yellow polygon. With the trigger taps
ended at tick 2,000 it failed on the new check with 43 flashes. A replay with
no taps at all never reaches Dam (the taps also pass the title after the icon
stage) and times out. The other browser audits that closed the controls at
240 frames and clicked Resume game stopped at the same place and were
repaired the same day (FORK-019).
With the shared start, against the runtime of commit `12176e5b`, two runs
in a row passed: 7,052 and 6,642 frames with 488 and 469 flashes, the
largest 44 cells both times. The two failing cases above were not run
again; the scenario and its checks are as they were in those runs.
