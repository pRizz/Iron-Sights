# FORK-016 — Mission-selection cheat status and difficulty hints

**Status:** Implemented.

Added an always-visible summary for the highlighted mission on the solo mission
grid and for the chosen mission on the difficulty screen. It shows the timed
cheat's required difficulty and target, and distinguishes **Cheat to unlock**,
**Cheat unlocked** (earned in the selected campaign save) and **Cheat available
- Unlock All** by wording and the dossier's stock colors.

Earned bottom banners on both screens also name the unlocked cheat using its
existing localized cheat-menu label, for example **Cheat unlocked - Paintball
Mode**. Trailing line endings are omitted so the name stays on the status row.
Pending and Unlock All availability labels retain their existing wording.
The shared footer retains its difficulty/time row and earned emphasis color.
The mission-to-cheat mapping matches upstream's unlock cases in `front.c`.
The footer and difficulty-row badge print on the dossier paper as standard
game text: Zurich Bold capitals through `frontPrintText`, like **DIFFICULTY:**
and the Best Time column, with no background panel. Unlocked/available status
uses the game's dark red emphasis (`0xA00000FF`, as in the debrief's cheat
notice); pending status and requirement rows are black. This supersedes the
earlier dark translucent panels with green/blue/amber Bank Gothic HUD text, at
the owner's request. Wording is unchanged; the README's cheat hint description
was updated with it. On the mission grid, the stock film strip's dark lower edge
ends just above a light paper strip (about game y 224-240). The footer's two rows
therefore use 0.5 scale with seven-unit spacing, from `viGetY()-18`, centered
in that strip instead of touching the film edge. The difficulty page shares the
footer position, but since FORK-083 shows the footer only when the cheat's
difficulty is locked (otherwise the row badge says the same). Isolated earned
captures at 960x540 (grid and difficulty) and
800x600 (grid) were reviewed. At 960x540, 0.5 scale rounds one glyph advance in
"Paintball" slightly wide.

A required difficulty still locked by progress is identified in the summary.
The matching visible difficulty row also has a target/unlocked/available badge
and time; other rows, including 007,
receive no badge. Existing completion checkmarks and selection hit areas retain
their meaning. The hints are independent of the optional in-game mission timer.

Uses upstream's target table and the selected folder's saved earned bits. The
raw earned-bit reader now also bypasses compile-time Unlock All, matching its
existing handling of the runtime option, so convenience unlocks are not labeled
as earned. Mission access, cheat unlock requirements and campaign writes are
unchanged by these indicators.

**Sources:** [menu integration](../src/game/front.c),
[status/requirements](../port/src/port_mission_cheats.c),
[API](../port/include/port_mission_cheats.h), [earned-bit reader](../src/game/file2.c),
[save API](../src/game/file2.h), [README](../README.md).
**Checks:** The stock-text restyle passes the status tests and Windows build;
isolated earned/pending captures of the mission grid and difficulty page were
reviewed at 960x540. [ROM-free status tests](../scripts/port/test_mission_cheats.sh) exercise
the actual save-bit reader with runtime and compile-time Unlock All, earned vs
available labels, selected-folder isolation, absent saves, target difficulty/time,
locked requirements and invalid entries. Summary tests also cover representative
mission-to-name mappings, name line endings, pending/available states, invalid
missions and bounded output buffers. The isolated
[menu audit](../scripts/port/audit_mission_cheats.ps1) uses RAM-only diagnostic save
fixtures via `GE_MISSION_CHEAT_AUDIT=mission,earned,completed` and
`GE_MENU=imissions|jdifficulty`; it removes its copied executable after exit.
The diagnostic knob is listed by the console's harness command
([environment inventory](../port/src/port_console_env.h)). The status tests passed
in both override configurations, along with HUD and ADS regression tests and
Windows/Linux builds. Six Windows captures checked earned and pending mission
summaries, badges on Secret Agent and 00 Agent, an Agent target while hovering
007, blue Unlock All availability, and a locked required difficulty. Wide and
4:3 layouts were visually reviewed, including the final Egyptian grid tile.
All copied audit executables were removed after exit. The main Windows
executable was rebuilt and replaced without retaining its previous build.
Linux was compile-checked; runtime visual review ran on Windows.

The named-banner refinement passed the runtime/compile-time status regressions,
Windows and Linux builds, and six isolated Windows captures: earned Dam and
Surface on the mission grid, earned Facility and Egyptian on the difficulty
screen, plus pending and Unlock All states. The 960x540 and 800x600 captures
confirmed readable names on the status row with requirements retained below.
The required gallery regeneration verified both independent render passes;
all 72 image cells and 35 icons retained their pixels, with only the source
fingerprint updated. Gallery workflow tests passed all eight cases.
