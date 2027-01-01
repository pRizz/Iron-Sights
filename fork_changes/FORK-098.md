# FORK-098 — Mission records: record cards, debrief note and implied-completion times

**Status:** on `main` (2026-11-28; owner approval the same day after a
play-test of the Windows build in the main `build_win/IronSights.exe`). The
play-test found the row highlight cutting through the CHEAT UNLOCKED badge,
fixed below. Numbered FORK-098 when rebased: `main` had meanwhile given
FORK-097 to the browser CI change. Linux, Steam Deck, macOS and browser
builds were not run locally.

**Inherited behaviour:** the N64 save keeps one best time per mission and
difficulty (Agent to 00 Agent), whole seconds capped at 1023, for runs without
cheats. When a harder difficulty is completed,
`fileUnlockStageInFolderAtDifficulty` (`file2.c`) writes `99999999` to every
easier difficulty, which the codec clamps to 1023. That keeps the stock unlock
and completion rules (`fileGetSaveStageCompletedForDifficulty` reads any
non-zero time), but an implied completion and a real one slower than 17:03 read
alike. FORK-083 showed that cap as `17:03+`, so completing only 00 Agent showed
`17:03+` on Agent and Secret Agent. Whichever difficulty row the cursor's height
fell in was selected across the page's whole width.

**What it does:**
- **Saved records.** `Data/Saves/missionstats.ini` (`[mission_stats]`,
  `version=1`) keeps, per folder, mission and difficulty:
  - counts per mode (`_count0` normal runs, `_count1` Headshots Only runs):
    attempts, completions, deaths and kills over every run;
  - two records, each the run behind its column's time: `_best`, any run, as
    the stock save keeps it, and `_hs`, the Headshots Only column.

  A record holds frames (hundredths), kills, shots, head/body/limb/other hits,
  the Accuracy hits, the weapon of choice (both hands, as item IDs), the
  Reinforcements level, Headshots Only, the local date (YYYYMMDD) and, since
  2026-12-05, the health and armor the run ended with (below). Fields
  are comma lists that only ever grow at the end: a missing field reads 0 and
  an extra one is ignored. Unknown or out-of-range keys are ignored.
  Erase and copy follow the folder (`file2.c`, beside FORK-083's hooks).
  Harness runs (`GE_NOINISAVE`, `GE_WINDOW`) read the file but never write it.
  The store creates `Data/Saves` if missing, since a run's counts are written
  before the save is. The file is read when the first stage finishes loading
  (`boss.c`, beside `portLateLoadStageReady`) or on first use in the front
  end, never during play.
- **Recording rule.** The stock rule (not 007, no cheats), in solo play outside
  demo playback, for a stage whose briefing page matches (not Cuba). Every stage
  exit counts an attempt: completions and scripted ends through
  `bossReturnTitleStage` (`portMissionEndLog`), and deaths and watch aborts,
  which skip it, through a hook at the start of `bossRunTitleStage` that runs
  once per exit. A completion is recorded after the stock and Headshots Only
  writes in `end_of_mission_briefing`. A record is only ever the run behind its
  column's shown time. It replaces a kept record that is not that run, or a
  slower run of the same second (the save keeps whole seconds, the record
  hundredths). A run slower than a best set before the records never becomes
  its record. 007 is not recorded, as in the stock save.
- **Implied completions.** The difficulty page's stock column, the Mission
  Timer's BEST (FORK-015) and the record card show the 1023 cap as `17:03+`
  only where a completion of that difficulty was recorded. Otherwise it reads
  `--:--`, as unplayed (`portMissionStatsShownSeconds`). Unlock and completion
  logic are untouched. Old saves: an implied cap now reads `--:--`; a real
  17:03+ completion made before this build also reads `--:--` until that
  difficulty is completed again (the owner accepted no back-fix).
- **Difficulty page targets.** Each shown time, stock or Headshots Only, is its
  own target with its own highlight box (54 units wide, the rows' height); its
  hit area is 62 wide (stock x 269 to 331, Headshots Only 331 to 393) and from
  4 above to 7 below the box. Over the two time columns on the rows that can
  hold a time (x 269 to 393, from Agent's cell top at y 174 to the last
  unlocked row's cell bottom, 00 Agent's at most, since 007 is never
  recorded), anything but a shown time picks nothing, so an empty `--:--`
  cell never starts a mission (`portMissionTimesColumnsHit`). Everywhere else
  the stock height bands pick a difficulty across the page, as before
  FORK-098: Agent catches everything above the list, the last unlocked row
  everything below it (007's band from y 275 when unlocked, which includes
  the space under 00 Agent and right of the time columns), and the margins
  pick by height. The row highlight box ends at the stock cell's hit area
  (`PORT_MISSION_TIMES_ROW_RIGHT` 269, from FORK-083's 386; a compile-time
  check holds it to the cell's edge) wherever the cursor picks the row from;
  the cheat badge's extra height stays. The first build used the stock box's
  0xF0, which cut through the **CHEAT UNLOCKED** badge under the owner's
  cursor; the owner asked for the box to reach the time cell instead.
  - History: until 2026-11-29 only a names band (x 40 to 269, from y 172 to
    33 below the last unlocked row) started a mission and pointing anywhere
    else highlighted nothing. That removed the stock page's catch-all edges:
    Agent above the list and the last row below it. At the owner's request
    the stock bands came back everywhere but over the time columns; the
    owner approved them after a play-test of the Windows build the same day.
- **Record card.** Confirming a time cell (A, Start or Z on a pad, Enter, a
  click, a browser tap) opens its record card in the difficulty list's place,
  using the debrief's labels and positions: `<DIFFICULTY> RECORD:` (the
  Headshots Only card adds the column's mark and **HEADSHOTS ONLY** in red), time
  as `MM:SS:hh` with the date, a Modifiers row when the run used Headshots Only
  (on the stock card) or Reinforcements above Original (the level's name,
  through Relentless 10x; a record from the removed More level still says
  More, FORK-081), Accuracy, Weapon of
  choice (`x 2` for a matched pair), Shot total, Kill total, and Head/Body/Limb/
  Other hits with shares. A footer at 0.8 scale gives Runs, Completed, Died and
  Kills over all runs (both modes on the stock card, Headshots Only runs on its
  card). A time with no record behind it shows the time and says it was set
  before this build kept mission records, with the counts if any. Any confirm
  off the previous tab, or B, closes the card with the page-turn sound. The
  previous tab still goes back. Opening the page closes any card.
- **Debrief note.** After a recorded run, the STATISTICS line shows, right-
  aligned to the paper: **NEW RECORD** in the emphasis red, with the time gained
  when a best stood before (`-0:12:41`, or `-0:12` against a best set before
  the records), or the time off the best in black (`+0:05 OFF BEST`). A
  Headshots Only run compares with its own column. The note takes the largest
  of 0.8, 0.7 or 0.6 scale that clears the heading and the Headshots Only badge,
  then drops the time. A run that was not recorded shows nothing.
- **Ending health and armor (2026-12-05, owner request).** A run also keeps
  the health and armor Bond ended it with. The stock game shows neither
  after a mission.
  - Recording: at the stage's end (`gatherVitals` in
    `portMissionStatsStageEnd`, before the recording rule's checks) Bond's
    `bondhealth` and `bondarmour` are read as thousandths of a full bar
    (`portMissionStatsVitalUnits`): any amount left is at least 1, a hurt
    bar at most 999, and a dead Bond's health is 0. Every solo run outside
    demo playback is read, since the debrief shows them for runs the records
    do not take (cheats, 007, an abort, a death).
  - Saved: a record's line gains two fields, health then armor, after the
    date (`PORT_MISSION_RUN_FIELDS` 13 to 15, `version` still 1). The
    Relentless levels' file (FORK-115) writes its records through the same
    codec and gains them too. A completed run's health is never 0, so 0
    marks a record written before the fields existed
    (`portMissionStatsRunHasVitals`); its armor is then unknown as well.
    Older builds ignore the extra fields.
  - Shown as percents (`portMissionStatsVitalPercent`: rounded, but only a
    full bar reads 100% and only an empty one 0%), labelled **Health:** and
    **Armor:**. The stock debrief and the record card print them in the two
    free rows under Kill total, beside Limb hits and Others
    (`portMissionRecordDebriefVitalsDraw` from `front.c`'s stock counts
    block, `vitalsRows`). With the hit map shown (FORK-048) its counts
    column fills those rows, and two more rows there ran off the page's
    foot in the first build's capture (the column's rows are 12 units
    apart from y 244 on a 330-unit page). So in that layout both go on the
    Accuracy line, right of its value
    (`portMissionRecordDebriefVitalsLine`, called by
    `portHitMapDebriefCounts`), at full size when they fit on the paper
    and at 0.8 otherwise. The line's right edge is reported with the other
    statistics rows', so the figures keep clear of it. A card whose record
    has none leaves the rows empty. The cheats that enlarge a bar still
    read a share of that bar.
  - No setting: the rows are part of the debrief and the card. No input
    is added.
  - Checks (2026-12-05): `test_mission_stats.c` covers the units and
    percents (full, empty, nearly full, nearly empty, out of range), a kept
    record taking its own run's values, the file round trip, a 13-field
    record from before reading as having none, a short one and a longer
    one. `test_mission_times.sh`, `test_hud.sh` and `test_hitmap.sh` pass at
    32 and 64 bits in the build container. The probe's new
    `vitals=<health>/<armor>` (`audit_hitmap.ps1 -Vitals`) sets Bond's bars
    just before its abort, so the values pass through the stage-end read.
    Captures at 960x720 from this worktree's Windows build: the hit-map
    debrief with `100/100` beside the Best Time and New Cheat rows (both at
    full size, ending inside the paper, the figures unchanged beside the
    counts), the same in the Iron Sights font with `62/50`, the stock
    debrief (hit map off) with `62/50` under Kill total, a record card with
    the fields (Health 62%, Armor 50%) and one without (rows empty). The
    runs' logs read `health 620, armor 500` and `health 1000, armor 0`.
    The hand gallery regenerated with 0 of 108 image cells changed and
    verifies. Standards, settings placement and reset, `whats_new.py`,
    `lp64_casts.py check` (24, all allowed) and `lp64_overlays.py check
    --no-defects` (1661 sites) pass. CI's gate leg in the x86_64
    container: `lp64_diagnostics.py gate` compiled the headless, video and
    MinGW x64 trees (388, 431 and 429 files, 0 failed), and `narrowing
    --check`, `unprototyped --check` and `lp64_pointer_types.py check`
    exit 0.
  - Not verified: a real completed mission writing the fields to the
    file in play (the audits abort, and harness runs never write the
    file), a death's debrief, and the browser, Linux and macOS builds. No
    benchmark was run: the text is drawn only on the debrief page and the
    card, never in play, and nothing is loaded.
- **Relentless levels (FORK-115, 2026-12-05).** While the Reinforcements row
  is at a Relentless level the page's times are that level's own records: a
  cell then opens the level's run and its counts, and a Relentless run's
  debrief note compares it with its level's best, always to the hundredth.
  The records and counts here are unchanged and still count runs at every
  level. The record lines' codec (`portMissionStatsRunToFields`,
  `...ParseFields`, `...WriteFields`, the harness write rule and the
  `Data/Saves` check) left `port_mission_stats.c`'s statics for
  [port_mission_stats_file.h](../port/include/port_mission_stats_file.h), so
  both files are written by one piece of code; `missionstats.ini` reads and
  writes as before. Preload, folder erase and folder copy call FORK-115's
  store from here, so `boss.c` and `file2.c` keep the hooks they had.
- **Inputs.** Every input reaches every target with the menu cursor it already
  moves (stick and keyboard steer it, the mouse places it, a browser tap is
  cursor motion plus A), so no native touch context was added. Touch closes a
  card with a tap, which is A. No prompt names a control.

**Deliberately not done (core version):** no 007 records, no per-objective
splits, damage taken (the ending health and armor above are what was left,
not what was lost and regained), alarms or kill kinds, no saved hit map, and no back-fill of old
saves' real 17:03+ completions. The debrief keeps its own stock drawing code.
The card copies its layout instead of sharing a renderer with it, because
FORK-048's hit-map layout rearranges the debrief's counts.

**Shared hooks in upstream files** (all `#ifndef TARGET_N64`):
- `boss.c`: `bossRunTitleStage` (the exit count) and the stage-ready preload.
- `file.c`: `portMissionEndLog` (the stage end) and `end_of_mission_briefing`
  (the record, after the Headshots Only write).
- `file2.c`: folder erase and copy.
- `front.c`: one call at the end of the debrief's stock counts block (the
  ending health and armor, 2026-12-05); the difficulty page's init (closes the
  card) and hit test (card
  modal, time cells and the time columns before the stock height bands); its confirm and
  B (open, close); its draw (the card's early return, the highlighted cell); and
  the debrief note after the Headshots Only badge.

**Sources:**
- [port_mission_stats.h](../port/include/port_mission_stats.h): the rules and
  pure helpers.
- [port_mission_stats.c](../port/src/port_mission_stats.c): the store and file.
- [port_mission_stats_game.c](../port/src/port_mission_stats_game.c): run
  gathering, stage end and exit, the debrief note.
- [port_mission_record_card.c](../port/src/port_mission_record_card.c) and
  [its header](../port/include/port_mission_record_card.h): the card and the note.
- [port_mission_times.c](../port/src/port_mission_times.c): shown seconds, the
  cell and time-column hit tests, the cell highlight.
- `portReinforcementsStageLevelNow` in
  [port_reinforcements_game.c](../port/src/port_reinforcements_game.c).
- The HUD BEST in [port_mission_clock.c](../port/src/port_mission_clock.c).
- Browser persistence and backups in [backup.ts](../web/src/backup.ts) and
  [persistent-files.ts](../web/src/persistent-files.ts).
- [README](../README.md) "Mission records".

`ge: mission stats:` lines on stderr log each counted run and each record.

**Checks:**
- [test_mission_stats.c](../scripts/port/test_mission_stats.c), run by
  [test_mission_times.sh](../scripts/port/test_mission_times.sh) with the real save
  codec in both Unlock All variants at 32 and 64 bits:
  - a 00 Agent completion's fill reads `--:--` on Agent and Secret Agent while
    the stock completion status still reports them complete;
  - a recorded 1100-second run reads `17:03+`;
  - kept runs: the first, a faster run of the same second, a slower run;
  - whole-second comparison against a best set before the records;
  - a Headshots Only run backing both columns;
  - counts, including a death;
  - the file round trip with unknown, malformed, short and long lines;
  - folder copy and erase;
  - the time cells, and the time columns' edges (x 269 and 393, y 174 to the
    last timed row's cell bottom, 007's row outside them, an empty cell
    inside).

  `test_mission_times.c` now expects an uncompleted cap to read `--:--`.
  [test_hud.c](../scripts/port/test_hud.c) checks the HUD BEST hides an implied
  cap and keeps a recorded one. `test_hud.sh` and `test_mission_cheats.sh`
  pass at both widths.
- `web/src/backup.test.ts` allows `Data/Saves/missionstats.ini`: 38 pass.
- CI's gate leg on the rebased tree, in the x86_64 container: `lp64_diagnostics.py
  gate` compiled the headless, video and MinGW x64 trees (365, 407 and 405
  files, 0 failed; the MinGW tree configured with the image's
  `SDL2_MINGW_ROOT`, which CI unpacks to the default path), `narrowing
  --check` (0), `unprototyped --check` (3 calls, all allowed) and
  `lp64_pointer_types.py check` (121 types) pass. The first run flagged the
  probe's `strncmp`, which the game's `string.h` does not declare; the probe
  now tests the first letter. The link leg, before the rebase: the 32-bit
  headless build links and `lp64_lto.py check` finds its 15 allowed mismatches.
- The hand gallery regenerated from the final build with 0 of 108 image
  cells changed (its source fingerprint only); `verify` passes.
- Bright Builds checks: 0 findings. Settings placement passes (no setting
  added). `lp64_casts.py check`: 24 casts, all allowed. `lp64_overlays.py
  check --no-defects`: 1634 sites, 0 defects. The Windows build links with no
  errors or warnings in the grep of its log.
- In game, at 1280x960, from isolated fixtures:
  - [audit_mission_cheats.ps1](../scripts/port/audit_mission_cheats.ps1) gained
    `-RecordLines` (records fixture lines), `-Confirm` (one A press through
    `GE_INPUTPLAY` with the cursor parked) and `-Measured` (the fixture's capped
    cells count as recorded completions). Its captures showed: the stock cell
    highlight; the implied 00 Agent cap as `--:--`; a measured `17:03+` beside
    an unplayed one; the name band's highlight from x 106; a CHEAT UNLOCKED
    row's highlight covering the whole badge and ending short of the time cell;
    the stock and Headshots Only cards; the card with no record.
  - [audit_hitmap.ps1](../scripts/port/audit_hitmap.ps1) `-Record` (the probe's
    new `record=new|<+-frames>[s]` fixture in
    [port_hitmap_probe.c](../port/src/port_hitmap_probe.c)) showed NEW RECORD with
    a delta, `+0:05 OFF BEST` beside the New Cheat notice, NEW RECORD beside
    the Headshots Only badge, and the delta form shrunk to fit beside the badge.
  - An uncheated Dam run aborted by the probe in an isolated folder (no
    `GE_WINDOW`) twice wrote `f1_m00_d0_count0=1,0,0,2` and created
    `Data/Saves`.
- **Not verified:**
  - a real completed mission's record and debrief note in play by an automated
    run (the store's path is covered by the ROM-free test; the owner approved
    the play-tested build without reporting whether a mission was completed);
  - Bond's death path in game (it shares the abort's hook);
  - a late-load audit (the file is read at the stage-ready point, outside
    play; `late_load_audit.py` times only instrumented loads).

  No render pass or per-frame work beyond the page's own text was added; the
  HUD BEST's lookup reads memory after the preload.

On the `upstream-1.1.0` branch (FORK-148, UPS-002 Task 7) the records follow
whichever save the game uses. Upstream 1.1.0's `midas.sav` keeps a best time
up to 59:59 and marks "completed, no time kept" apart, where the stock save
has one value for both, its cap of 1,023 seconds. `port_mission_stats.h`
asks `port_mission_stats.c` for the save's cap and mark
(`portMissionStatsSaveCap`, `portMissionStatsUntimedMark`), so under
`midas.sav` a time of 17:03 or more is shown as its time with no "+", a
run's seconds for comparison go up to 59:59, and a completion carried over
from the stock save with no time still reads `17:03+` where a completion
was recorded and unplayed where a harder one left it. A first timed run
over such a mark is a new best with nothing to compare it with. The
headshot records keep their own cap. `port_mission_times.c`,
`port_mission_clock.c` and `port_mission_record_card.c` print through
`portMissionStatsPrintSeconds` and `portMissionStatsIsUntimed`.
`test_mission_times.sh` has the new case (`testMidasSave`) and passes at
both widths in the container; no mission was completed in a run of the
game to see it. The text above describes `main`.

On the `upstream-1.1.0` branch (FORK-148, UPS-007, 2026-12-31) the
difficulty page's times follow its rows, four or six. A License to Kill or
Dark LTK row shows the best time upstream's save keeps for it, `--:--` in the
headshot column, and opens no record card, as 007 does not. Upstream's own
times column is not drawn beside this one. `test_mission_times.c` checks both
layouts: each row's place, which times open a card, and the settings line's
place.

On the `upstream-1.1.0` branch (FORK-148, UPS-009, 2026-12-31) Co-Op shows no
best times and opens no record card on the difficulty page, as upstream's page
does, and writes no mission record. Upstream's save does keep a Co-Op win as a
completed mission with its time and the number of players (`dam.00.coop=2`),
so a faster Co-Op time is the best time the solo page then shows. Its record
card stays shut, since the card opens only for a time this entry recorded.
