# FORK-043 — Distance-independent hit sounds

**Status:** Implemented; the user's Windows play-test on Dam confirmed distant
hits sound as they do up close. The web target was not built or tested with
it.

Added **Iron Sights > Combat Feedback > Hit Sounds**, on by
default, next to Hit Markers. Upstream
plays `HIT_BULLET_FLESH_SFX` at a struck guard's position (`gunfire.c`), with the
shared distance fade from `sub_GAME_7F0539E4`: full volume within 200 units,
fading to silent at 6000, so distant hits are barely heard. A player's bullet
plays that impact just before applying its damage (`chr.c`). `gunfire.c` now
reports each bullet flesh impact it starts, and when the same tick's damage to
that character is confirmed by the hook that raises the hit marker in
`chraction.c`, the impact's volume is set to full before it starts. The native
voice, sample and pan are kept, so a confirmed hit sounds exactly as it does up
close. Unconfirmed impacts, such as on a character that takes no damage, keep
their native fade. Each shotgun pellet raises its own impact, as up close.
Fists and knives play other native sounds, and mines, gadgets and the watch
laser play no impact, so none of them change. Thrown knives keep the native
fade, because their damage lands before their impact sound starts. The boost is
solo only, because split-screen players share speakers. Headshots use the same
sound; the gold marker remains their cue. The setting is a `[display]
hit_sounds` midas.ini key with folder/watch rows and help text; it does not
change the visual Hit Markers setting (FORK-007). Its rows are on the Iron
Sights pages (FORK-044).

This replaced the first prototype, which played a second copy at the volume the
native copy lost to distance. The synth's loudness grows with roughly the square
of a voice's volume, so the two partial voices peaked 3 to 6 dB below a
point-blank hit at 5 to 50 m, and play-testing still heard distant hits as
distant. The squaring is native (`src/libultrare/audio/env.c` maps each voice's
volume to its square "to give something close to loudness"), and AGENTS.md now
tells later work to record audible changes rather than reason from volume
arithmetic. A review of the fork's other volume code found nothing else that adds
or splits volumes: the Music/FX percent sliders map linearly to the native raw
volume as upstream's sliders do, so the mixer's squaring gives them its intended
loudness taper, and Stereo Pan posts a native pan value that the mixer's
equal-power table applies.

**Audit:** `scripts/port/audit_hit_sound.ps1` runs an isolated Dam copy with
music muted. Since FORK-076, that copy also runs on SDL's silent `dummy`
driver; the capture below still records the mixed output.
`GE_HITSOUND_PROBE=<metres,...>` replays a hit at each distance from
a stand-in character above Bond, with Hit Sounds off and then on, through the
native impact and the confirmation hook. It does not fire a gun or apply damage.
`GE_AUDIO_CAPTURE=<path.wav>` records the mixed 22050 Hz output before the
unfocused-window mute, and the probe log gives each hit's frame.
`hit_sound_capture.py` measures each hit's peak stereo power against the nearest
unraised hit. It fails a raised hit more than 10% from it or an unraised far hit
that no longer fades, and writes `hits_compare.wav` with each distance off then
on. Captures stay in the ignored `build_win/hitsound-audit-*` directories.

**Sources:** [hit sound policy](../port/src/port_hit_sound.c),
[header](../port/include/port_hit_sound.h), impact hook in
[gunfire.c](../src/game/gunfire.c), damage hook in
[chraction.c](../src/game/chraction.c), option bridge in
[joy_port.c](../port/src/joy_port.c), rows in [port_options.c](../port/src/port_options.c),
[front.c](../src/game/front.c) and [port_watchpages.c](../port/src/port_watchpages.c),
[help](../port/src/port_option_help.c), [default ini](../port/src/video.c),
[settings reference](../tools/midas_ini_help.txt); audit harness in
[probe](../port/src/port_hit_sound_probe.c) (ticked from [lv.c](../src/game/lv.c)),
[capture](../port/src/port_audio_capture.c) (fed from
[audio_pc.c](../port/src/audio_pc.c)), [env list](../port/src/port_console_env.h),
[audit](../scripts/port/audit_hit_sound.ps1) and
[measurement](../scripts/port/hit_sound_capture.py); audio rule in
[AGENTS.md](../AGENTS.md#repo-local-guidance).
**Checks:** [hit sound tests](../scripts/port/test_hit_sound.sh) cover raising the
matching impact once, per-pellet impacts, ignoring other characters' and older
impacts, and split-screen and setting gating.
[Measurement tests](../scripts/port/test_hit_sound_capture.py) cover log parsing and
the pass/fail rules. The audit on Dam measured raised hits at 5 to 58 m within
0.1 dB of point blank, while unraised hits faded from -3.2 dB at 5 m to
-20.5 dB at 50 m; the same measurement fails a capture of the two-copy
prototype. The 58 m unraised hit is masked by an unrelated Dam sound in its
window, and the gunfire-to-damage path itself was not scripted. The Windows
workflow's ROM-free test step runs the hit sound and measurement tests.
[test_ads.c](../scripts/port/test_ads.c), which compiles `joy_port.c` with its
option modules, includes the hit sound module for its option bridge; the first
push of this feature failed CI at that link because the test lacked it.

Since upstream 1.1.0 (FORK-148, UPS-002 Task 11) upstream's sound
thread mixes at the clock's pace, so `GE_AUDIO_CAPTURE` in an unpaced run
records the run's seconds and not its frames: a benchmark route of 3,760
frames records 8 seconds where `main`'s game records 63. Capture from a
paced run (`maxfps=60`), as `audit_hit_sound.ps1` does. The text above
describes the game before it.
