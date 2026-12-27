# FORK-104 — A mission's ending song is heard to its end (Runway)

**Status:** implemented on 2026-11-29 after the owner reported that the song
of Runway's ending is cut short. Windows build; see Validation.

**Inherited behaviour:** a mission's ending is a script in its setup file.
Runway's (AI list 0x1008) fades to black, switches to the take-off camera,
starts the plane theme (`music_xtrack_play`, `M_RUNWAYPLANE`, track 51, on
music track two), starts a timer, waits for the fade back in and for the
timer to pass 220 fields, fades to black over 60 fields and runs `exit_level`.
The stage unload then stops the music (`set_missionstate_zero`), each voice
dying in 50 ms. Nothing ties the exit to the song.

**Measured before the change** (this build, `tickhz` 120, the ending reached
with `GE_OBJTEST` below; a temporary log line gave the stage field and the
recorded audio frame of each event):

- The theme started at stage field 1329 and the unload stopped it at 1613:
  284 fields, 4.73 s. The recording holds 4.80 s of it.
- The theme alone (`GE_MUSIC_EXPORT=51 GE_MUSIC_EXPORT_SECONDS=30`, FORK-040)
  is at full level until 5.10 s; its last phrase then dies away: 13 dB down
  at 5.25 s, 19 dB at 5.50 s, 24 dB at 5.75 s, 30 dB at 6.00 s. So the exit
  cut the last 0.3 s of the phrase and all of its decay.
- The folder music started 130 ms after the cut, where the console has the
  title stage to load first.
- The owner's guess was that the console's slower frames gave the song its
  time. With `[display] tickhz=hw` (the console's frame pace from the render
  model, two to three fields a frame in this run) the script still stopped the
  theme after 284 fields, so the frame pace alone does not explain it. On the
  console the main loop also waits for its outstanding graphics tasks before
  it unloads, and then loads in silence. No console or emulator was measured,
  so what the original plays of the theme's end is not established here.

**Now:** the script's `exit_level` waits, on the screen it has already faded
to black, until the song has played its length: 340 fields (5.67 s) for
`M_RUNWAYPLANE`, 56 to 58 fields more than the script left it in the runs
below.

- `port/src/port_ending_song.c` (`port/include/port_ending_song.h`) holds a
  table of ending songs with their lengths in fields, the pure
  `portEndingSongWait` and the two calls below. A length is where the last
  phrase's decay is about 24 dB down in an offline render of the track.
- It waits at most `PORT_ENDING_SONG_MAX_HOLD` (120 fields), counted from
  the first time the exit asked, and not at all for a song further than that
  from its end, a track not in the table, a demo, multiplayer, or when track
  two no longer plays the song that started (mission music state 2 or 5).
- A button press during an ending still fades and leaves at once: that exit
  (`bondview2.c`, `stop_time_flag`) does not ask. Every input skips as before.
- The mission's recorded time is unchanged: the script stops the mission
  clock before its first fade (`ge: mission stats: ... ended in` 625 frames
  in the run before and in the run after, 627 in a third run with the fix,
  where the wait itself is 56).
- No setting. Only Runway's song is in the table. The other one-shot ending
  tracks were rendered (`M_SURFACE2END` about 10 s, `M_STATUEPART` 6 s,
  `M_END_SOMETHING` about 11 s) but their missions' endings were not played,
  so whether their scripts cut them is not known; a track is added with its
  measured length.

**Shared hooks in upstream-owned files:** `src/music.c` `musicTrack2Play`
calls `portEndingSongStarted` after it starts the sequence; `src/game/chrai.c`
`AI_EndLevel` asks `portEndingSongHoldsExit` and, while it says so, saves the
script's place at the command and returns, as `AI_Yield` does, so the next
pass asks again. Both are inside `#ifndef TARGET_N64`.

**Test harness:** `GE_OBJTEST="<fields>:<c|a><tag>[,...]"`
(`port/src/port_objtest.c`, called from `lvlRender` beside `GE_GOTO`) collects
(`c`, as `AI_BondCollectObject` does) or marks activated (`a`, what
`if_object_was_activated` reads) a tagged setup object at a stage time in
fields, so an ending script runs with no route played. Runway's is
`GE_OBJTEST="1200:c2,1260:a3"` (the ignition key, then the plane; after the
intro, which with `GE_SKIPINTRO=1` ended between fields 600 and 660, where
an earlier `600:c2` collected nothing the script could see). A third kind,
`s<flags>`, sets stage flags (as a stage's script does through
`chrSetStageFlags`), so an objective can be failed or met by its flag;
FORK-147 added it and fails Runway's "Escape in plane" with `s1024`. It is
an environment variable only and is listed in `port_console_env.h`. With `GE_SNDDBG=1` the
wait logs `ge: music: level exit waits N fields for track T`.

**Validation:**

- `bash scripts/port/test_ending_song.sh` (new, ROM-free, named in the
  workflow's tests step) passed at 32 and 64 bits in the `goldeneye`
  container: the wait's length, its limit, the cases that never wait and a
  song started again. With the length changed to 300 it failed at its first
  assertion.
- The ending played again in an isolated copy of the Windows build
  (`GE_STAGE=runway GE_STAGE_AFTER=1 GE_SKIPINTRO=1 GE_CHEATS=invuln,invis
  GE_NOINPUT=1 GE_OBJTEST="1200:c2,1260:a3" GE_AUDIO_CAPTURE=... GE_FRAMES=4800`,
  `SDL_AUDIODRIVER=dummy`): the log has `level exit waits 56 fields for track
  51` (58 in a later run, whose script reached its exit two fields sooner),
  the theme ran from field 1327 to 1667 (340 fields), the recording holds
  5.75 s of it, the phrase ends 5.1 s in and has decayed about 26 dB when the
  folder music starts, again 130 ms after the unload.
- In the `goldeneye` container (x86_64, GCC 13): `lp64_diagnostics.py gate
  build/lp64/gate build/lp64/gate-video` compiled 373 and 416 files with none
  failing, `narrowing --check` and `unprototyped --check` printed OK (0
  narrowings; 3 calls, all allowed) and `lp64_pointer_types.py check` its 121
  pinned types; the MinGW x64 tree was not configured. On the host,
  `lp64_casts.py check`, `lp64_overlays.py check --no-defects`,
  `bun scripts/bright-builds-check.ts all`, `settings_placement.py`,
  `settings_reset.py` and, in the container, `test_harness_widths.sh` passed.
- Not done: a console or emulator reference; the other missions' endings;
  the LTO check; the browser, Linux and macOS builds (the code is plain C
  with no platform call).
- Gameplay and sound only: no render benchmark, gallery or late-load audit
  applies (no asset, texture, shader or GL object is added).

**Sources:** [the wait](../port/src/port_ending_song.c),
[its contract](../port/include/port_ending_song.h),
[the object harness](../port/src/port_objtest.c),
[the test](../scripts/port/test_ending_song.c),
[track two's start](../src/music.c), [the script's exit](../src/game/chrai.c).
