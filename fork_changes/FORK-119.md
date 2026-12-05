# FORK-119 — Relentless bosses: boss health and armour follow the Relentless level

**Status:** implemented on 2026-12-05 at the owner's request and checked as
listed under Validation. Built in this worktree's own `build_win` and
installed in the main one for the owner, who played it the same day, said it
plays well and asked for it to be committed and pushed; which missions and
multiples were played was not recorded. No boss fight was played through in
an automated run.

**Setting removed the same day.** The first version (commit `87b88531`) had
its own row, **Relentless Bosses** (`[display] relentless_bosses`, default 1,
on), under Gameplay > Iron Sights > Enemies in both menus, and CI tagged a
build from it (`build-528.1-87b8853179ba`), so that build shows the row. The
owner then asked for the row to go and for the bosses to follow the
Relentless level always. The row, its key, its help, its reset entry and its
`all`-profile line were removed. A `relentless_bosses` line left in a
`midas.ini` is no longer read: the game log names it once at start (`ge:
midas.ini: unknown control "relentless_bosses"`) and the game carries on.
Behaviour is what the first version did with the row on, its default; a
player who had turned it off gets the tougher bosses again at 2x, 5x and 10x.
The day's `WHATS_NEW.md` line was reworded, not joined by a second.

**How it was decided.** The owner asked about several copies of each boss in
the Relentless levels (FORK-081). Every named character in the 20 mission
setups was read (`assets/obseg/setup`: the placed guards whose body is not a
soldier's, each `chr_try_spawning_at_pad` of such a body, and the AI lists that
name them). Copies suited Jaws, Xenia and Baron Samedi only, and needed spawn
spots, slots, copied weapons and an "every copy is dead" rule. The owner chose
instead to multiply the bosses' health and armour, tied to the Relentless
level, then added Trevelyan on Cradle with only his last fight made longer and
left Silo's Ourumov out. Copies were not built.

**Before:** a boss's script gives it its health and armour with two commands
(`guard_set_health_total`, `guard_set_armour`; `AI_SetMyHealthTotal` and
`AI_SetMyArmour` in `src/game/chrai.c`), in tenths: an ordinary guard has 4
health. Only 007 mode's enemy health slider changes them
(`get_007_health_mod`, inside `chrSetMaxDamage` and `chrAddHealth`).
Reinforcements left every named character alone, so at Relentless 10x a
mission with 80 more guards alive ended on the same boss.

**Now:** four bosses get the Reinforcements level's own multiple of their
script's health and armour: 2 at Relentless 2x, 5 at 5x, 10 at 10x
(`[display] reinforcements` 3, 4, 5). It is part of those levels and has no
setting of its own. Relentless itself (1x), Original, demo playback and
multiplayer leave them as Rare made them.

| Mission | Boss | Script health + armour | 2x | 5x | 10x |
| --- | --- | --- | --- | --- | --- |
| Aztec | Jaws | 50 + 50 | 200 | 500 | 1,000 |
| Jungle | Xenia | 10 + 40 | 100 | 250 | 500 |
| Egyptian | Baron Samedi, first fight | 20 + 20 | 80 | 200 | 400 |
| Egyptian | Baron Samedi, second | 50 + 100 | 300 | 750 | 1,500 |
| Egyptian | Baron Samedi, third | 50 + 300 | 700 | 1,750 | 3,500 |
| Cradle | Trevelyan | 17 + 2 | 38 | 95 | 190 |

- **Which characters.** A boss is a body in its own mission
  (`portBossToughnessIsBoss`, `port/include/port_boss_toughness.h`): Jaws in
  Aztec, Xenia in Jungle, Baron Samedi in Egyptian, Trevelyan (Janus) in
  Cradle. The Samedi of Egyptian's ending and the stand-in Trevelyan of
  Cradle's ending run lists that set no health, so nothing reaches them.
- **Left out, with the reason.** Train (Ourumov, Trevelyan, Xenia) is a hostage
  standoff run on objective bits, and Trevelyan and Xenia flee. Caverns'
  Trevelyan is invincible and flees; Control's stands behind glass with 500
  armour and locks the doors. Silo's Ourumov (20 health, 30 armour) cannot be
  killed in ordinary play: his list sends him off, invincible, when Bond comes
  within 50 units, after 30 seconds, or when his health is under 20 (his armour
  gone), and only in the last case does he first drop what he carries; more
  armour would only make that drop harder to earn inside the 30 seconds.
  Facility's Ourumov and Statue's Trevelyan are spawned by scripts that were
  not read. Boris, Natalya, Valentin and Mishkin are not fights.
- **Trevelyan's chase.** His lists make him invincible after the first hit that
  hurts him at each stop, until his next stop, and at the start of each run
  compare his health with a fixed 9 (`if_chr_health_greater_than(0xfd, 0x5a)`
  in Cradle's list `0x0411`): above it the chase goes on, at 9 or less he goes
  down to the platform, where the invincibility is off. With his health
  multiplied and that 9 left alone, the chase would take 29, 86 and 181 damage
  at about one hit a stop (10 as Rare made it) and the last fight still 9. So
  a boss's health comparisons (`AI_IFChrHealthLessThan`,
  `AI_IFChrHealthGreaterThan`) are made against the script's figure plus all
  the health and armour the boss was given on top of its script's
  (`portBossToughnessHealthLine`): the chase takes the script's 10 damage at
  every multiple and the last fight has the rest, 28, 85 and 180. No list of
  the other three missions compares a character's health, and neither do the
  global lists (`src/game/chraidata.c`).
- **007 mode.** The slider multiplies after this, as it does for every guard,
  so the two multiply together; the added amounts are kept in the slider's
  units for the comparison.
- **What a larger figure does.** Armour is health below zero
  (`chr->damage < 0`), so a hit that outlasts the armour carries into health.
  A boss does not stagger while armour remains, and an explosion kills
  outright once armour is gone (`chrlvExplosionDamage`), so both amounts are
  multiplied alike to keep each boss's own balance. The Golden Gun does 100 a
  shot (200 to the chest, 400 to the head, before the difficulty's own
  scaling): Samedi's third fight is one headshot as Rare made it, five at 5x
  and nine at 10x.
- **Read at stage load.** The multiple is latched with the Reinforcements level
  (`portBossToughnessBeginStage`, called from `portReinforcementsBeginStage`),
  so the second and third Samedi, spawned mid-mission, match the first.
- **Menus.** No row. The Reinforcements row's help line and its
  `tools/midas_ini_help.txt` block say that 2x to 10x also toughen bosses;
  the README's Relentless 2x, 5x and 10x bullet names the four.

**Not done.**
- Records: a Relentless level's best time (FORK-098, FORK-115) set before
  this entry was set against Rare's bosses, and one set on 2026-12-05 with
  the removed row off likewise. Such a time on these four missions at 2x, 5x
  or 10x stands against runs that now face the tougher boss; no record was
  cleared or marked.
- Ammunition: a tougher boss drops nothing more. Whether Aztec and Egyptian
  hold enough to finish at 5x and 10x was not measured.
- No boss was fought in an automated run: the runs below show the amounts
  each boss is given at mission start, and Trevelyan's comparison only in the
  unit test.

**Hooks in upstream-owned files.** `src/game/chrai.c`: one line in each of
`AI_SetMyHealthTotal`, `AI_SetMyArmour`, `AI_IFChrHealthLessThan` and
`AI_IFChrHealthGreaterThan`, under `#ifndef TARGET_N64`, each a call that
returns its argument for every character but a multiplied boss. A later
upstream change to those four commands needs the hooks kept after the amount
is read and before it is used. `src/game/front.c` has no hook for this entry
since the row was removed.

**Source:** `port/include/port_boss_toughness.h` (rules),
`port/src/port_boss_toughness.c` (the per-slot amounts and the hooks' bodies;
`GE_REINFORCEMENTS_LOG=1` prints the stage's multiple, each amount a boss is
given and each boss's first health comparison),
`port/src/port_reinforcements_game.c` (stage load and freed slots),
`src/game/chrai.c`, `port/src/port_option_help.c` (the Reinforcements row's
help), `tools/midas_ini_help.txt`, `README.md`, `WHATS_NEW.md`. The removed
row's lines in `port/src/port_reinforcements.c`, `port/src/port_options.c`,
`port/src/port_settings_reset.c`, `port/src/port_watchpages.c`,
`src/game/front.c` and `scripts/port/lp64_equiv_profile.py` are gone: those
six files are as they were before this entry.

**Validation:**
- *Unit test.* `bash scripts/port/test_ads.sh` in the `goldeneye` image, 32 and
  64 bits, PASS after the row's removal (`testRelentlessBosses` in
  `scripts/port/test_reinforcements.c`: that no option, getter or setter
  answers to `relentless_bosses`, the multiple of each stored level and in
  demo playback and multiplayer, the four bosses and the nine characters left
  out, the amounts at each multiple, and Trevelyan's line: 28, 85 and 180,
  with the chase 10 at every level).
- *Mission starts, first version.* Isolated copies of this worktree's 32-bit
  Windows executable, 600 frames each from `GE_STAGE` with
  `GE_REINFORCEMENTS_LOG=1`, a windowed `midas.ini` and a silent audio driver,
  every run ending at its frame limit with exit status 0. The log gave: Aztec
  at 10x, 5x and 2x, Jaws (chr 42) armour 50 to 500, 250, 100 and health the
  same; Aztec at Relentless, at Original, and at 10x with the row off, no
  boss line; Jungle at 10x, Xenia armour 40 to 400 and health 10 to 100;
  Egyptian at 10x, the first Samedi (chr 20) 20 to 200 for both; Cradle at
  10x and 2x, Trevelyan armour 2 to 20 and 4, health 17 to 170 and 34; Train,
  Silo and Caverns at 10x, the multiple announced and no character changed.
  The second and third Samedi were not reached.
- *Mission starts, after the removal.* The same runs on the rebuilt
  executable, each folder's `midas.ini` still holding a `relentless_bosses`
  line (0 in one Aztec run, 1 in the rest), every run ending at its frame
  limit with exit status 0 and logging the unknown-control line. Aztec at
  10x, and at 10x with `relentless_bosses=0`: Jaws 50 to 500 for both
  amounts, so the old line changes nothing; Aztec at Relentless and at
  Original: no boss line; Jungle at 10x: Xenia armour 40 to 400, health 10 to
  100; Cradle at 2x: Trevelyan armour 2 to 4, health 17 to 34. Egyptian,
  Train, Silo, Caverns and the 5x level were not run again.
- *Trevelyan's comparison was not reached in a run.* Five Cradle runs of 3,000
  and 4,800 frames started Bond 46, 75 and 150 units from Trevelyan's first
  stop (`GE_SPAWNXYZ`, pad 144) without input; his run list never started, so
  the comparison's log line never printed. Its arithmetic is in the unit test
  alone.
- *Checks, after the removal.* `settings_placement.py` and
  `settings_reset.py` pass; `test_lp64_equiv_cases.py` passes (the `all`
  profile no longer holds the key); `whats_new.py check` passes;
  `lp64_casts.py check` (24 casts, all allowed) and `lp64_overlays.py check
  --no-defects` (1,661 sites, all reviewed) pass; `bun
  scripts/bright-builds-check.ts all` reports no findings. The 64-bit gate
  in the `goldeneye` image, run for the first version and again after the
  removal, compiled every file of the headless, video and MinGW x64 trees
  (388, 431 and 429 files, none failed) both times, with `narrowing --check`
  (none), `unprototyped --check` (3 calls, all allowed) and
  `lp64_pointer_types.py check` (121 types, as pinned) passing.
- *Not run.* No render benchmark, profile or late-load audit: nothing drawn,
  loaded or computed each frame changed (the hooks run in four script
  commands). Linux, Steam Deck, macOS and browser builds were not built.
- *Review gallery.* Regenerated with this worktree's executable for the
  first version and again after the removal, since `src/game/front.c` and
  `src/game/chrai.c` are among its deferred inputs: 0 of 108 image cells
  changed each time, the manifest's source fingerprint updated.
