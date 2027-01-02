# FORK-150 — Upstream 1.1.0 integration (baseline 9930e8cc)

**Status:** merged. Upstream's 1.1.0 release, nine commits up to
`9930e8cc922476274940f2c0f8b5c22e29961cbc`, was merged one commit at a time on the
`upstream-1.1.0` branch between 2026-12-27 and 2027-01-01, under the plan in
[FORK-148](FORK-148.md), which has each stage's measurements, decisions and
the owner's plays. This deliberately advances the comparison baseline from
`adfbbf817cda21fe5918a56cf3292f84ed93e9e4`. The fork's history is kept by a
merge, as with FORK-026 and FORK-118.

An entry that says "since upstream 1.1.0" names the stage of that plan which
changed it. Entries and records that still name the `upstream-1.1.0` branch
describe what is on `main` since the landing.

**What upstream added (upstream work, not the fork's).** Its
[changelog](../CHANGELOG.md) has the list: Co-Op, four multiplayer modes, four
teams, mirrored arenas, gyro, touchpad, lights and rumble strength, License to
Kill and Dark LTK, the Tweaks and Fixes pages, HD Font, a text save file,
dated crash logs, SDL3 in place of SDL2, its own 64-bit build, and the Vulkan
renderer. `gfx_pc.cpp`, `front.c`, `video.c` and `input_pc.c` are broken up
into smaller files.

**What this fork does differently:**

- **64 bits:** the fork's address model, converters and checks
  ([FORK-089](FORK-089.md)) stay. Upstream's own layer is in the tree and
  switched off, so that later merges meet the lines they expect.
- **Vulkan:** `GE_GPU` is off in every build, so the Renderer page shows no
  HDR row of upstream's. The fork's HDR Output
  ([FORK-082](FORK-082.md)) is unchanged.
- **Triggers:** the fork's setting is shown as Trigger Break and, while on,
  replaces upstream's Adaptive Triggers ([FORK-127](FORK-127.md)). Both start
  off.
- **Skip Intro** keeps the fork's code and has upstream's place, on Tweaks
  ([FORK-121](FORK-121.md)).
- **Fonts:** HD Font's files come first, then the fork's Fonts setting
  ([FORK-052](FORK-052.md)).
- **Achievements** pause in Co-Op and with Train Patch or Cutscene Actions
  ([FORK-136](FORK-136.md)). The fork's records and notices are for solo play
  only.
- **The damaged-save guard** (`port/src/port_save_guard.c`) is the fork's:
  a save that cannot be read is set aside and the last backup loaded.
- **The browser, macOS and Apple TV** builds run upstream's code on SDL3 with
  the fork's own sound pump, window and menu patch
  ([FORK-130](FORK-130.md), [FORK-123](FORK-123.md)).

**The release commit** (`9930e8cc`, UPS-011): the version details it gives
the Windows executable carry this fork's name and "based on Project Midas
1.1.0". Its `GE_BUILD_NAME "1.1.0"` default is not taken: this fork's builds
go by branch, build number and date. Its `readme.md` stays deleted in favour
of `README.md`. `package_release.ps1` takes its changes and is not what makes
this fork's downloads.

**Left with the landing:** SDL2, but for the development image, whose
benchmark tools build older commits with it; the second list of upstream's
settings; and SDL2's Apple TV patch.

**Settings and defaults:** upstream's, where upstream put them. Saved
settings of the published game keep their meaning but for the seven
multiplayer cheat switches, which last for one sitting now.

**Sources:** `port/win/ProjectMidas.rc`, `CMakeLists.txt`,
`scripts/port/settings_upstream_keys.txt`,
`scripts/port/settings_placement.py`, and the files each stage's plan
names (`scripts/port/upstream_1_1_0_ups_001.md` to `_011.md`).

**Validation:** [UPS-011's plan](../scripts/port/upstream_1_1_0_ups_011.md)
has the last check on every platform and the update from the published game.

**The check after the landing (2027-01-01).** The merged tree was compared
with both sides again: every file, every line either side had added since the
old baseline, and every function's and setting's number of uses. No upstream
commit is missing. Mended then: the sight's size in Co-Op
([FORK-010](FORK-010.md)), HDR Output with Player Windows
([FORK-082](FORK-082.md)), and two names left from upstream's executable
(a crash report's `addr2line` line, and the symbol file that
`package_release.ps1` copies, which is `ProjectMidas.syms`).

Known and left:

- **Landed grenades** slide as the fork's 60 Hz rule has it
  ([FORK-070](FORK-070.md)). Upstream 1.1.0 brakes them three times as hard
  (`GRENADE_SLIDE_CADENCE`), its figure for the console's 20 frames a
  second. Its constant is in `propobj.c`, unused. The owner's to decide.
- **Player Windows in Co-Op** shows every view in every window. Each
  Co-Op view is a whole frame placed by `G_SUBSCREEN_EXT`, so the rectangle
  handed to the renderer is the whole screen. The code is upstream's,
  unchanged; upstream's own game was not run. A match is right: one view a
  window.
- **Mod ROMs with more than 600 objects:** upstream's pool of 2,048 props is
  not taken ([FORK-114](FORK-114.md), [FORK-081](FORK-081.md) size it). An
  object beyond the pool is skipped with a log line.
