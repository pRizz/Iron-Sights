# FORK-148 — Upstream 1.1.0 merge plan

**Status:** a plan, drafted on 2026-12-27 at the owner's request after a
read-only study of upstream's 1.1.0 release, and accepted by the owner the
same day with its recommendations ("Accept as recommended"). Documentation
and repository rules only: no upstream code is merged, the comparison
baseline in [FORK_CHANGES.md](../FORK_CHANGES.md) is unchanged at
`adfbbf81`, and the plan's own status table has every milestone at "Not
started". One of the plan's nine questions had no recommendation and is
still open (below).

**Inherited behaviour:** none of 1.1.0 is in the fork. Upstream released it
on 2026-12-24 as nine commits on top of the fork's baseline, ending at
`9930e8cc922476274940f2c0f8b5c22e29961cbc`.

**Now:** [the plan](../scripts/port/upstream_1_1_0_merge_plan.md) records
what the study measured, the approaches weighed, a design, twelve milestones
(UPS-000 to UPS-011) and the owner's decisions with the alternatives not
taken. `AGENTS.md` names it among the accepted plans, and adds two rules for
sessions on other work: upstream 1.1.0 code reaches `main` only through the
`upstream-1.1.0` branch, and until that branch lands a change on `main` to
one of the ten files upstream broke up is kept small. Its main findings:

- A trial merge of `main` at `3e6c59f2` with upstream's tip, made in memory,
  conflicts in 137 files and 543 hunks; the Core commit (`9b25caee`) carries
  472 of them. Upstream broke up ten files the fork has changed heavily
  (`front.c`, `gfx_pc.cpp`, `input_pc.c`, `video.c` and others) and removed
  nearly every `TARGET_N64` path.
- Upstream's 64-bit build keeps pointers in 32-bit words and pins the
  game's memory below 2 GB. The 64-bit plan measured that a 64-bit ARM
  program on macOS cannot map memory there, so the fork's design (FORK-089)
  stays on every 64-bit build and upstream's is not taken.
- Upstream's input, video and sound code is SDL3 with no SDL2 path, and it
  supports Windows and Linux only. Every platform moves to SDL3, with
  probes on the browser, Apple TV and the Mac before any merge.
- Features both sides built (HDR, sharp text, the render thread, adaptive
  triggers, the on-screen keyboard, crash reports) are listed for the owner
  to choose between at their stages; the study did not read upstream's side
  of them.

The decisions, in short: merge in stages on a long-lived branch; keep the
fork's 64-bit design; SDL3 everywhere; ordinary work goes on on `main`;
upstream's SDL_GPU (Vulkan) renderer is built off in the first merged
release; 32-bit Windows stays a download; 64-bit and every platform are
restored after the Core commit before the next upstream commit is taken;
the benchmark tools keep their 1.0.2b stock build and gain a 1.1.0 one.

**Still open:** whether upstream's new settings (License to Kill and Dark
LTK, Cheat Hints, Skip Intro, the multiplayer Cheats page) are looked at for
pausing achievements, although the fair-play rule covers only settings the
fork adds (FORK-136). The plan asks it again before those stages.

When the merge is carried out, each stage's changes get their own entries
and the baseline advance gets one of its own, as FORK-026 and
[FORK-118](FORK-118.md) did. This entry stays the record of the plan.

**Sources:** `scripts/port/upstream_1_1_0_merge_plan.md`, `AGENTS.md`.

**Validation:** the figures come from `git diff`, `git grep` and
`git merge-tree --write-tree` between `adfbbf81`, `origin/main` and
`upstream/main` on 2026-12-26 and 2026-12-27, and from
`emcc --show-ports` in the pinned `emscripten/emsdk:6.0.13` image, which
lists an SDL3 port at 3.4.2. Nothing was built or run for it. What it did
not measure is listed in the plan under "What was measured".
`python scripts/port/fork_inventory.py` passes.
