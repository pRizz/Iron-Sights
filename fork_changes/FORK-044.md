# FORK-044 — Iron Sights settings page and placement rule

**Status:** Implemented; part of the Windows build the user play-tested for FORK-043.

Upstream's settings pages held fork settings mixed in with upstream's. Every
setting this fork adds now lives on the **Iron Sights** page, in five
subsections (four until Enemies arrived with FORK-081), in both the Options
folder and the watch. The page was Gameplay's fourth page in both until
2026-12-23, when the folder's moved to the Options screen itself (below):

| Subsection | Settings |
| --- | --- |
| Aiming and Movement | Aim Mode, Dual Wield ADS (FORK-108), Knife ADS, Hip-Fire Arms (FORK-075), ADS Bullet Spread (FORK-045), Visual Weapon Kick (FORK-061), Visual ADS Kick (FORK-045), ADS Aim Assist and Debug Aim Assist Cone (FORK-109), Reload Speed (FORK-071), Leaning and Lean Tilt (FORK-073), Allow Noclip and Noclip View Distance (FORK-072), Sprint, Ludicrous Sprint, Sprint FOV (FORK-006) |
| Combat Feedback | Hit Markers, Kill Markers (FORK-106), Hit Sounds, Damage Direction, Tracer Strength (FORK-062), Shotgun Tracers and Decorative Pellets (FORK-063) |
| Enemies | Reinforcements (FORK-081), also on each mission's difficulty page; Headshots Only and Headshots Melee (FORK-083); Enemy Boxes and Enemy X-Ray (FORK-110) |
| Challenges | Ammo Capacity (FORK-099), Ammo Pickups (FORK-135), Knockback (FORK-137), Damage Cooldown (FORK-143), Indestructible Props (FORK-141); the first three moved from Aiming and Movement when the page was added (FORK-141) |
| HUD Additions | Always Crosshair Size, Projectile Arc and Arc Impact Crosshair (FORK-069), Sprint Indicator (FORK-006), Weapon Strip, Weapon Strip Style, Health Display, Objective Alerts, Mission Start Hints (desktop) |
| System | About / Build Info, Fonts (FORK-051, FORK-052), Fog (FORK-074), Crash Reporting (Windows/Linux), Debug Position (FORK-084) |

The watch's Iron Sights page also holds the Suspend Points action, which moved
there from the watch's Gameplay page. Rows left General Settings, HUD, Port
Options and Video, so those pages are back to upstream's rows plus upstream-owned
port settings. Enhanced Fonts then applied immediately, as it already did on the
watch, rather than waiting for the Video sheet's Apply Changes (the setting was
removed with FORK-021). Crash Reporting
is new on the watch. midas.ini keys, sections and defaults are unchanged.
Fork changes to upstream settings, such as Mission Timer's cheat targets,
stay on upstream's pages.

The folder uses its existing page-link rows (`SHROW_GOSHEET`): new sheet kinds
appended after Classic, titles, help lines and a `GE_MENU=zironsights` /
`zaim` / `zfeedback` / `zhud` / `zsystem` harness (`i` was already the mission
grid). The watch adds five pages before `PORTWATCH_CONTROLLER`, which moves the
Control tab's `GE_WATCHPAGE` numbers up by five; Game Options pages keep theirs.
The HUD, sight and browser crosshair-size audits now open the new pages (as
did the HD texture audit until FORK-033 was removed); the watch sight audit
uses `GE_WATCHPAGE=3,12,0,0`.

AGENTS.md now requires new fork settings to go on these pages. The ROM-free
[placement check](../scripts/port/settings_placement.py) treats every option key
missing from [the baseline key list](../scripts/port/settings_upstream_keys.txt)
(generated from `9062f9f`, the 1.0.2b baseline) as a fork setting. It fails when
a fork setting is missing from either menu's Iron Sights pages or appears on an
upstream page, or when an upstream setting appears on an Iron Sights page.
Documented ini-only or single-menu exceptions live in the script. The
pre-commit hook runs it before gallery verification, and the Windows workflow's
ROM-free test step runs it and its tests.

Since 2026-11-29 one fork row sits on upstream's pages by the owner's
decision: Reset This Page at the end of every settings page (FORK-103). It is
an action, not a setting, so this check does not see it; FORK-103's own check
keeps its sections in step with the pages.

**Sources:** [folder sheets](../src/game/front.c),
[watch pages](../port/src/port_watchpages.c) and [enum](../port/include/port_watchpages.h),
[help](../port/src/port_option_help.c), [AGENTS.md](../AGENTS.md),
[standards overrides](../standards-overrides.md), [hook](../.githooks/pre-commit),
[audits](../scripts/port/audit_sights.ps1), [HUD audit](../scripts/port/audit_hud.ps1),
[browser audit](../web/tools/crosshair-size-audit.mjs), [README](../README.md),
[settings reference](../tools/midas_ini_help.txt) and the feature guides that name
menu paths.
**Checks:** [placement tests](../scripts/port/test_settings_placement.py) cover
option parsing, a clean layout, a setting missing from one menu, a fork setting
on an upstream page, an upstream setting on an Iron Sights page, and the
repository itself; the committed pre-change layout produced 55 errors.

**One page outside Iron Sights (2026-12-23, owner decision):** the
Achievements page ([FORK-136](FORK-136.md)), built as a seventh
subsection, is opened from the row after Iron Sights in the Options
folder's own list, above the Get rows, and, on the watch, from the last
row of Gameplay. `AGENTS.md` names it as
the one fork page outside Iron Sights. The placement check is unchanged:
it goes by a table's name, and the page's tables keep theirs
(`port_sheet_rows_is_achievements`, `sIsAchievements`), so its three keys
are still held to both menus and off upstream's pages. Reset All Iron
Sights is the other subsections again ([FORK-103](FORK-103.md)); it had
taken the achievement settings with it while the page was a subsection.

**Iron Sights on the Options screen (2026-12-23, owner decision):** in the
Options folder the page is no longer Gameplay's fourth page: it is the
fourth row of the folder's own list, after Gameplay, Control and Audio
Visual (`port_options_row_kind`, `src/game/front.c`). With Graphics and
System on it, it had outgrown the name it sat under, and most of the
fork's settings were three presses deep. Gameplay keeps General Settings,
HUD and Port Options. A build with RetroAchievements has Achievements
after it, and the Get Enhanced Fonts and Get HD Textures rows still end
the list while they show: six rows at most in a release, seven with
Achievements. The list starts one row higher for each row over three, as
it did (`PORT_OPTIONS_Y0_ROWS`).

- **The watch is unchanged:** Gameplay > Iron Sights. Its face has nine
  slots, all used, and a tenth row would make it scroll. So the two menus
  reach the page differently, and texts name a setting from Iron Sights
  on (Iron Sights > System > Fog), which is true in both. 126 mentions of
  "Gameplay > Iron Sights" in the README, the notes shipped with each
  release, the guides, code comments and the inventory were rewritten that
  way ("Options > Iron Sights" where they had started from Options); 14
  stay as they were: the watch's own path (Suspend Points), the two
  messages shown during play, where the watch is the menu at hand (the
  noclip console line and the browser's slow-picture notice), and two
  statements of history. Earlier lines of `WHATS_NEW.md` are not
  rewritten.
- **Texts in the game:** the HD Textures page's licence note says Iron
  Sights > System > HD Textures. The watch's logged-out Account page and
  the log line beside it said "Options, Gameplay, Iron Sights,
  Achievements", wrong since the Achievements page moved; they say
  "Options, Achievements".
- No setting, key or `midas.ini` section changed, and the placement and
  reset checks are unchanged: they go by a table's name.

Validation of the move: hidden pictures show the folder's list in a
build without RetroAchievements (Gameplay, Control, Audio Visual, Iron
Sights, Get Enhanced Fonts, Get HD Textures: six rows, its longest) and
in the test build with it (seven rows, Achievements fifth), every row on
the page and the first clear of the heading; Gameplay with its three
pages; and the Iron Sights page as before. The placement and reset checks
and their tests pass; `test_ra_menu.sh` (its case for the watch's
logged-out Account page now expects the shorter line), `test_ra_client.sh`
and `test_ra_play.sh` pass; the stand-in server check passes. The 64-bit
gate passes on CI's three trees (404, 455 and 453 files, none failed, no
narrowing, 3 allowed unprototyped calls, 121 pointer-only types) and on
the two trees with `GE_RETROACHIEVEMENTS` and `GE_RA_STUDY` on (501 and
499, none failed). The Windows build has no warning with the
RetroAchievements switch off, on, and on with the test switch. The row
was not pressed in a run, and the browser build was not built or run for
it: its folder draws the same list from the same code.

**The owner's look (2026-12-23):** the owner had the build of this change
and of Achievements' move installed as the main game exe, said the new
Options screen looks good and asked for both to be pushed. Which rows
the owner pressed, and whether on the watch, was not said.

**On the `upstream-1.1.0` branch (FORK-148, UPS-005 Task 2, 2026-12-30):**
upstream's Rendering commit brings the option rows of all of 1.1.0. The 125
keys that adds to the baseline are listed in
[a second list](../scripts/port/settings_upstream_keys_1_1_0.txt), which
`settings_placement.py` reads as upstream's, and through it the fair-play and
pool-stress checks do too. `skip_intro` and `hdr_paper_white` are in 1.1.0's
table as well and stay the fork's (`FORK_OWNED`). At the landing the baseline
moves and the two lists become one. `settings_placement.py` also fails when
a watch page that a row opens has no table: upstream's Tweaks and Fixes had
none, so both opened empty, until its next commit but one (`01e739bd`); its
four lines were taken from there early. The checks read the source as a build
without `GE_GPU` compiles it. `sOptNoCodeYet` in `port/src/port_options.c`
greys three of upstream's settings, as N/A, whose code comes with later
commits (`difficulty_presets`, `fix_body_height`, `mp_overhead_names`); the
seven `mp_*` cheat rows that upstream drops here were kept until UPS-010.

On the `upstream-1.1.0` branch (FORK-148, UPS-007, 2026-12-31) the
Options folder's pages are in upstream's `port/src/menu_sheet.c`, which is
the file `settings_placement.py` and `test_tvos_menu_rows.py` read. No
finding is held back there any more. `skip_intro` is no longer an exception
in `FORK_OWNED`: its row is on upstream's page (FORK-121). Cheat Hints is
greyed with the other three rows of `sOptNoCodeYet` until UPS-010 brought its
code. `test_tvos_menu_rows.py` runs in CI on the branch again.

On the `upstream-1.1.0` branch (FORK-148, UPS-010, 2027-01-01) every
row of upstream's table has its code, so `sOptNoCodeYet` is gone. The seven
saved `mp_*` cheat rows are gone too: upstream's Multiplayer Cheats page,
`port/src/port_mpcheats.c`, holds its switches for the sitting only.
