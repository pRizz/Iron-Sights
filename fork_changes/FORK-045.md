# FORK-045 — ADS Bullet Spread and Visual ADS Kick

**Status:** Implemented; the user's Windows play-test confirmed the 50% defaults.

Upstream fires each bullet at the crosshair plus a random offset scaled by the
weapon's `Inaccuracy` stat (`bullet_path_from_screen_center` in `gunfire.c`;
weapons flagged for first-shot accuracy quarter it on a volley's first shot).
That spread is divided by the field of view, so it is the same angle at any
zoom: ADS zoom made it look larger on screen without changing it. Upstream's
`RecoilBack`/`RecoilUp` only kick the gun model (the hand's recoil matrix); the
shot ray never uses them, so in ADS the sights jumped off a target the shots
still hit.

**Gameplay > Iron Sights > Aiming and Movement** now has **ADS Bullet Spread** and
**Visual ADS Kick**, each the percentage of the native value kept while aiming down
sights, 0 to 100 in steps of 10, both defaulting to 50 (`[display] ads_spread`
and `ads_recoil`; 100 is the original).

**Names and value labels (2026-11-29, owner's request).** The rows were first
labelled ADS Spread and ADS Recoil and showed `0%` to `100%`. The owner asked
for names that cannot be read two ways: a percentage could mean the share kept
or the share removed, `0%` looked like "off" when it is the strongest setting,
and "recoil" suggested that aim moves when only the drawn gun does. The rows
are now **ADS Bullet Spread** and **Visual ADS Kick**, and FORK-061's row is
**Visual Weapon Kick**; the owner asked that a setting which only changes what
is drawn say Visual in its name. That prefix is applied to these two kick rows,
whose names otherwise suggest a change to aim; other fork rows that are only
drawn (the Graphics page, tracers, Lean Tilt, Sprint FOV) keep their names.
Both percentage rows show **None** at 0 and **Original** at 100, with `10%` to
`90%` between. In the folder and on the watch the order is ADS Bullet Spread,
Visual Weapon Kick, Visual ADS Kick, so the ADS row sits under the kick it
scales. The ini keys, their values and the defaults are unchanged, so an
existing `midas.ini` reads as before.

The two rows are now value lists (`ENUMP` with base 0 in `port_options.c`:
the value is already a percent, so an off-list ini value such as 35 reads
`35%` and steps to 30 or 40)
where they were ranged rows. They still wrap at the ends and open the same
drop-down of eleven values, the console also accepts `None` and `Original`,
and every input adjusts them as it adjusts any list row. One difference: an
analog stick held sideways no longer ramps through the values, as it does
for ranged rows; it steps like other lists.

The multiplier eases with the ADS blend,
so it reaches the setting as the sights settle and returns to native at the
hip. ADS Bullet Spread multiplies after the first-shot bonus, so a first AK47 shot in
ADS keeps 12.5% of its normal spread at the default. Both shotguns keep their
full pellet spread and kick, and demo playback keeps the native values so
recorded shots replay as recorded. The settings apply to every player in
multiplayer alike, through each player's own ADS state. The scoped sniper's
spread is already 0. Since FORK-061, Visual ADS Kick also scales Visual Weapon Kick's
per-shot spring, and while Visual Weapon Kick is Enhanced the native kick it scales is
zeroed for every weapon Visual Weapon Kick covers.

**Sources:** [policy](../port/src/port_ads_accuracy.c) and
[header](../port/include/port_ads_accuracy.h); spread hooks in both
`bullet_path_from_screen_center` copies and the recoil hook in
[gunfire.c](../src/game/gunfire.c); option bridge in [joy_port.c](../port/src/joy_port.c),
rows in [port_options.c](../port/src/port_options.c), [front.c](../src/game/front.c)
and [port_watchpages.c](../port/src/port_watchpages.c),
[help](../port/src/port_option_help.c), [default ini](../port/src/video.c),
[settings reference](../tools/midas_ini_help.txt) and [README](../README.md).
**Checks:** [ADS accuracy tests](../scripts/port/test_ads_accuracy.c), run by
[test_ads.sh](../scripts/port/test_ads.sh), cover the defaults, option clamping
and menu bridge, the blend easing, the shotgun exemption, per-player state and
the demo gate, and since 2026-11-29 the three rows' labels, the None and
Original ends, the wrap and an off-list value's text and steps. For the
renaming they pass at 32 and 64 bits (Docker `midas-linux-release`), as do
`settings_placement.py`, `settings_reset.py` and `bright-builds-check.ts
all`; the Windows build compiles, and 1280x720 captures of the watch page and
the folder sheet show the three labels clear of their values and each row's
help in two lines of the sheet's own font. Linux and browser builds were not
run for it. The Windows build compiles and the settings placement check
passes. No in-game capture measures the spread; the user's play-test judges
the feel.
