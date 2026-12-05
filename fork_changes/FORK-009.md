# FORK-009 — Weapon inventory HUD strip

**Status:** Implemented.

Added default-on **Weapon Strip** above the ammo counters. It lists owned
weapons, filters out gadgets and duplicate weapon entries, highlights the
selected weapon, and scrolls larger inventories with `+N` overflow counts.
The layout supports solo and split-screen viewports. The strip sits closer to
the bottom while leaving room for ammo counters. Cards, icons, text, padding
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

**Sources:** [inventory strip](../port/src/port_hud.c),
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
