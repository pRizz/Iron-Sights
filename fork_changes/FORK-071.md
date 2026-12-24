# FORK-071 — Reload Speed: slower or faster player reloads, up to instant

**Status:** Implemented on 2026-11-10 at the owner's request, built for
Windows and play-tested by the owner, then committed and pushed to `main` on
2026-11-10. Linux, Steam Deck and browser builds not run locally. The slow
choices (1/8x to 1/2x) were added on 2026-11-28 at the owner's request, built
for Windows and play-tested by the owner, then committed and pushed to `main`
on 2026-11-29.

Inherited behaviour: a player reload is four first-person hand states in
`gunfire.c`. RELOAD_START checks the magazine is not full and spare ammo
exists, RELOAD_LOWER tilts the gun down (16 fields at NTSC), RELOAD_SWAP plays
the cock sound (17 fields and at least two ticks) and RELOAD_RAISE refills the
magazine on its first tick and brings the gun back up (23 fields). That is 56
fields, about 0.93 s, and the gun cannot fire until RAISE ends. Each state's
pose is computed from its field timer (`field_890`), which advances by
`g_ClockTimer` per tick.

**Iron Sights > Aiming and Movement > Reload Speed**
(`[display] reload_speed`, default 1 = Original) offers, slowest first,
1/8x, 1/4x, 1/3x, 1/2x, Original, 2x, 3x, 5x, 10x and Instant:

- A multiplier advances the timer of RELOAD_LOWER, RELOAD_SWAP and
  RELOAD_RAISE by that many times the tick's fields, so the same motion plays
  faster. SWAP's two-tick minimum stays. Counted from the state thresholds
  (not timed in game), a 60 Hz reload takes 29 ticks at 2x, 20 at 3x, 13 at
  5x and 7 (about 0.12 s) at 10x.
- A slow choice (midas.ini `reload_speed=-2`, `-3`, `-4` or `-8`, stored as
  the negative divisor) divides the fields. `field_890` holds whole fields, so
  each player's hand keeps the remainder (in 1/divisor fields) to its next
  tick and starts each new state with none; the LOWER and RAISE poses add
  that remainder's fraction, so the slowed motion moves every tick instead of
  holding each pose for the divisor's ticks. Counted from the thresholds (not
  timed in game), a 60 Hz reload takes 112 ticks (about 1.9 s) at 1/2, 168
  (2.8 s) at 1/3, 224 (3.7 s) at 1/4 and 448 (7.5 s) at 1/8; the cock sound
  still plays once, at SWAP's start, and the gun cannot fire until RAISE
  ends. The remainder is not part of a suspend image, so a resumed reload can
  lose under one field.
- Instant (midas.ini `reload_speed=0`) ends LOWER, SWAP and RAISE on the tick
  they start, so the whole reload completes on the tick it begins, through
  the native refill (`sub_GAME_7F0649D8`, which also creates the rocket and
  sets the shotgun's visible shells), cock sound and trigger handling. The
  gun never dips, and with the native automatic reload on an empty magazine
  it keeps firing until the spare ammo runs out.
- midas.ini accepts any whole number from 0 to 10 (the menu snaps an
  unlisted one to the nearest choice); larger values read as 10. Of the
  negative ones, -1 reads as 1 (Original), -5 as -4 and -6 or lower as -8,
  the nearer slow choice in speed. Before the slow choices every negative
  value read as 1, so an old midas.ini holding -2 to -4 now reloads slower.
- Only the player's reload changes: guards reload through their own
  animations, and weapon switches, the watch and firing keep their timing.
  Demo playback (`get_is_ramrom_flag`) keeps the native reload, since
  recorded input expects it. Multiplayer players share the global setting.

**Hooks** (`gunfire.c`, inside `#ifndef TARGET_N64`, with the N64 build
keeping the inherited code): the `field_890` advance calls
`portReloadSpeedFields` with the hand, `RELOAD_INSTANT()` (`portReloadInstant`;
0 on N64) is added to the end conditions of RELOAD_LOWER, RELOAD_SWAP and
RELOAD_RAISE, and the LOWER and RAISE pose angles read the timer through
`RELOAD_POSE_FIELDS` and `RELOAD_POSE_FIELDS_LEFT` (`portReloadSpeedPoseFields`,
which adds the slow fraction; on N64 the inherited expressions). At every
speed but the slow ones the pose value is the same float as the inherited
`(f32)` timer. The option registers through `joy_port.c`'s option dispatch,
`port_options.c` (ENUM after Visual ADS Kick), the folder's Aiming and Movement
rows (`front.c`) and the watch's (`port_watchpages.c`), with help in
`port_option_help.c` (which also names reloads in the page description),
`tools/midas_ini_help.txt`, the default midas.ini writer (`video.c`) and
README.md.

**Input:** an ordinary option row, so every supported input already
adjusts it the way it adjusts Visual Weapon Kick; with ten choices it wraps from
Instant to 1/8x.

**Sources:** [header with the pure rules](../port/include/port_reload_speed.h),
[setting and hooks](../port/src/port_reload_speed.c) and the
[ROM-free test](../scripts/port/test_reload_speed.c) (included by `test_ads.c`).

**Checks (slow choices, 2026-11-28):** in the `goldeneye` Docker image the
reload test passes with the slow cases: the ini clamping of -1, -5, -6 and
-20; the tick counts above per state (16 fields in 32, 48 ticks at 1/2,
1/3; 23 in 92 at 1/4; 17 in 136 at 1/8), carrying across two-field ticks;
no remainder in demo playback, other states or the original speed; a pose
that rises every tick at 1/8; the hooks keeping players and hands apart and
resetting on a state change; and the menu's first and fourth choices. On top
of `abc498e3`, `test_ads.sh`, `test_upstream_merge.sh`, `test_hud.sh`,
`test_wardrobe.sh` and `test_states.sh` pass at 32 and 64 bits,
`settings_placement.py` and `bright-builds-check.ts all` pass, and the
Windows executable builds in the worktree's own tree
(`worktree_build.py`, FORK-102). The hand gallery was regenerated for the
strict-tier `gunfire.c` change with that executable and reported 0 changed
image cells (the non-slow pose values are bit-identical), and
`hand_gallery.py verify` passes. The owner play-tested the slow speeds in
the Windows build. Not checked in game: Linux, Steam Deck and browser
builds.

**Checks (2026-11-10):** in the `goldeneye` Docker image, `test_ads.sh` passes with the new
test: the default and menu entry; midas.ini clamping; only the three reload
states are scaled, and START, switch, watch and fire states keep their
fields; Instant applies outside demo playback only; and the menu's first and
last choices set Original and Instant. `test_upstream_merge.sh`,
`test_hud.sh`, `test_wardrobe.sh`, `test_states.sh`,
`settings_placement.py` and `bright-builds-check.ts all` pass. The hand
gallery was regenerated for the `gunfire.c` input change with no changed
image cells (only its input hashes moved), and `hand_gallery.py verify`
passes. Not yet checked in game: how each speed looks and sounds, dual-wield, the rocket
launcher and shotguns at Instant, and raised tick rates.

**RetroAchievements (2026-12-23, [FORK-136](FORK-136.md)).** In a build with
RetroAchievements, achievements pause while reloads are faster than Original.
