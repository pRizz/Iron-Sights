# FORK-146 — Frame pools that grow, and one report of how full every pool is

**Status:** Implemented 2026-12-26. The first form, a larger buffer that left
things out when nearly full, fixed an overflow that crashed the render thread
with many guards in view. The same day the buffer was made to grow instead,
and the pool report reached every build and the crash reports. The overflow
was first taken for the cause of the players' `gfx_run_dl` reports; it was not
(see The fault).

**Inherited behaviour:** every frame's drawing commands go into one half of a
buffer whose size comes from the stage's `-mgfx` token, and its vertices,
matrices and lights into a second one sized by `-mvtx` (`dynInitMemory`,
`src/game/dyn.c`; doubled on PC). Every drawing function appends commands
through a bare pointer and nothing checks the end. The sizes suit the
original's guards: 122,880 bytes a half on Streets, 143,360 on Archives,
Facility, Control and Surface.

**The fault.** Reinforcements (FORK-081) puts many more guards in view and
Enemy X-Ray (FORK-110) draws each twice more. Only Visual Dead Bodies Kept
(FORK-114) had added room, for its own bodies, so its Original level had the
least. With `reinforcements=5`, `enemy_xray=1` and `dead_bodies_kept=0`
Archives wrote 171,832 of 143,360 bytes, and at `reinforcements=5` with
Enemy Boxes too Streets wrote 149,760 of 122,880. The second half's excess
goes into the first half of the vertex pool, which the game thread fills for
the next frame while the render thread still reads the commands, so vertices
are run as commands. A 64-bit build stopped with a named error instead
(`portLp64PoolFatal`).

- Corrected 2027-01-01: this is not what players reported. The Sentry group
  `gfx_run_dl` (15 reports by 2026-12-26) went on after the change, with six
  reports from five players on builds that have it and every pool well under
  half full. Their cause was Visual Dead Bodies Kept writing over a model's
  display list pointer ([FORK-114](FORK-114.md)). The overflow was a fault of
  its own, found by the runs below; no report is known to come from it.
- Reproduced on the build before the change with `render_thread=1`: two
  Archives runs (with and without Enemy Boxes) ended in `Unknown GBI opcode
  0x99` and `0x98` within 30 seconds; the same runs that stayed inside the
  buffer (Control, and Archives without Enemy X-Ray) did not.

**Now, the frame pools grow** (`port_dyn.h` has the rules):

- A half starts at the stage's own size. When it has too little left it goes
  on in another block from the stage's memory bank: 16,384 commands, or
  256 KB of vertices (or the request's own size when that is larger). The
  commands jump there with a branch command (`gSPBranchList`), which the
  renderer follows as the console did. A block is kept and used again until
  the stage ends, so only the first frame that needs it takes it.
- Room is asked for between things drawn, not at each command: `portDynRoom`
  before a room, the gun, the watch, the messages, the HUD and the like, and
  at each line of text; `portDynPropRoom` before a character, object, effect
  or X-ray figure. Each promises 4,096 commands (`PORT_DYN_STEP_GFX`). The
  vertex pool has one allocator (`portDynAllocate`) and grows inside it.
- **The ceiling.** A half adds at most 15 blocks and growth leaves 4 MB in
  the stage's bank. Only then is a character, object or effect left out of a
  frame, as in the first form: while under 16,384 commands or 64 KB of
  vertices are left in the opaque pass, 4,096 and 16 KB in the translucent
  one, which runs longer because it turns the matrices of what the opaque
  pass drew into the renderer's form. A request the vertex pool cannot meet
  still stops the game.
- **A step that writes too much is named.** The report's `largest draw step`
  shows how near any comes to its 4,096 commands, and one that passes it
  logs `ge: draw step "NAME" wrote N commands` (eight lines at most). A frame
  that ends past a block stops a 64-bit build and is logged once at 32.
- The first form's least size (65,536 commands a half) is gone: growth makes
  it needless, and it did not match the sizes in `lp64_budgets.txt`.
- Suspend Points save the block tables with the bank that holds the blocks
  (`embed_state_layout.py`).

**One report for every pool.** What 64-bit builds logged of each pool's use
(LP64-004 to LP64-006, FORK-089) moved from `port_lp64.c` and
`port_lp64_synth.c` to `port_pools.c` and `port_pools_synth.c`, for every
build. Its functions are now `portPool...`; the FORK-089 pages keep the old
`portLp64Pool...` names. A 64-bit build's lines are unchanged, as its
harnesses read them; a 32-bit build prints `ge: pool peak POOL USED of SIZE
bytes` at each stage's end and `ge: pool "POOL" exhausted`. Every crash
report has a `pools` list (Windows, Linux and macOS), and the Windows crash
log the same lines: each pool's use now, its peak this stage, its size and
how many requests it refused.

No setting. Harness switches: `GE_DYN_FIRST=KB` makes each half start
smaller, so that ordinary play grows it, and `GE_DYN_MAX_BLOCKS=N` lowers
the ceiling.

**The list of props near a place** (2027-01-01). `roomGetProps` lists every
prop in the rooms around a point, for collision, line of sight, explosions and
guards' movement. The inherited list has 512 places and nothing checks its
end, though a stage has 600 props and Reinforcements (FORK-081) adds up to
960; guns dropped in one area passed it and wrote over the room tables behind
it. A prop is listed once, so the list now has a place for every prop there
can be (`chrai.h`, 23 KB) and cannot overflow. It is sized for the heaviest
level at every level, because it is made before a stage knows its
Reinforcements share. The 256 blocks that say which props a room holds stay as
they were: the same fights used at most 109. Their use is now in the pool
report (`room prop blocks`), and running out of them, which the original
leaves unsaid, is logged. On the `upstream-1.1.0` branch (FORK-148) upstream's
own `roomGetProps` also stops at the list's end and leaves the rest of the
props out; both changes stay, so the list has a place for every prop and
nothing is left out.

**The stress test.** [`pool_stress.py`](../scripts/port/pool_stress.py)
([guide](../scripts/port/pool_stress.md)) plays every level and arena with
the settings that add the most guards, effects and drawing, ranks the pools
by their fullest moment, and fails when one passes 75% of its size, turns a
request away, a drawn thing passes its allowance, or a run crashes. It needs
the ROM and is run by hand; CI runs its tests
([test_pool_stress.py](../scripts/port/test_pool_stress.py)). For it the
report gained four pools that had not been measured: `props`, `characters`
and `visible rooms` ([port_pools_game.c](../port/src/port_pools_game.c)) and
`audio commands`, whose writers nothing bounds. A full prop or synthesizer
parameter pool, which the original leaves unsaid, is now logged. A benchmark
run (`GE_BENCH_END`) prints the peaks before it leaves.

**New settings join it.**
[`pool_stress_settings.txt`](../scripts/port/pool_stress_settings.txt) says
of each setting this fork adds whether the stress test plays with it, and
why. [`pool_stress_settings.py`](../scripts/port/pool_stress_settings.py)
([its tests](../scripts/port/test_pool_stress_settings.py)), run by the
pre-commit hook and CI, fails when a setting has no line, when a line names
none, and when the list and the test's own `STRESS` differ. Going through
all 105 added nine to the test: instant reloads, unlimited ammo, the health
display, weapon icons, hip-fire arms, hit sounds, shootable bodies, the hit
map and the projectile arc, for which the fight with bodies holds a grenade
launcher; and Debug Aim Assist Cone with the ADS Aim Assist it needs.

**Sources:** [port_dyn.c](../port/src/port_dyn.c),
[port_dyn.h](../port/include/port_dyn.h),
[port_pools.c](../port/src/port_pools.c),
[port_pools.h](../port/include/port_pools.h),
[port_pools_synth.c](../port/src/port_pools_synth.c),
[port_wallhack_xray.c](../port/src/port_wallhack_xray.c), the crash reporters
in `port/crash` and `port/src/main.c`; hooks in `src/game/dyn.c`,
`chrprop.c`, `bg.c`, `lv.c`, `bondview2.c`, `textrelated.c`, `gun.c` and
`src/boss.c`.

**Validation (2026-12-26, hidden runs, render thread on):**

- A tour of every room (`GE_LOADTOUR`) with `reinforcements=5`,
  `enemy_xray=1` and `dead_bodies_kept=0`: Archives, Streets, Control and
  Surface at 32 bits and Streets at 64, with Facility (32) and Aztec (64) at
  the defaults, all finished with no overrun and nothing refused. In a
  50-second Archives run each half grew by one block.
- Growth forced with `GE_DYN_FIRST=24` on Streets (both widths) and
  four-player Temple: the same use as without it, and on Streets the five
  pictures compared at 32 bits (`GE_SHOT=300`) are identical to those of the
  ordinary sizes.
- The ceiling forced (`GE_DYN_MAX_BLOCKS=0`, a 60 KB half at 32 bits, 120 KB
  at 64): Streets and Archives finished their tours with things refused and
  no overrun.
- Largest step: 31,752 of 32,768 bytes on a page of menu text while text
  asked for no room, 4,144 once each line does (9,696 of 65,536 at 64 bits).
- `audit_states.ps1 -CrossProcessOnly -RenderThread` under `GE_DYN_FIRST=24`:
  saved, restored and restored in a new process with grown pools.
- `test_sentry_windows.py` at 32 bits: all 11 cases, and the report has the
  `pools` line. The Linux and macOS tests check the same line; they run in
  CI and were not run here.
- `test_dyn.sh` covers growth, reuse, going back to an earlier block, both
  limits at the ceiling and the vertex pool, and `test_lp64_address.sh` the
  report, at 32 and 64 bits.

- The stress test, all 20 missions three ways and six arenas (66 runs, ten
  minutes), 32 bits: no failure. Fullest: the held gun's memory 65%
  (19,536 of 30,000 bytes), synthesizer parameters 61% (Cradle, fighting),
  room memory 57% (Aztec), props 42%, audio commands 13%, and 2 of the 15
  blocks each frame pool may add. The largest draw step was 10,640 of
  32,768 bytes (Depot). At 64 bits, the same 66 runs: no failure;
  synthesizer parameters 69% (Egyptian), room memory 64% (Silo), the held
  gun 47%, audio commands 14%, 2 blocks. The synthesizer figure moves
  between runs (61% and 55% on Cradle), since the mixer follows the clock,
  so of these pools it is the likeliest to pass 75% by chance.
- The stress test with the longer list, 66 runs at each width: no failure.
  At 32 bits the held gun 65%, room memory and synthesizer parameters 57%,
  props 41%; at 64 bits room memory 64%, synthesizer parameters 60%. The
  largest draw step was 35% of its allowance (Depot), and 2 blocks were
  added. Pictures from Archives and Control show the arc, the cone, the
  boxes and the HUD lines being drawn.
- The stress test under `GE_DYN_FIRST=60 GE_DYN_MAX_BLOCKS=0` on Archives
  fails, as it should. It also showed what the tours above did not: at the
  ceiling a fight that needs vertices for something that must be drawn stops
  with the named error `Frame data buffer exhausted`. A real level gets there
  only with under 4 MB of its 64 MB bank left; the fullest left 57 MB.

**Validation of the prop list (2027-01-01, hidden 32-bit runs):** Facility
with `reinforcements=5` forced and sent every 10 ticks and
`GE_DEAD_BODIES_KILL=10` leaves hundreds of guns in one area. Before the
change it crashed near tick 4,800, with bodies kept or not, in whatever next
read the tables behind the list; a temporary counter read 531 props in one
query just before. After it, three runs (no body kept, 100 kept, 100 kept and
stained) played their 9,000 ticks, with 960 to 1,160 props in use. The stress
test played its 66 runs with no failure; `room prop blocks` came to 30% at
most (Archives). The list is filled as before, so nothing was timed, and no
64-bit game was played with it.

**Cost:** no triangle and no draw call. The counts added for the stress test
are read every 15th frame and were not timed. The smoke benchmark (hidden runs, i7-10870H
and RTX 3070 laptop, 1920x1080, against the commit before growth, three
repeats) gave these median frame times in ms, before and after:

| Route | default | matched |
| --- | --- | --- |
| Cradle | 2.71, 2.67 | 2.12, 2.14 |
| Dam | 2.61, 2.62 | 2.09, 2.11 |
| Four-player Temple | 3.48, 3.36 | 2.38, 2.44 |

Temple's Game ms moved -8% in one preset and +10% in the other. Four more
runs of the second, in the opposite order, gave 0.53 and 0.55 ms and average
fps within 2%, inside the runs' own range. None of the new functions is in a
Cradle profile's lists or its differences table. Growth itself takes memory
the stage already holds and loads nothing, so no late-load audit was run.

**The sanitized buffer harness after the change (2026-12-26).** The commit
that added the pool reports gave `scripts/port/test_buffer_helpers.h` a
stand-in for `portConLogf` and left the one `scripts/port/test_lp64_poison.c`
already had, which includes that header. `MIDAS_BUFFER_SANITIZE=1 bash
scripts/port/test_buffers.sh` then stopped at a redefinition. CI's harness
job had been stopping just before it, at the text harness's missing
`portDynRoom`, and stopped here once the stress test's commit gave that
harness its stand-in, so no release was published for either push. The
duplicate in `test_lp64_poison.c` is removed. With it gone
the sanitized and the plain `test_buffers.sh` both pass in the aarch64
container (GCC 13, 64-bit); the 32-bit width and the rest of CI's harness
job after that step were not run locally.

On the `upstream-1.1.0` branch (FORK-148, UPS-003 Tasks 7 to 9, 2026-12-28)
`portPoolSynthParamRefused` (`port/src/port_pools_synth.c`) logs nothing in
a comparison build (`GE_COMPARE`). There the game thread mixes one frame a
field, and bunker2's demo drops 34 synthesizer updates at either width by
the size the owner kept on 2026-11-24 (the withheld line of
`lp64_budgets.txt`); that build counts each drop itself (`ge: compare:
synthesizer updates dropped N`). The equivalence runner fails a run on any
`ge: lp64: pool` line, so the refusal line this entry added failed bunker2
in every comparison run with video. `main` has the same fault: its own
video comparison build at 6ad60551, built to check, fails bunker2 the same
way. Other builds log the refusal as before. Also found here and left for
`main`: `lp64_play.py peaks --budget` fails on the four tables this entry
added to the report, which `lp64_budgets.txt` does not list (FORK-089).

On the `upstream-1.1.0` branch (FORK-148, UPS-009, 2026-12-31) a level is
played a fourth way, `coop`: four Co-Op players, each with a whole frame of
the mission drawn in their quarter, wander and fire with every stress setting
on. All 86 runs end with no frame over its memory. One pool
passed 75%: the trigger hand's gun room, 80% in Facility. It holds one model
at a time, the button-pressing hand or the watch laser, each at most 35,936
of 45,008 bytes, in a solo mission as well, so `pool_stress_reviewed.txt`
allows it 80%.

On the `upstream-1.1.0` branch (FORK-148, UPS-010, 2027-01-01) each of the
six multiplayer arenas is played three ways by four players, with names over
their heads: `versus` as before, `flags` (Capture the Flag, four teams) and
`hill` (King of the Hill). Of 98 runs none passed a limit, and the arenas'
new ways are the fullest in no pool. The fullest arena figure is 50%, the
held gun's room in Temple. Jungle's Co-Op run came to the run's time limit
while other jobs held the laptop, and was run again alone.

With the longer prop list from `main` merged in (2027-01-01) the 98 runs were
played again. No pool refused a request or ran out. Archives' Co-Op run came to
the time limit at 17 to 20 frames a second beside the other runs, and passes
alone. The synthesizer's parameters reached 75% once, in Facility's Co-Op run.
That figure follows the clock: in eight more runs it was 35% to 60%, and with
the game from before UPS-010 and the one after it played in turn, five times
each, it averaged 41% and 42%.
