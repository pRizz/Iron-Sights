# FORK-009 — Weapon inventory HUD strip

**Status:** Implemented.

Added default-on **Weapon Strip** above the ammo counters. It lists owned
weapons, filters out gadgets and duplicate weapon entries, highlights the
selected weapon, and scrolls larger inventories with `+N` overflow counts.
The layout supports solo and split-screen viewports. Solo, the strip sits
above the ammo counters; in split-screen it shares their row (below). Cards, icons, text, padding
and selection marks are scaled to 70% of their initial size, keeping the lower
edge in place; smaller viewports can fit more cards. After three seconds without
a weapon change, the entire strip (text, model images, image rims and selection)
smoothly fades over one second to 20% opacity. Switching weapons restores full
emphasis. Pickup messages account for the strip's position. Menus, cutscenes
and death hide the strip.
While Bond drives the tank, its cannon (`ITEM_TANKSHELLS`, which the game adds
to the inventory on entry) appears as a **tank** card and is highlighted when the
cannon is in hand. Icon mode uses the tank's own image (slot 38, FORK-019); text
mode and a missing cache show its name. Leaving the tank removes the card with
the inherited inventory entry. The watch laser is now listed as a weapon card,
with its own icon (slot 23, FORK-019). Holding the watch detonator (`ITEM_TRIGGER`,
filtered from the strip) keeps the Remote Mine card selected instead of clearing
the selection.

Two-gun pairs are cards of their own, one card per weapon-cycle stop. The
inherited inventory index (the watch list) omits pair entries, so the strip
previously merged a held pair into its right-hand gun's card: Jungle's AR33 +
RC-P90 highlighted the plain RC-P90. The strip now also walks the cycle list for
picked-up pairs (`INV_ITEM_DUAL`) and, with All Guns, the doubles
`bondinvCycleForward` offers, using the native `bondinvItemAvailableForHand`
rule (solo play, dual-wield flag, knife exclusion). Pairs follow their right-hand
gun, ordered by left-hand gun as the native sort and cycle visit them; a pair
whose single gun a mission removed is appended. Selection matches both hands,
falling back to the right-hand gun's card. Icon cards draw the left hand's gun
behind and up-left (dimmed) and the right hand's in front; text cards stack the
two names. Doubles add an `x2` badge. The selected caption reads `PP7 x2` or
`AR33 + RC-P90`, left hand first, keeping mission name overrides for each gun.
A pair change counts as a weapon change for caption/emphasis timing. No setting
is added; the native watch inventory, cycling and dual-wield rules are
unchanged. With All Guns, the strip shows every double as its own card because
the cycle stops on each. Jungle captures (960x540, All Guns) checked an AR33 +
RC-P90 pair in icon and text styles and PP7 doubles in icon style. The Windows
build and HUD tests pass; the gallery regenerated with no changed image cells.

While Bond owns the sniper rifle, the inherited switch to unarmed clubs with the
rifle (its model and butt-strike keyframes) instead of chopping; the swap code
records that choice in `cur_item_weapon_getname` (`gunfire.c`). The unarmed card
previously still showed the wardrobe hand and "Unarmed". It now shows the rifle
butt image (icon slot 39, FORK-019) and reads **Buttstroke**, the military
term for a strike with a long gun's stock, in text style and the caption. In
hand, the card follows the recorded club, so a sniper picked up
while unarmed keeps the hand until the next switch; otherwise owning the rifle
(including All Guns) predicts the next unarmed switch. Without the image the
card shows its name rather than a hand. Melee behavior is unchanged.

*Split-screen placement (2026-12-05).* A two- to four-player view is 109 units
tall (119 with full-height views) against 220 solo, and the strip kept its solo
distance from the bottom: its top was 43 units up with the name row, 39% of the
view and 11 units under the crosshair, and the Sprint Indicator (FORK-006),
placed 7 units above the strip, was 4 units under the crosshair. With two or
more players the cards now share the ammo counters' row: their top is 26 units
above the view's bottom (22% of a 119-unit view) and they end two units above
the player's name in the corner. The selected weapon's name is drawn above the
cards there, not under them, since the player's name has the row beneath; with
the name row the strip's top is 33 units up. The Sprint Indicator and the
two-player pickup message read the same inset and come down with it. Solo
keeps its height, and there is no setting.

Across the view the split-screen strip takes the widest gap the ammo counters
leave between the view's edges (3 units in), stays as near the view's centre
as that gap allows, and shows as many cards as fit, five at most. A counter is
taken as its icon's place from `gunfire.c` with 30 units each side (three
digits and a gap), halved about its corner by HUD Scale and moved by HUD
Layout Wide as the renderer moves it (half the view's width times the window's
extra width over 4:3, times the slide). The right gun's counter keeps its room
while a weapon switch hides it, so the strip does not jump; the left gun's
counts only while that hand holds something. With an even number of cards the
selected weapon is now the left of the middle pair, so a two-card strip shows
the selected weapon and the next; odd counts are as before.

*Clear of the health and armour arcs (2026-12-05, owner's request on seeing the
split-screen captures).* The strip covered the lower ends of the arcs wherever
they are drawn in the 4:3 band: in every two-player view, and solo in a 4:3
window or with Health 4:3. In every view, solo included, the strip now stays
between the two arcs, two units clear, and shows fewer cards to do so. The
arcs' place is worked out from their own figures (`glass2.c`
`hudMakeDamageSegments`: rings of radius 520 to 624 that end at 142 degrees)
under `bondviewRenderGaugeBars`' projection and its three cases: slid to the
window's edges (solo, and three or four players with Health Wide), about the
view's centre, and about the centre with split-screen's shape lock. The room
is kept whether or not the arcs are showing, since Health Display Automatic
shows them on a hit and a strip that changed width then would jump. The `+N`
counts are now drawn only where they cost no card: a gap that holds three
cards without them and two with them shows three cards. When no card fits
between the arcs and a counter (three or four players with the counter and the
arcs all in the 4:3 band, where Rare's counter is itself under the health
arc), one card is drawn clear of the counter, without counts, and it reaches
about 5 units over the armour arc's end. From the layout's figures and the
captures below, for views 119 units tall:

| View | Arcs and counter | Cards |
| --- | --- | --- |
| Solo | arcs at the window's edges (Health Wide, wide window) | 5 with counts, as before |
| Solo | arcs in the 4:3 band (4:3 window, or Health 4:3) | 3 centred, no counts (5 with counts before, over the arcs' ends) |
| 2 players | Health Wide | 3 centred, no counts (5 before) |
| 2 players | Health 4:3 | 2 centred, no counts |
| 3 or 4 players | HUD Layout and Health Wide, 16:9 | 2 right of the counter, no counts |
| 3 or 4 players | all in the 4:3 band | 1 right of the counter |

Known limit: a reserve of four digits (a raised Ammo Capacity, FORK-099) is
wider than the 30 units kept for it and can reach the first card in a 4:3
four-player view. `port_hud.c` is at the 628-line file limit, so the placement
is its own file and `phDrawStrip` only draws what it returns.

**Sources:** [inventory strip](../port/src/port_hud.c),
[strip placement](../port/src/port_hud_strip.c) and its
[interface](../port/include/port_hud_strip.h),
[pair cards and names](../port/src/port_hud_weapons.c),
[inventory reset](../src/game/bondinv.c), [HUD integration](../src/game/bondview2.c),
[message positioning](../port/src/joy_port.c).
**Checks:** HUD inventory filtering/selection/scrolling (including the tank card)
and idle timing tests; [pair card tests](../scripts/port/test_hud_weapons.c)
(run by `test_hud.sh`) cover picked-up and All Guns pairs, order, selection,
orphaned pairs, capacity, names and the rifle-butt rule; HUD tests check its
icon choice. Dam (All Guns) captures showed the rifle-butt card in text style
and, with a freshly prepared version-9 cache, in icon style.
`audit_hud.ps1 -LeftItem <id>` fixtures a
held pair for captures;
visual captures checked active, quiet and weapon-switch states, text/icon
styles, and ammo/player-name spacing in solo, two- and four-player layouts.
For the split-screen placement, [the placement tests](../scripts/port/test_hud_strip.inl)
(part of `test_hud.sh`, passing at 32 and 64 bits) hold solo's figures to the
earlier formulas with the arcs at the window's edges and check the arcs' reach,
the gap, the card count, the counts' rule and the centring: solo with the arcs
in the band, two players with Health Wide and 4:3, four players in Wide, part
way through the slide, with HUD Scale, with a left gun's counter and with
everything in the 4:3 band. `audit_hud.ps1 -Icons` solo and with `-Players 2`
and `-Players 4` (Dam and Temple, 960x540 and `-Aspect Classic` 800x600) showed
the split-screen cards level with the ammo digits, clear of the counter, the
player's name and both arcs, the name above the selected card and the idle
fade; solo at 960x540 matched the earlier layout, solo at 800x600 showed three
cards between the arcs, and the four-player 800x600 views showed the single
card beside the counter.
The placement runs once a view each frame, so it had the render smoke check
(2026-12-05, `bench.py run --smoke`, the commit before against the change,
three repeats, medians): no cost was measurable. Average fps, before to
after, default preset: Cradle 429 to 473, Dam 726 to 753, four-player Temple
572 to 593; matched preset: 907 to 880, 1331 to 1312, 970 to 1009. Each
difference is inside the runs' own range (6 to 53%), Render ms moved by 0.01
to 0.11 ms either way (Temple 1.01 to 0.97 and 0.89 to 0.86) and the draw
counts are the same (245, 122, 187). One profiled four-player Temple run of
each build: no placement function reaches `bench_profile.py`'s differences
table (its smallest row is 0.006 ms a frame), and `gfx_run` read 1.854 ms
before and 1.763 after.

On the `upstream-1.1.0` branch (FORK-148, UPS-009, 2026-12-31) a Co-Op
player's strip sits where solo's does. Each Co-Op view is a whole solo frame
drawn into that player's part of the window, so `port_hud_strip.c` asks
upstream's `portViewPlayerCount` (1 there) instead of the number playing.
Before this the strip took a split match's place, low behind the hand, and
with three or four players made room for an ammo counter at the wrong side.
Matches keep their layout. `test_hud_strip.inl` holds a Co-Op view's strip
equal to solo's.

On the `upstream-1.1.0` branch (FORK-148, UPS-010, 2027-01-01) Capture
the Flag's carrier holds the flag as the hunting knife, so the strip would
have named it that. `portHudWeaponItemName` says "Flag" while
`portModeCtfFlagSwing` (`port/src/game_modes.c`) says the knife in hand is
the flag. The carrier cannot change weapon from the strip's keys: every
change goes through the function upstream locks. `test_hud_weapons.c` covers
the name.
