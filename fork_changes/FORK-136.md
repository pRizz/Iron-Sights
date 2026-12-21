# FORK-136 — RetroAchievements: accepted plan (no game code yet)

**Status:** planned. The owner accepted
[the plan](../scripts/port/retro_achievements_plan.md) on 2026-12-20, after
a player asked for RetroAchievements in
[issue 19](https://github.com/pRizz/Iron-Sights/issues/19). Its first
milestone, RA-000, is this entry, the plan and its line in `AGENTS.md`:
documentation only. No game code, build option, setting or network request
exists yet, and nothing a player meets has changed, so `WHATS_NEW.md` has no
line. Each later milestone (RA-001 to RA-005) updates this entry and the
plan's status table.

**Inherited behaviour:** upstream has no achievements beyond the original
game's own unlocks (cheats earned by mission times) and no connection to
RetroAchievements. Neither had the fork.

**Now:** the plan records what RetroAchievements allows a decompilation
port, what that needs here, and the order of work.

- RetroAchievements' terms for ports, read from its docs page on
  2026-12-20: casual mode only (no hardcore unlocks, no leaderboard
  entries), the original game's existing set as it is, one unique
  User-Agent on every request, the token stored and never the password, no
  hardcoded game id or trigger logic, and reads of console RAM addresses
  answered from the port's native variables.
- The main work: the set reads N64 RAM by address, and this port has no N64
  RAM image (host globals, a 64 MB host arena, host pointers, little-endian
  data). The plan answers each read through a table of N64 addresses to
  native variables and record fields, and fails a read the table does not
  cover, so an achievement the port cannot answer shows as Unsupported and
  never unlocks by mistake.
- The owner's two decisions: achievements pause only while a cheat-like
  feature is on (No Clip, Unlock All, Enemy Boxes, Enemy X-Ray, Explosive
  Rounds, Ludicrous Sprint, a debug switch that changes play) and stay
  active with ADS, sprint, leaning, Suspend Points and the original cheat
  menu; and desktop builds (Windows x86 and x64, Linux, Steam Deck) come
  first, with the browser, macOS and Apple TV later.
- A study gate: how much of the set can be answered is unknown until the
  addresses it reads are seen, so RA-002 measures the coverage and stops for
  the owner's decision before any menu or pop-up is built.
- The work stays behind a build switch, `GE_RETROACHIEVEMENTS`, that is off
  in release packages until RA-005, because every push to `main` is a
  release that players' games install.

**Sources:** [the plan](../scripts/port/retro_achievements_plan.md);
`AGENTS.md` (the line under Repo-Local Guidance that names the plan and its
rules).

**Validation:** documentation only; no game rebuild or render. The
inventory and What's New checks and
`bun scripts/bright-builds-check.ts all` were run for the commit. Not read:
RetroAchievements' forum announcement and the set's page (a bot check
refused both), so the set's size in the plan (141 achievements) rests on a
search snippet, and the plan says so.
