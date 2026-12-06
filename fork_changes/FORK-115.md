# FORK-115 — Reinforcement records: each Relentless level keeps its own best times

**Status:** implemented on 2026-12-05 at the owner's request and checked as listed under Validation.
The owner asked what it would take to keep best times for every Relentless
level and how the difficulty page could show them. Of three layouts sketched
(the page's two columns following the Reinforcements row; a card with every
level of one mission; a records page across missions) the owner chose the
first alone, and then said to build it with the defaults listed under
Decisions.

**Before:** the N64 save keeps one best time per mission and difficulty, the
Headshots Only records (FORK-083) one more, and the mission records (FORK-098)
the run behind each. All of them count runs at every Reinforcements level
(FORK-081), so a Relentless run showed only where it beat every Original one.
A record named the level its run was played at, but nothing was kept per
level.

**Now:**
- **The store.** `Data/Saves/reinforcementrecords.ini`
  (`[reinforcement_records]`, `version=1`) keeps, per campaign folder, mission,
  difficulty (Agent to 00 Agent) and level above Original (Relentless, 2x, 5x,
  10x; `r2` to `r5`, the setting's stored numbers):
  - two records, each the fastest run of its column at that level: `_best`,
    any run, as the stock column counts every run, and `_hs`, Headshots Only
    runs. A Headshots Only run takes both when it is the fastest;
  - counts per mode (`_count0` normal, `_count1` Headshots Only): attempts,
    completions, deaths and kills over every run started at that level.

  The lines are `missionstats.ini`'s (a run's 13 fields, a count's 4; fields
  only ever appended; unknown and out-of-range keys ignored), written by the
  same code. It is a file of its own because a build from before this change
  rewrites `missionstats.ini` from the keys it knows, which would drop new
  ones. A file with every cell of all four folders filled is about 215 KB,
  under the browser's 256 KB limit for one saved file.
- **Rules.** A level is exact: a 10x run counts for 10x alone. A record is the
  run itself, so its time is the run's frames: hundredths on the record card,
  whole seconds elsewhere, and no 1023-second cap (the page reads `99:59+`
  past what `mm:ss` holds). Only a faster run replaces it. Runs are recorded
  under the mission records' rule (solo, outside demo playback, Agent to 00
  Agent, no cheats). A record is shown only while the save also holds that
  difficulty's stock completion, as for the Headshots Only records, so a
  replaced or reset save shows no stale time. Original has no entry: the
  save's best and the Headshots Only records are unchanged and still count
  runs at every level. The retired More level (a stored 1) has none either.
- **Older records.** On every load, a mission record whose run was made at a
  Relentless level, and which is still the run behind its column's time, fills
  that level's cell if the cell holds nothing faster
  (`portReinforcementRecordsSeedIndex`). So a best already set at a level
  appears under it. Only that one run per column can be recovered; the counts
  start from this build.
- **Difficulty page.** While the Reinforcements row is at a Relentless level,
  both time columns show that level's records. Stepping the row changes the
  times at once. The columns carry no label of their own: the first build
  drew the level's name over them in red capitals (0.6 size, y 130), and the
  owner had it removed after seeing the captures (2026-12-05), since the
  Reinforcements row below the list already names the level and the times
  change with it. At Original the page draws exactly as before. A level's
  time is a target as before (FORK-098): an empty cell picks nothing.
- **Record card.** A level's time opens that level's run. Its Modifiers row
  already names the level, and its footer counts that level's runs (both
  modes on the any-run card, Headshots Only runs on that column's card). The
  card keeps the level it was opened at.
- **Debrief note.** A Relentless run is compared with its level's own column
  (the Headshots Only one for such a run), always to the hundredth.
- **Mission Timer's BEST** now shows the time the debrief compares the run
  with: at a Relentless level that level's best for the run's mode; in a
  Headshots Only run at Original the Headshots Only record, where it showed
  the stock best until now (a change to FORK-015 and FORK-083 the owner
  accepted); otherwise the stock best. A level's best is never shown with the
  cap's `+`.
- **Folders and the browser.** Erasing or copying a campaign folder erases or
  copies its level records, from the mission records' own hooks. The browser
  build persists the file and includes it in save backups.
- **Inputs.** No new target, row or prompt: the times and the row are the
  ones every input already reaches (FORK-081, FORK-098).
- **Settings.** None added. The Reinforcements help line and
  `tools/midas_ini_help.txt` say that each level keeps its own best times; the
  Mission Timer's ini help says which best it shows.

**Decisions (owner, 2026-12-05):** exact levels; Original left as the save's
any-run best, with the Headshots Only column at Original still any level; no
records for the retired More; BEST follows the debrief everywhere, Original
with Headshots Only included; a level's time past 17:03 shown in full; no label over the columns.

**Deliberately not done:** the card with every level of a mission and the
records page across missions (the two layouts the owner set aside); 007
records, as in the stock save; counts for runs made before this build.

**Upstream files:** none edited. `front.c` calls the same functions with the
same arguments: the page reads the level from the setting
(`portMissionTimesLevel`), and the card records it when opened. `boss.c`,
`file.c` and `file2.c` keep their FORK-098 hooks, which now pass the preload,
each run and the folder erase and copy on to this store.

**Main paths:**
- [port_reinforcement_records.h](../port/include/port_reinforcement_records.h)
  (the rules) and
  [port_reinforcement_records.c](../port/src/port_reinforcement_records.c) (the
  store).
- [port_mission_stats_file.h](../port/include/port_mission_stats_file.h): the
  record lines both files share, exported from
  [port_mission_stats.c](../port/src/port_mission_stats.c).
- [port_mission_stats_game.c](../port/src/port_mission_stats_game.c): each run's
  level counts, record and debrief note.
- [port_mission_times.c](../port/src/port_mission_times.c): the level's cells
  and heading. [port_mission_record_card.c](../port/src/port_mission_record_card.c):
  the level's card.
- [port_mission_clock.c](../port/src/port_mission_clock.c): `portHudMissionBest`.
- [backup.ts](../web/src/backup.ts) and
  [persistent-files.ts](../web/src/persistent-files.ts).
- [audit_mission_cheats.ps1](../scripts/port/audit_mission_cheats.ps1) gained
  `-LevelLines` (lines for the new file), `-FontStyle` and `-FontPack`.
- [README](../README.md) "Reinforcements" and "Mission Timer".

**Validation (2026-12-05):**
- `bash scripts/port/test_mission_times.sh` passes at 32 and 64 bits in the
  project container. Its new
  [test_reinforcement_records.c](../scripts/port/test_reinforcement_records.c)
  covers the level rules, the run kept for each column, the debrief
  comparison, the counts, the text (17:03 uncapped, `99:59+`, the stock
  completion gate), the page's cells at a level, the file round trip with
  unknown, short and long lines, the cells filled from older records (2x, a
  Headshots Only run, More, a record no longer behind its time) and folder
  copy and erase through the mission records' hooks.
- `bash scripts/port/test_hud.sh` passes at both widths.
  [test_hud_best.inl](../scripts/port/test_hud_best.inl) checks which best the
  Mission Timer shows in each mode and that a level's is never capped.
- `web/src/backup.test.ts`: 39 pass, with the new path allowed.
- Captures of Dam's difficulty page from the built Windows exe
  (`audit_mission_cheats.ps1` with seeded level lines, 960x540). With the
  heading, in the Original, Enhanced and Iron Sights text styles: `17:01`
  and `99:59+` fit their cells; Original draws as before; the 5x cell's
  card shows that run, `Relentless 5x reinforcements` and the level's
  counts. Captured again at 5x after the heading's removal (Original
  style): the two columns show the level's times under their icons alone,
  and the row below reads `Relentless 5x`. The 64-bit gate, benchmarks and
  late-load audit below ran with the heading; after its removal the
  harnesses, the build and the gallery were run again.
- Late loads: `late_load_audit.py --stage dam --no-pack` on the build from
  before the change and on this one, then `--compare`: the same 1,545 late
  events. The file is read with the mission records when the first stage
  finishes loading, or on first use in the front end.
- Render performance. The Mission Timer's BEST lookup is the one per-frame
  path changed; the timer is off by default, so every run forced it on
  (`--env GE_MISSIONTIMER=1`). Before is the build of `e175cb03`
  (`stock.py --ref HEAD --name before`).
  - `bench.py run --smoke`, 3 repeats, default preset, before and after:
    cradle-fight 447 and 456 fps, Game 0.39 and 0.38 ms; temple-4p 505 and
    538 fps, Game 0.69 and 0.66 ms; dam-walk 721 and 646 fps, Game 0.31 and
    0.35 ms, with run-to-run ranges of 9% and 17% (matched preset 1011 and
    865 fps, ranges 33% and 37%).
  - Dam alone again, 5 repeats, the builds in the opposite order: default
    722 and 722 fps, Game 0.31 and 0.31 ms, Render 0.68 and 0.67 ms (ranges
    4% and 8%); matched 1045 and 1051 fps, Game 0.31 and 0.31 ms, Render
    0.63 and 0.63 ms. The first pass's Dam difference was the machine.
  - One profiled run of each (matched dam-walk): `bench_profile.py`'s
    differences table names no function of this change; its largest row is
    +0.075 ms in `[KERNEL32.DLL]` out of 2.4 ms.
  - No cost beyond the runs' own range. The difficulty page's cells and
    heading are front-end drawing and were not timed.
- The 64-bit compile gate in the x86_64 container over `build/lp64/gate`,
  `gate-video` and `gate-mingw`: 385, 428 and 426 files compiled, 0 failed;
  `narrowing --check` 0 narrowings; `unprototyped --check` 3 calls, all
  allowed; `lp64_pointer_types.py check` 121 types, as pinned.
- `settings_placement.py`, `settings_reset.py`, `bright-builds-check.ts all`,
  `lp64_casts.py check` and `lp64_overlays.py check --no-defects` pass.
- `bash scripts/port/test_mission_cheats.sh`, `test_mission_hints.sh` and
  `test_harness_widths.sh` pass in the same container.
- `hand_gallery.py generate` with this checkout's exe: 0 changed image cells
  of 108, and `verify` passes. No strict-tier file changed; the manifest
  records the new hashes of the other rendering inputs.
- Not run: the Linux, macOS and browser builds, and so the browser runner's
  Render ms (the per-frame change is two record lookups on the game side,
  made only while the Mission Timer is on); a real Relentless completion
  written by a played game (harness runs never write save files), which the
  owner's play-test covers.
