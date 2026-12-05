# FORK-078 — Explosive Rounds: a small blast where each bullet lands

**Status:** Implemented on 2026-11-14 at the owner's request and built into
the main Windows executable for play-testing. The owner's first play-test
found guards' rounds leaving large smoke plumes and asked for a quicker
blast; the shorter blast and short smoke below replaced the first version's.
The owner play-tested that revision and approved it; committed and pushed to
`main` on 2026-11-14 (`092f276`). Linux, Steam Deck and browser builds not
run locally.

Inherited behaviour: a bullet that reaches a wall or floor makes Rare's
impact spark, explosion type 1 (no damage, no sound, ten shrapnel bits and
smoke 7), plus a bullet hole and a `bullet_spark_create` puff
(`chraiDefaultWeaponFireHandler`, `chrprop.c`). A bullet that hits a guard,
object or door makes only that hit's puffs, blood or hole. A guard's bullet
makes a puff where it lands (`chraction.c`). Explosions take one of 6 slots
(100 with Unlimited Explosions), and every type but 1 and 16 starts the
screen shake.

**Gameplay > Iron Sights > Combat Feedback > Explosive Rounds**
(`[display] explosive_rounds`, default 0 = Off) adds a small blast where each
bullet lands:

- **Visual** (1) is a fireball of size 12 (Rare's smallest damaging blast,
  type 2, is 30), 20 shrapnel bits, a brief pale puff and
  `EXPLOSION_1B_SFX`, with no damage: its damage range and damage are 0, as
  for the spark. The blast is quick: each flare sprite holds its 15 frames
  1.5 ticks apiece (3 in the first version), flares spawn for 24 ticks (21
  in the EU table) and the whole blast ends after about 48 ticks, under a
  second at 60 Hz (93 before). Its smoke is Rare's short smoke 9 (four light
  grey puffs that fade in about a second). The first version used smoke 7,
  as the bullet spark does, whose puffs keep growing and rising for 6 to 10
  seconds; the owner found that guards' rounds piled them into large
  plumes.
- **Explosive** (2) is the same blast with splash damage over a radius
  growing from 30 to 50 units: 0.165 per damage pass, three passes over the
  blast's life (any explosion applies damage every quarter of its life from
  age 8), matching type 2's four passes of 0.125. It damages
  characters, Bond included (so shooting a wall at point-blank range hurts),
  and objects, so rounds can set off barrels and other explosive props. The
  shooting player is credited, as the native stray-shot damage is.
- Placement: a wall or floor hit uses the native spark's point, 26 units off
  the surface. A bullet stopped by a guard, object or door blasts at its
  farthest hit, which is where it stopped, pulled 26 units towards the
  camera (the view-space point `chrHandleBulletHit` computes). A shotgun
  blast makes one blast, at the first pellet that lands. A guard's bullet
  blasts where its native puff appears, including on another guard it hits.
  A guard's shot that hits Bond makes no blast, so no explosion fills the
  screen.

**Whose Rounds** (`[display] explosive_rounds_guards`, default 1 =
Everyone) chooses whose bullets explode: Everyone, guards included, or
Players (0). In multiplayer every player's rounds follow the shared
setting. The row was first labelled Explosive Rounds For, with values
Players Only and Everyone; the owner saw that label run into its value in
the Options folder (both fonts, 1080p captures), and it nearly touched the
value on the watch, where Players Only also overhung the value column. The
shorter label and value replaced them; the midas.ini key is unchanged.

The fork appends three rows to `g_ExplosionTypes` (both the NTSC and the EU
tables, after Rare's 21, rows 0 to 20; not on N64): 21 Visual, 22 Bond's
Explosive and 23 a guard's Explosive. Rows 22 and 23 are identical, except
that damage from a guard's round never shows Bond's hit marker. A
`_Static_assert` after the tables in `explosion.c` ties the guard's number to
the table's last row, so adding or removing a row fails the build.

*Row numbers fixed (2026-11-22, LP64-006 Task 8 cause C, commit "Number the
Explosive Rounds rows as the table has them").* From the feature's landing
until this fix the rounds were numbered 22, 23 and 24, on the belief that
Rare's table had 22 rows (`bondconstants.h`'s enum ends at `EXPLOSION_DEF_21`,
which names no row). The table has 24 rows, so at every width Visual rounds
used row 22, Bond's damaging Explosive row (Visual blasts did splash damage
and credited the shooter); Bond's Explosive rounds read row 23, the guard
row, whose data matches the player row, and the hit-marker test compares type
numbers (23 was not the guard's 24), so his rounds behaved as intended; and a
guard's round, type 24, read
`explosionCreate`'s row past the end of the table into the objects after it,
so its size, shrapnel count, smoke and damage came from unrelated bytes that
differ by build (thousands of shrapnel particles from one blast on i686 and
x86_64, a few on aarch64). Now each mode uses the row its comment
describes.

*[Issue 12](https://github.com/pRizz/Iron-Sights/issues/12) was this defect
(investigated 2026-12-03, no source change).* The report, filed 2026-11-15
against a build from before the fix, was that with Explosive Rounds for
Everyone a guard's round that misses leaves a very large dark smoke cloud
while Bond's leave a small one. In the 32-bit Windows executable the linker
puts `g_SmokeTypes` straight after `g_ExplosionTypes`, so row 24 was the
smoke table's first 64 bytes: a blast of size 0.3 lasting 45 ticks with
20,560 shrapnel bits and smoke type 10, Rare's largest (size 900, dark grey
64/64/64, 900 ticks), where the rounds' own rows ask for smoke 9 (size 16,
25 ticks). Read from a local Windows executable built on 2026-11-15 and from
the current one, whose tables have the same order. Only the Explosive mode
showed it; Visual used one valid row for both shooters. Reproduced with
that executable and the current one in the same isolated Dam run
(Explosive, Everyone, Agent, invulnerable, Bond walking out and standing in
the open for 2,000 frames, `GE_ROUNDS_LOG=1`, a screenshot every 50
pictures): the old one logged 62 guard blasts, all type 24, and from about
tick 1,000 its screenshots are covered by dark smoke; the current one
logged 78, all type 23, and its screenshots show only the small blasts.
The first release with the fix is Native build 384.1.

Rounds never start the screen
shake. A round is skipped unless more than two explosion slots are free
under the cap, so grenades, mines and props still explode with Unlimited
Explosions off. Demo playback (`get_is_ramrom_flag`) keeps the native
impacts, since recorded input expects them. The native spark and puffs are
unchanged and still appear under the blast. `GE_ROUNDS_LOG=1` prints each
blast's type, position and room, and each one held back for the slots.

**Hooks** (all inside `#ifndef TARGET_N64`): `chrprop.c` calls
`portExplosiveRoundsPlayerWall` beside the wall spark's `bullet_spark_create`
when the shot reached a surface, `portExplosiveRoundsPlayerHits` at the end
of `chraiDefaultWeaponFireHandler` when it did not, and
`portExplosiveRoundsShotBegin` / `ShotEnd` around the shotgun's pellet loop
in `chraiCheckUseHeldItem`. `chraction.c` calls
`portExplosiveRoundsGuardImpact` beside a guard shot's
`bullet_spark_create`. `explosion.c` appends the rows, routes `explosionCreate`'s
shake test (US and EU/JP copies) through `portExplosionStartsShake`, which
keeps Rare's exemptions, and adds `portExplosionShowsHitMarker` to
`explosionInflictDamage`'s `portHudHit` call. The options register in
`joy_port.c`'s dispatch, `port_options.c` (after Decorative Pellets), the
folder's Combat Feedback rows (`front.c`) and the watch's
(`port_watchpages.c`), with help in `port_option_help.c` (which also names
tracers and explosive rounds in the page description),
`tools/midas_ini_help.txt`, the default midas.ini writer (`video.c`) and
README.md.

**Input:** two ordinary option rows, so every supported input already
adjusts them as it does the other Combat Feedback rows.

**Sources:** [header with the pure rules](../port/include/port_explosive_rounds.h),
[settings](../port/src/port_explosive_rounds.c),
[game hooks](../port/src/port_explosive_rounds_game.c) and the
[ROM-free test](../scripts/port/test_explosive_rounds.c) (included by
`test_tracers.c`, in `test_ads.sh`).

**Checks:** in the `goldeneye` Docker image, `test_ads.sh` passes with the new
test: the defaults and menu entries; midas.ini clamping; which shooter,
mode and demo state make which row; the row indices after Rare's 21 (22 before
the 2026-11-22 fix above); the
two-slot reserve; Rare's shake exemptions kept and rounds added; the guard
row's hidden hit marker; and the one-blast-per-shotgun-shot queue.
`test_hud.sh`, `test_states.sh`, `test_upstream_merge.sh`,
`test_wardrobe.sh`, `settings_placement.py` and `bright-builds-check.ts all`
pass. The Windows build succeeds. Two isolated 60-second Dam runs
(invulnerable, holding fire in one-second bursts, `GE_ROUNDS_LOG=1`) exited
cleanly: Explosive with Unlimited Explosions off made 48 type-23 blasts with
none held back, and Visual made 48 type-22 blasts (all type numbers in
this paragraph numbered before the 2026-11-22 fix). Two 90-second Explosive
runs where guards attack the invulnerable player also exited cleanly:
Runway made 79 type-23 and 238 type-24 (guard) blasts, and Archives made 107
guard blasts. Those runs used the first version's rows; with the quicker
rows, a repeat Runway run with Unlimited Explosions off exited cleanly with
64 type-23 and 118 type-24 blasts, the slot reserve holding back 114 more
under the guards' fire. The hand gallery was regenerated
for the source change with no changed image cells, and
`hand_gallery.py verify` passes. The owner's play-test covered the revised
blast's look. Not separately checked: its size and loudness (the sound has not
been recorded and measured), damage
balance for Bond and guards, shotguns, explosive props, multiplayer and
raised tick rates. For the Whose Rounds rename, isolated 1920x1080 captures
(`GE_MENU=zfeedback` and `GE_WATCHPAGE=3,11,8`) in the Original and Iron
Sights fonts showed both rows clear of their values in the Options folder
and on the watch, Players inside the watch's value column, and both help
lines fitting their box; `test_ads.sh` and `settings_placement.py` pass.
