# FORK-141 — Indestructible Props: crates, barrels and clutter that shots and explosions cannot break

**Status:** implemented on 2026-12-20 at the owner's request, from the
suggestion list in [issue 16](https://github.com/pRizz/Iron-Sights/issues/16)
(tracked as its sub-issue
[23](https://github.com/pRizz/Iron-Sights/issues/23)), with the owner's
choices of two levels, barrels that no longer explode and a new Challenges
subsection. Built for Windows from its worktree into the main
`build_win/IronSights.exe` for the owner to play-test. Linux, Steam Deck,
macOS and browser builds not run locally.

**Inherited behaviour:** every way of damaging an object goes through
`objApplyDamage` (`propobj.c`): gunfire (`chr.c`, `propobj.c`'s shot path),
guards' shots (`chraction.c`), explosions (`explosion.c`), rockets that hit
an object directly, the watch laser and the tank, which crushes what it
touches (`bondview2.c`, with `ITEM_TANKSHELLS`). The function already skips
doors, collectables and anything the level marks `PROPFLAG_INVINCIBLE`;
everything else takes damage until it breaks, and an oil drum or other
explosive model explodes (`objExplode`). Objectives and level scripts reach
objects only through setup tags: the level loader resolves each tag and
marks its object `RUNTIMEBITFLAG_TAGGED` (`prop.c`), and `objFindByTagId`
answers only for marked objects.

**Now:** **Iron Sights > Challenges > Indestructible Props**
(`[display] indestructible_props`, default 0 = Off) offers Off, Crates and
Barrels (1) and All Clutter (2):

- `objApplyDamage` returns before doing anything, the owner field included,
  when `portIndestructibleProp(obj, item)` says the object is covered. The
  shot or blast still hits it (bullets stop there and leave their impact);
  the prop just keeps its shape, and an oil drum no longer explodes.
- Crates and Barrels covers wooden, metal, cardboard and ammo crates, the
  crate stacks and the Borg crate, oil drums, bins, the white gas bins and
  the jerrycan. All Clutter adds furniture (desks, tables, chairs, stools,
  lockers, filing cabinets, the bookshelf, kitchen units, the lab bench),
  plants and trees, desk things (blotter, book, lamp, letter tray, phone,
  keyboard, glassware, extinguisher), computers and consoles (disc and disk
  drives, mainframes, radio units, every console but the GoldenEye key
  slot's, the bridge and tuning consoles, the bottling tank) and monitors
  (television, wall screens, the hanging rack).
- Whatever the setting, an object still breaks when a tag points at it
  (every object an objective checks or a script destroys or reads), when
  its prop holds another object (an item would otherwise stay stuck in it),
  when the tank does the damage (its crush and shells, so nothing can block
  it in Streets), when it is not a standard prop or monitor (glass, doors,
  drone guns, cameras, alarms, vehicles, aircraft, ammo boxes, gas
  containers keep their behaviour), and during demo playback, whose
  recorded input expects the original world. Models no list names, such as
  mines, barricades, hatch bolts, padlocks, security panels and door
  switches, always break: Train's hatch bolts and Streets' barricades and
  mines are untagged but part of the way through.
- Multiplayer shares the setting, as the ammo settings do, so maps keep
  their cover.

**Census:** `scripts/port/indestructible_props_census.py` reads the lists
from the header and counts, from the solo levels' setup data, what each
setting keeps whole and which listed models a tag protects. On 2026-12-20,
over the 17 levels whose setup it reads: Crates and Barrels keeps 450
objects whole (Archives 124, Dam 78, Caverns 65, Train 53, Surface 44),
All Clutter 1,088 (Jungle 182, Archives 165). Tagged and so still
breakable: 27 ammo crates (Jungle's ammo dump), 26 wall screens, 19
consoles, 12 mainframes and a few televisions, keyboards, radios and a
disk drive. Cradle, Egypt and Statue are written in another form the
script does not parse; the rule applies there in the game all the same.
Before the lists were chosen, the same count by kind showed 992 untagged
breakable standard props against 71 tagged, 257 untagged panes of glass,
and drone guns, cameras and alarms untagged in several levels, which is
why the rule names models rather than freezing everything untagged.

**Challenges subsection:** the setting opened a new Iron Sights subsection,
**Challenges**, for settings that make a mission harder or easier in ways
the difficulty does not. Ammo Capacity (FORK-099), Ammo Pickups (FORK-135)
and Knockback (FORK-137) moved there from Aiming and Movement in both menus,
with their keys, sections and defaults unchanged, and their entries now name
the new path. The folder adds `PORT_SHEET_IS_CHALLENGES` (its title in
`port_sheet_title`, which goes by the enum's order and now fails to compile
when a kind has none; rows, help
line `@page_is_challenges`, reset section, harness `GE_MENU=zx`) after
Enemies on the Iron Sights page; the watch adds `PORTWATCH_IS_CHALLENGES`
after the Achievements pages in its enum, so the numbers before it (the
`GE_WATCHPAGE` capture field) stay put and the Control tab's move up one.
Reset Settings gains `PORT_RESET_IS_CHALLENGES` inside the range Iron
Sights' own reset gathers (now seven pages), with `sResetIsChallenges`, its
help line and `settings_reset.py`'s table. AGENTS.md's list of subsections
names it, and FORK-044's table has its row.

**Pictures (2026-12-23):** hidden captures of the folder's Iron Sights,
Challenges, Enhanced Fonts and What's New pages and the watch's Iron Sights
and Challenges pages show the rows, titles and values. The first ones found
the title table one short, with Challenges titled Enhanced Fonts and the
pages after it each named for the next, and the row's name running into
Crates and Barrels on the watch, whose label is therefore
**Indestructible**.

**Hooks:** one early return at the top of `objApplyDamage`, inside
`#ifndef TARGET_N64`; the include beside Ammo Pickups'. The option
registers through `joy_port.c`'s option dispatch, `port_options.c` (ENUM
after Knockback), the folder's and the watch's Challenges rows, with help in
`port_option_help.c`, `tools/midas_ini_help.txt`, the default `midas.ini`
writer (`video.c`) and README.md's new Challenges section.
`lp64_equiv_profile.py`'s `all` profile sets `indestructible_props=2`.

**Achievements (FORK-136):** the fair-play list is unchanged, so neither this
setting nor the other three on the page pauses achievements. **For the
owner:** whether any of them should.

**Input:** an ordinary option row on a page opened by an ordinary subsection
row, adjusted and opened as the others are with keyboard, mouse, gamepad and
browser touch.

**Performance and loading:** gameplay only. The hook is a compare when the
setting is Off and a switch over the model when on, only when something is
damaged; nothing is drawn or loaded, so no benchmark, picture review or
late-load audit applies.

**Sources:** [header with the rule and lists](../port/include/port_indestructible_props.h),
[setting and hook](../port/src/port_indestructible_props.c), the
[ROM-free test](../scripts/port/test_indestructible_props.c) (included
through `test_reload_speed.c` in `test_ads.c`) and the
[census](../scripts/port/indestructible_props_census.py).

**Validation:** `test_ads.sh` passes at 32 and 64 bits with the new test:
the clamp, both lists and models on neither, each setting covering its own
list and the one below, and every exception (tag, held object, tank, other
kinds, demo playback), then the game hook reading a real `ObjectRecord`'s
type, model, tag bit and its prop's child. `settings_placement.py` and
`settings_reset.py` pass with the new page. Not checked: a mission played
through at each setting, multiplayer, and the browser build. After the merge
with main on 2026-12-23 the suites, the 64-bit gate (406, 457 and 455 files,
none failed) and the settings checks passed again, and the owner approved the
build.
