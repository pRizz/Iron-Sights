# FORK-048 — Debrief hit map

**Status:** Implemented and captured in the Windows build (scripted hits on
Archives and Frigate). The owner play-tested the Windows build and approved it
(2026-11-05); the browser target was not built or tested with it. The closer
look's PARTS tab (2026-11-08) is built and captured in the Windows build with
scripted hits on Dam; it has not been play-tested yet. The closer look's gun
filter (2026-11-14) is built and captured with scripted hits in the Windows
build; the owner play-tested it, asked for more padding in the list, and
approved the padded version (2026-11-14). The browser target was not built or
tested with it. The FIGURES tally's odd counts (2026-12-05: hat and gun hits,
and kills by explosion, melee, thrown knife, the tank and others) are built
and captured in the Windows build, with the probe's fixture and with the
game's own `chrlvExplosionDamage` killing guards; a real grenade or mine, a
melee or thrown-knife kill, a tank run-over and a guard shooting a guard have
not been played, and the owner has not play-tested it. The browser target was
not built or tested with it.

Adds default-on **Gameplay > Iron Sights > Combat Feedback > Debrief Hit Map**
(`[display] debrief_hit_map=1`) to the Options folder and the watch. Upstream's
solo debrief (`constructor_menu0D_missioncomplete`) only counts head, body,
limb and other hits. The fork now also records where each of the player's
bullets struck a character and draws front and back body figures with a dot per
hit. The owner chose a 2D front/back view, dots coloured by outcome, the figures
on the statistics page plus a closer look, solo only, and a tally for hits with
no position (2026-11-05).

**Recording.** `chrHandleBulletHit` (`chr.c`) reports each player bullet before
its damage. The bullet's view-space ray is moved into the frame of the hit
box's joint (the node matrix rows, divided by their squared length, as
`modelTestRayIntersectsTransformedBBox` does), and a slab test finds where it
entered the box. The hit stores the box and the entry point as fractions across
the box's local x and y. A box keeps that frame in every animation pose, so the
point lands on the same spot of the reference figure. A hit is a back hit when
it entered the box's rear half (local -z); characters face +z, as the feet and
head boxes show. Hits on gun and hat boxes (upstream's "Others") are not
placed. The fork's damage hook in `chraction.c`, which also raises hit markers,
marks a hit as the kill shot when its damage takes the character from below to
at least `maxdamage`. The same hook stores each hit's damage, in thousandths
of the victim's full health (`maxdamage`): all of it, and for a kill shot the
part past the health left (`portHitMapDamageUnits`; each clamps at 65535). A
hit that does no damage, such as one on a character already dying, records
0. Only solo play records (`getPlayerCount() == 1`). Up to
1024 hits are kept per mission; `init_player_BONDdata_stats`
(`initBondDATA.c`) clears them where upstream clears the shot counters.

**Figure.** The first character hit in a mission supplies the figure: its body
model's hit boxes, at joint positions summed from the group origins. GE's
unanimated skeleton is a starfish, with every limb bone running out sideways
along its local x. `portHitMapPose` therefore swings each leg chain straight
down about its thigh joint and each arm chain 65 degrees below horizontal about
its shoulder; the torso, pelvis and head keep their place. Other characters'
hits map onto the figure by part and box order.

Each part is drawn as the oval inscribed in its box: a heat-tinted wireframe in
dossier ink. An opaque oval in the paper's average colour (sampled 202,194,156),
grown by the stroke width, backs each part first, so the red CLASSIFIED stamp
does not show through the translucent shading. Parts are filled crimson
(`#c81e23`) at 6% opacity plus up to 79% more by their share of the busiest
part's hits (front and back share one scale), then outlined in ink. The owner
chose this deeper, stronger ramp for contrast over the first version's
`#e24b4a` at up to 61% (2026-11-05). Hits are ink dots on a paper-coloured
rim; head hits are gold, ringed with one pixel of ink so they read on the
paper (owner's request, 2026-11-05). A kill shot's rim is red, edged with a one-pixel paper
ring (the overlay's thinnest stroke) so it stands apart from crimson parts,
and kill shots are drawn after the other dots so none cover them. A hit's
fractions across its box are taken onto
the oval with the elliptical grid mapping, so a side hit lands on the rim and a
corner hit just inside it, never off the part. Dot size and stroke width grow
with the figure. Hits in a box's back half go on the back figure, which is
mirrored so the character's left is on the screen's left, as seen from behind.
The owner chose this style from mock-ups (2026-11-05). It replaces the first
version's solid slate rounded boxes with white dots.

**Debrief.** With the map shown, the debrief rearranges its hit counts:
`portHitMapDebriefCounts` prints Shot total and Kill total with Head hits,
Body hits, Limb hits and Others stacked under them, at 80% size. The values sit
just past the widest label, so all six rows fit above the page's foot. Upstream
prints the last four in a column beside the totals, and still does when the map
is off. The column has no room for more rows, so the run's ending Health and
Armor (FORK-098, 2026-12-05), which the stock page prints under Kill total,
share the Accuracy line in this layout; `portHitMapDebriefCounts` draws them
and adds their right edge to the statistics rows'. The overview sits in the
lower-right corner on the page's foot, with a
**HIT MAP** caption under the two figures, as close to the text as its shape
allows. `front.c` reports the right edges of the rows near it: the Time value,
New Cheat notice, Target and Best Time values, Accuracy value and weapon of
choice. The page is split into bands: the statistics rows, the weapon row and
the counts column. Each part's oval, and the caption, must keep clear of the
text in any band it overlaps. Placement prefers figures right beside the
counts column, as tall as fit there; on a typical debrief that keeps the
figures' shoulders under the weapon row, so they stand about as tall as the
counts. If nothing fits there, the tallest figures that fit anywhere are used,
as far left as they can go. The owner asked for the counts under the totals, the
map snug in the lower-right quarter and less space between it and the counts
(2026-11-05). This replaces three earlier layouts. The first kept the stock
counts and fitted the figures right of the statistics above them. The second
also hid the folder's crest (showing the `SW_BLANK` sheet instead of
`SW_PAPER`) and raised the figures beside the stage name; the crest is back now
that the map has left its corner. The third placed the tallest figures that fit
flush against the tabs, which left a wide gap after the counts. The whole bottom
area opens a closer look in the statistics' place: the counts strip across the
page, plus the map's column where it rises above that strip. The closer look
hides the folder's CLASSIFIED stamp (`SW_CLASSIFIED`), which ran across the
figures. It shows larger **FRONT** and **BACK** figures, a legend (hit, head,
kill shot and the hits-per-part shading), a tally and **CLOSE**. Each dot
entry gives its count, as **Hit: N**, **Head: N** and **Kill shot: N**: Hit
and Head count the ink and gold dots, which add up to Hits shown, and kill
shots are counted within them (owner's request, 2026-11-05). The tally
reads **Hits shown: N**, the dots on the figures. Only when the debrief counts
more head, body and limb hits than that, a second line reads **Not recorded:
M**, the difference. Fists, the knife and thrown knives never reach those
counts (their weapons lack `WEAPONSTATBITFLAG_PLAYER_STAT_HIT`, so
`inc_curplayer_hitcount_with_weapon` skips them; checked at runtime), so the
difference is bullet hits the map could not record: past its 1024 cap, or a hit
box it could not find. The owner asked for wording a first-time viewer
understands (2026-11-05). It replaces **Placed** and **Not placed**, whose
description wrongly blamed melee and thrown knives. A Melee/thrown line was
tried and dropped once those weapons proved never to count. A mission whose
hits were all unrecorded, or with the setting off, shows the stock page.
Explosions never count as hits upstream, so they put no dot on the figures;
their kills are in the tally's odd counts below.

**Odd counts.** Under Hits shown, the FIGURES tally lists counts that have no
place on the figures, each on its own line and only when it is not 0 (the
owner asked for text lines over icons, for the tank's run-overs and the other
odd kills as well, and for no line at 0, 2026-12-05): **Not recorded**, as
before; **Hat hits** and **Gun hits**, the shown guns' counters that PARTS
also prints; and, with All guns shown, the kills in Kill total that no kill
shot dot stands for: **Explosion kills**, **Melee kills** (fists and the
knife's slash), **Thrown knife kills**, **Run-over kills** (under the tank
Bond drives) and **Kills by others** (a death Bond's hit did not bring: a
guard shot by a guard, or a script's hit). These kills carry no gun the
filter lists, so a picked gun shows only its own hat and gun hits. PARTS is
unchanged and still prints its Gun hits and Hat hits at 0.

Upstream adds to Kill total in two places, whoever dealt the blow:
`triggered_on_shot_hit`, where a hit's death starts, and
`chrlvExplosionDamage`. The fork counts each of those deaths by kind there
(`portHitMapDeath`, `portHitMapBlastDeath`, solo only), so the kinds and the
player's gun kills add up to Kill total. A hit's death is the player's when
one of the player's hits took that character past its health:
`portHitMapDamage`, which the fork's damage hook already calls for every
damaging player hit (fists and knives included), notes the character
(`PortHitMapLethal`, the last 16), because the death can start ticks later,
after a hit reaction, where upstream no longer knows whose hit it was. The
item then gives the kind (`portHitMapDeathKind`): fists and the knife are
melee, the throwing knife thrown, anything else the player's gun, which the
kill shot dots show and the tally leaves out. An unnoted death is Kills by
others. `chrlvExplosionDamage` is called by a blast (`explosion.c`), by a
rocket's direct hit (`propobj.c`) and by the tank's crush (`bondview2.c`).
`explosion.c` flags its call (`portHitMapBlast`), and a death outside a blast
while `isBondInTank()` is the tank's (`portHitMapBlastKind`); every other one
is an explosion's, so a tank shell's blast is an explosion kill. This reads
the tank's state rather than hooking `bondview2.c`, a strict-tier gallery
input. A direct rocket hit while driving the tank would count as a run-over;
Bond holds no launcher in the tank. Explosion kills count every blast, as
Kill total does: a guard's grenade, a barrel another blast set off.

Up to six tally lines keep the legend where it was. A longer tally (nine
lines at most) starts 14 rows higher, under a legend drawn closer together,
with its lines 9 to 12 rows apart, so the last starts by row 312, above the
page's foot (`portHitMapLegendRows`). A line that would pass the page's edge
is drawn narrower (`port_hitmap_tally.c`); with one-digit counts only
**Thrown knife kills** is.
The lines are drawn only on the debrief's closer look and the play-time cost
is one counter per death, so no render benchmark was run for them.

**Parts view.** The closer look has **FIGURES** and **PARTS** tabs between its
title and CLOSE; it opens on FIGURES, the shown tab is underlined, and the
debrief's init returns it to FIGURES. PARTS replaces the figures, legend and
tally with a table of Head, Chest, Pelvis, Upper arms, Forearms, Hands,
Thighs, Shins and Feet: left and right sides are counted together, and GE's
"shoulder" box is the upper arm, "arm" the forearm and "leg" the shin. Each
row gives hits, kill shots, and bars with percentages for its share of the hits
and of the damage, both bars on one scale (full at the largest share on the
page). Beside the table: Hits shown, Not recorded (only when non-zero, as on
FIGURES), Kill shots, Hits per kill, Damage dealt, Overkill, Gun hits and Hat
hits, with notes that 100 damage is one full health bar and that gun and hat
hits do no damage. Damage dealt is the recorded damage in hundredths of a full
health; Overkill is the share of it kill shots spent past the health left. The
rows count only the map's recorded hits, so they add up to Hits shown. Gun and
hat hits are never placed on the figures, so they come from the debrief's own
counters (`SHOT_REGISTER_GUN`/`HAT`), which upstream adds together as Others.
GE has no neck or abdomen hit box, so the table has neither; the owner
preferred the game's real parts to splits invented inside a box. The owner
chose the separate PARTS view, combined sides, the gun and hat rows and the
damage shares from mock-ups (2026-11-08) over a table squeezed beside the
figures.

**Gun filter.** A row under the closer look's title and tabs reads **GUN:**,
a drop-down box and, at its right, **Shots fired: N** and **Accuracy: N%** for
the guns shown. The box opens a list of **All guns** and each gun the player
fired or hit with, by its weapon-of-choice name, most hits first (ties: more
shots, then item order), each with its hits on characters in brackets and its
accuracy at the right, e.g. **KF7 Soviet (86) 40%**. Picking a gun filters
both views: FIGURES draws only its dots, shades the parts by its hits alone
(its busiest part is full strength) and counts only its dots in the legend and
Hits shown; PARTS counts only its hits, kill shots and damage. Not recorded,
Gun hits and Hat hits then come from that gun's counters. The overview on the
statistics page always shows every gun. The debrief's init returns the filter
to All guns with the list shut; closing and reopening the closer look keeps
it, as it keeps the tab. The list is drawn like the Options sheet's drop-down
(opaque paper with a dark edge, the shown entry on a light band, the entry
under the cursor in white on a dark band) without its CRT animation. Lines are
14 pixels tall with the text 3 below
their top and 6 in from each side, so brackets and descenders clear the
highlight bands (the owner asked for more padding after play-testing the first
11-pixel lines, 2026-11-14); the box matches. A list longer than the 10 lines
that fit above the page's foot shows 9 entries and a **More guns (page n of
m)** line that turns the page, wrapping to the first.
The owner chose the drop-down over chips, hit counts in brackets, sorting by
hits and per-gun accuracy from mock-ups (2026-11-14); the accuracy sits on the
row rather than in the tally, so both views show it without crowding PARTS'
summary column.

The bracketed hits, shots and accuracy come from the debrief's own counters
kept per gun: `inc_curplayer_hitcount_with_weapon` (`gunfire.c`) already
receives the weapon but upstream only adds to shared totals, so the fork's
hook copies each counted bump into a per-gun tally (`portHitMapShotRegister`,
solo only, inside the same `WEAPONSTATBITFLAG_PLAYER_STAT_HIT` gate). The
brackets count head, body, limb, gun and hat hits, so All guns matches the
debrief's head, body, limb and Others total. Accuracy is the shots that hit
anything the debrief counts (a character or a destructible object, as the
debrief's own Accuracy counts) over shots fired, rounded to the nearest
percent; a gun with no shots shows `-`. A shot's hits are resolved straight
after it is counted (`chraiDefaultWeaponFireHandler` calls `chrHandleBulletHit`
and `objHit` before returning), so a hit scores the latest shot when that shot
was the same gun's and has not scored yet. A shotgun's five pellets therefore
score one shot, and a bullet through a guard into a crate scores once. The
debrief's own Accuracy divides every hit, pellets included, by shots fired, so
it can pass 100% with a shotgun; the closer look's All guns accuracy never
does and is lower than the debrief's whenever a shot hit more than once. Each
recorded hit also keeps its gun (`PortHitMapHit.weapon`) for the figures and
PARTS.

The row and list are pointed at with the menu cursor and confirmed, like the
tabs: mouse click, gamepad A/Start/Z, the keyboard's bound confirm, or a touch
tap. While the list is open it takes every press: a confirm on an entry picks
it, on the More line turns the page, and anywhere else (or B, a right-click)
shuts the list without closing the closer look; the tabs and CLOSE lose their
hover highlight meanwhile. No input is left unsupported.

**Input.** Every input points at the bottom area with the menu cursor and
confirms there, as it does for the tabs: mouse click, gamepad A/Start/Z, the
keyboard's bound confirm, or a touch tap. While the closer look is open, a
confirm anywhere off the tabs, B or a right-click (the frontend's mouse B)
closes it, so a tap off the tabs closes it on touch. The NEXT and PREVIOUS tabs
keep working on both views. A confirm on FIGURES or PARTS switches the closer
look's view instead of closing it, with the same pointing as CLOSE (mouse
click, gamepad A/Start/Z, keyboard confirm, touch tap). The bottom area, CLOSE
and the view tabs use the tabs' hover highlight; the bottom area's is L-shaped,
covering the strip and the map's column. No input is left unsupported.

**Rendering.** The HUD vector overlay (`gfx_ge_vector_overlay`) gains shape 7,
an ellipse turned by an angle, filled or outlined at a given width, with
feathered edges; `portHudEllipse` exposes it. The screen angle comes from the
stored pose angle, because the game's `atan2f` is built on a 16-bit `acosf`
table and visibly skewed near-vertical limbs. The first version's shape 7 was a
filled rounded box (`portHudBox`); the ellipse replaced it.

**Upstream hooks:** one call each in `chrHandleBulletHit` (`chr.c`),
`init_player_BONDdata_stats` (`initBondDATA.c`),
`inc_curplayer_hitcount_with_weapon` (`gunfire.c`, the gun filter's tally),
the existing fork block of
`handles_shot_actors` (`chraction.c`), after the Kill total bump in
`triggered_on_shot_hit` and in `chrlvExplosionDamage` (`chraction.c`, the odd
counts), two lines in FORK-078's block around `explosion.c`'s
`chrlvExplosionDamage` call (`portHitMapBlast`), and the debrief's init, interface and
constructor (`front.c`), all under `#ifndef TARGET_N64`. The constructor also
reports seven value rows through `PORT_HITMAP_TEXT`, which is empty on N64. Its
stock hit-count block is wrapped in braces as the `else` of a
`portHitMapDebriefDrawn()` branch that calls `portHitMapDebriefCounts`. The
interface shows `SW_CLASSIFIED` only while the closer look is closed. The
closer look returns before the statistics.

**Audit:** `scripts/port/audit_hitmap.ps1` runs an isolated copy on a solo stage
with invulnerability.
`GE_HITMAP_PROBE=<hits>[,zoom][,parts][,live][,best=<s>][,cheat][,cap=<n>][,guns][,gun=<n>][,list][,odd=<counts>]`
fires bullets
through the game's own `chrTestHit` and `chrHandleBulletHit` at random points
inside on-screen characters' body boxes, at the point where Bond's own shots
resolve (after `chraiCheckUseHeldItems`, `lv.c`). It then aborts as the watch
does, moves from the status page to the debrief (`front.c` harness), opens the
closer look if asked (`-Parts` on its PARTS tab), captures a frame and exits.
`-Cursor x,y` parks the menu
cursor; `-Off` turns the setting off. `-Difficulty`, `-Best` (a RAM-only best
time) and `-Cheat` (the New Cheat notice) bring up the debrief's longest rows.
`-Cap n` records at most n hits (`portHitMapLimitSet`, harness only), so the
rest show as Not recorded without needing 1024 targets. `-Guns` fires with the
KF7, silenced PP7, D5K and Cougar Magnum (half, 30%, 15% and 5% of the hits),
the first three also firing extra shots that miss, so the gun filter lists
four guns with different accuracies; `-Gun n` picks the list's nth entry (0 is
All guns) and `-List` opens it for the capture. `-Vitals 62/50` (the probe's
`vitals=<health>/<armor>`, 2026-12-05) sets Bond's health and armor, in
percent of a full bar, just before the abort, for the debrief's Health and
Armor (FORK-098). `-Odd 3/5/4/2/1/3/2` (the probe's
`odd=<hat>/<gun>/<explosion>/<melee>/<thrown>/<run-over>/<others>`,
2026-12-05) adds that many hat and gun hits through the game's own counter
and that many deaths of each kind, which the probe's bullets cannot bring
about. `GE_HITMAP_LOG=1`
prints the figure boxes,
each hit, its damage and kill, each counted death with its kind
(`ge: hitmap death chr=<n> kind=<k>`), and the game's own front test (the melee bearing from
`get_distance_actor_to_position`). Captures stay in the ignored
`build_win/hitmap-audit-*` directories.

The odd counts were checked on Dam at 960x720 (2026-12-05). `-Zoom -Cap 40
-Odd 3/5/4/2/1/3/2` drew all nine tally lines in the closer layout, the last
above the foot; `-Zoom -Odd 3/0/4/0/0/2/0` drew five lines in the unchanged
layout, with no line for the counts at 0; `-Zoom` alone drew Hits shown only,
as before; `-Zoom -Guns -Gun 1 -Odd 3/5/4/2/1/3/2` (the KF7) drew its hat and
gun hits and no kills; `-Parts` was unchanged. In every run each kill shot
logged one death of the gun kind, and with `-Cap 40` a kill past the cap
still did. With `GE_DEAD_BODIES_KILL=90` (FORK-114's audit, which calls
`chrlvExplosionDamage` on the nearest guard) beside `-Zoom -Hits 60`, the log
counted 34 explosion deaths and 2 gun deaths and the closer look read
**Explosion kills: 34** and **Kill shot: 2**. `test_hitmap.sh` covers the
kinds, the note of lethal hits and the legend's rows at 32 and 64 bits.

**Sources:** [header](../port/include/port_hitmap.h), [core](../port/src/port_hitmap.c),
[recorder](../port/src/port_hitmap_game.c), [debrief](../port/src/port_hitmap_draw.c),
[Parts view](../port/src/port_hitmap_parts.c), [gun
filter](../port/src/port_hitmap_guns.c),
[FIGURES tally](../port/src/port_hitmap_tally.c), [drawing
header](../port/src/port_hitmap_draw.h),
[probe](../port/src/port_hitmap_probe.c), hooks in [chr.c](../src/game/chr.c),
[chraction.c](../src/game/chraction.c),
[explosion.c](../src/game/explosion.c),
[initBondDATA.c](../src/game/initBondDATA.c),
[gunfire.c](../src/game/gunfire.c),
[lv.c](../src/game/lv.c) and [front.c](../src/game/front.c); the ellipse shape in
[gfx_pc.cpp](../port/fast3d/gfx_pc.cpp), [gbiex_compat.h](../port/fast3d/gbiex_compat.h)
and [port_hud.c](../port/src/port_hud.c); option bridge in
[joy_port.c](../port/src/joy_port.c), rows in [port_options.c](../port/src/port_options.c),
[front.c](../src/game/front.c) and [port_watchpages.c](../port/src/port_watchpages.c),
[help](../port/src/port_option_help.c), [default ini](../port/src/video.c),
[settings reference](../tools/midas_ini_help.txt), [env list](../port/src/port_console_env.h)
and [audit](../scripts/port/audit_hitmap.ps1).

**Checks:** [hit map tests](../scripts/port/test_hitmap.sh) cover the ray's move
into a scaled, turned joint frame, the entry surface (including a ray starting
inside, and a miss), box fractions and the front/back half, part and ordinal
lookup, the leg and arm pose, fitting and facing in front and back views, hits
following the posed box, and corner and side hits landing on the oval. They
also cover the Parts view's core: left and right parts sharing a row, damage
and overkill in health units (an ordinary hit, a kill shot, damage past the
health, no damage, no health and the clamp), per-row and total counts that
skip non-body boxes, and a placed hit starting without damage. For the gun
filter they cover stats filtered by gun, the per-gun tally (a shotgun shot
whose pellets hit three times scoring one shot, two hands' shots each
scoring, an object hit scoring, another gun's hit never scoring the latest
shot, bad guns and registers ignored, all-gun totals, accuracy rounding and a
gun never fired) and the list's order (hits, then shots; unused guns left out;
a short list keeping the top entries). Gun filter audit captures on Dam at
960x720 (`-Guns -Zoom -List`, `-Guns -Zoom -Gun 1`, `-Guns -Parts -Gun 2`)
show the list sorted by hits with brackets and accuracy, the KF7 alone on
FIGURES (its hits in the brackets matching Hits shown) and the silenced PP7
alone on PARTS. Those captures set the filter through the probe; picking with
real input, and the More guns page line, have not been exercised yet. The
regenerated hand gallery again changed no image cells, only its source
fingerprint, and verifies. The
settings placement check, HUD and hit sound tests and the standards checks pass.
`test_ads.c` includes `joy_port.c`, which now calls the hit map's option hooks,
so it stubs `portHitMapOptionGet`/`Set` beside its video and input stubs; without
them `test_ads.sh` failed to link, which failed CI's ROM-free test step on the
hit map commit. `test_ads.sh` passes with the stubs.
The regenerated hand gallery has no changed image cells (only its source
fingerprint) and verifies. Audit captures at 960x720 show the rearranged
overview (also hovered over the
counts), the closer look without the stamp, the cheat-difficulty page with the
New Cheat notice, the Best Time page and the setting off, with the crest back
on each. In each run, kill rings matched the debrief's Kill total and hits shown
matched head, body and limb hits. A closer look with `-Cap 100` after 120 shots
read Hits shown: 100 and Not recorded: 18 (two shots struck a gun or hat). On
live targets (`-Live`), all ten hits the
game's bearing called clearly front or back (eight front, two back, on pelvis
and limbs) got the same side.
