# FORK-013 — Persistent adaptive health and armor gauges

**Status:** Implemented.

Added **Gameplay > Iron Sights > HUD Additions > Health Display: Automatic / Always**, defaulting to
**Always** (`[display] always_health=1`) on all platforms. Both the shared
in-memory default and first-run INI writer use Always; existing saved choices
remain authoritative. This restores the original fork default and supersedes
the temporary Automatic default shipped in `2680157` at the owner's request.
Always keeps the native curved gauges
visible during live gameplay, showing actual health and armor at 75% of the
original thickness when emphasized. After three quiet seconds, they smoothly
fade to 25% opacity and 20% of the original thickness over one
second, preserving their placement and arc radius. Accepted damage and health
or armor changes restore full emphasis, independently of damage indicators.
State and timing are per player and pause with gameplay. The setting works
independently of the weapon strip; menus, cutscenes and death do not gain
persistent gauges. Automatic retains the original temporary gauge behavior,
and watch-menu gauges retain their original presentation. Damage/immunity
timers are unchanged.

**Sources:** [HUD state and gauge styling](../port/src/port_hud.c),
[gauge rendering](../src/game/bondview2.c), [settings](../port/src/port_options.c),
[first-run defaults](../port/src/video.c),
frontend/watch Iron Sights pages, [README](../README.md),
[INI reference](../tools/midas_ini_help.txt).
**Checks:** [HUD tests](../scripts/port/test_hud.sh) cover idle timing at
30/60/120/240 Hz, pause/player isolation, damage refresh with indicators off,
visibility gates and gauge geometry/alpha. [ADS tests](../scripts/port/test_ads.sh)
cover menu availability and setting persistence, including the Always default
and explicit Always/Automatic choices. The HUD audit explicitly opts into Always
for persistent-gauge captures, supports `-AutomaticHealth` for temporary gauges,
and captures active/idle health with a refreshed weapon strip.
Windows and Linux builds passed. Visual captures checked the HUD settings page,
full/quiet gauges in solo and split-screen, and Automatic mode without
persistent gauges.
Persistent gauges are now built in per-frame display memory. Previously, the
game thread rebuilt the player-owned gauge vertices at full stock size and alpha,
then restyled them in place. Meanwhile the render thread (on by default whenever
`tickhz` is not 60) could still be drawing the previous frame from the same
buffer. A frame read between those two steps drew segments at about five times
the quiet thickness and up to four times the opacity, which explains the
intermittent "blown out" gauges. The in-game path now allocates its vertices and
both gauge display lists with `dynAllocate`, from the double-buffered frame heap.
The watch keeps its player-owned buffers. N64 builds keep the original in-place
path. Sources: `bondviewRenderGaugeBars` in `src/game/bondview2.c` and
`PORT_GAUGE_BAR_GFX` in `port/include/port_hud.h`. The fix was inferred from
code: the report could not be reproduced, and no capture shows the race. HUD
tests and the Windows build pass.
The restored default passes HUD/ADS/upstream regressions, Windows and optimized
Wasm builds, 155 browser unit tests and type/site checks. An isolated first-run
Windows INI and HUD settings capture verify Always; imported Automatic stays
intact through the actual-game backup restart. The two-pass gallery reproduces
all 107 images unchanged; freshness/integrity and eight gallery workflow tests
pass. Evidence is private under `build/file-menu-*`, `build/web-files` and
`build_win/health-default-first-run-*`. Publication is tracked in WEB-006.
