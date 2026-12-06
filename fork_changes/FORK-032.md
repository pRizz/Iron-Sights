# FORK-032 — Best-time column on mission difficulty pages

**Status:** Implemented.

The selected mission's difficulty page now shows an always-visible best-time
column (headed **Best Time** until FORK-083 replaced the heading with the red
checkmark, added a Headshots Only column after it, removed the port's row
checkmarks and showed capped times as `17:03+`) beside the inherited Agent,
Secret Agent, 00 Agent and optional 007 rows.
The heading and centered times use the difficulty labels' native Zurich Bold
font, size, black ink and menu text renderer directly on the dossier paper, with
no added background panel or rule. Each label shared a column center halfway
between the red completion checkmark's right edge and the dossier paper's right
edge, giving equal space on either side, until FORK-083 put two columns there
(centres at x 300 and 362). They fit beside the existing completion
checkmarks and cheat-target badges. Only
available difficulty rows appear. This adds a fork presentation of the upstream
campaign's packed time records; the upstream briefing already displayed a best
time after choosing a difficulty, but the difficulty list had no record column.

Measured records use `MM:SS` from the selected campaign and mission. Unplayed
records and absent saves show `--:--`; the inherited 1023-second cap shows
`17:03+` (until FORK-083 it showed `--:--` too, beside the row's checkmark; since
FORK-098 only where a completion of that difficulty was recorded, so an
easier difficulty filled by a harder completion reads `--:--`, and each time
opens its record card). Custom 007 also shows `--:--` because the inherited save
does not store a measured 007 time. Unlock All never supplies a synthetic record.
The column needs no setting and does not write saves or change selection areas.
The shared native/browser port uses one focused drawing hook in `front.c`;
the original N64 path is unchanged.

**Sources:** [record lookup and column](../port/src/port_mission_times.c),
[API](../port/include/port_mission_times.h), [menu hook](../src/game/front.c),
[inherited packed save codec](../src/game/file2.c),
[release regression gate](../.github/workflows/windows-release.yml).
**Checks:** [ROM-free regressions](../scripts/port/test_mission_times.sh) pass with
runtime and compile-time Unlock All, exercising the actual save codec for all
20 missions and three standard difficulties, campaign isolation, missing saves,
zero/sentinel records, 007, invalid inputs and bounded buffers. Existing mission
cheat regressions also pass in both variants. The isolated
[menu audit](../scripts/port/audit_mission_cheats.ps1) accepts three `-BestTimes`
values in Agent/Secret Agent/00 Agent order, with 1023 meaning no measured record.
Its optional fixture fields extend `GE_MISSION_CHEAT_AUDIT` in RAM only and keep
the existing three-field fixture compatible. Captures/logs remain ignored and
copied audit executables are removed after exit. Windows captures at 960x540 and
800x600 with measured and missing records across all four rows verify the
background-free native menu text, common column center and equal spacing between
the checkmark and paper edge.

Windows compilation, the existing HUD regressions and release-workflow
`actionlint` validation pass. Four final isolated Windows captures at 960x540
and 800x600 verify measured records through 17:02, minute-boundary formatting,
mixed and entirely absent records, 007, Unlock All, cheat-badge/checkmark spacing,
and an Aztec page with only Agent unlocked. The background-free native text
supersedes the initial dark panel, gold rule and light-colored record text.
Both independent gallery passes verified all 72 views and 35 icons with zero
changed image cells; only source-fingerprint metadata was refreshed. All eight
gallery workflow tests and the standards checks pass.
