# UPS-002 Task 4: what the Core merge left for later

Kept while upstream's Core commit, `9b25caee`, was merged on the
`upstream-1.1.0` branch (merge commit `0be4ad3b`, 2026-12-27; FORK-148).
[UPS-002's plan](upstream_1_1_0_ups_002.md#what-was-done) says what the
merge did. This page is the two lists it promised: the places where the
fork's 64-bit work and upstream's meet, for UPS-003, and the features both
sides built, with what does nothing until it is put back. A line names the
file on the branch. Strike a line here when its place is settled, with the
commit.

Nothing here was built at 64 bits: the merge made the 32-bit Windows game
only (decision 9). "Upstream's taken" means the merged file has upstream's
text at that place and the fork's is in `main`'s history.

## For UPS-003: where the two 64-bit designs meet

- src/game/model.c PROMOTE macro: upstream's taken (its range check and
  PROMOTE_U32); the fork's PORT_WORD_HAS_SEGMENT and uintptr_t form is gone
  and must return for unpinned 64-bit
- src/game/title.c, src/game/image.c romCopy blocks: upstream's taken; check
  the casts of &unknown2 and _imagesSegmentRomStart at 64 bits
- src/game/vtxstore.c: fork's void *arg2 kept; upstream's callers may pass
  uintptr_t
- src/music.c musicLoadCartAudio: upstream moved the bank and sequence-table
  loading into this function; the fork's 64-bit branch (portBnkfConvert,
  portSeqTableLoad, the GE_LP64_ORACLE calls,
  portLp64RequireConverter(PORT_LP64_MUSIC)) was in the old place and is not
  in the new one
- src/game/prop.c SETUP_PROMOTE: upstream's form with g_portSetupWidened
  taken; the prop-def word fix-ups keep the fork's 64-bit member form beside
  upstream's portSetupFixPropDefWords at 32 bits
- src/game/propobj.c: the two texture-number lookups (after G_TRI1 and its
  twin) are upstream's helper call now; the fork's PORT_WORD_IS_HOST form of
  the test inside them is gone
- src/game/initanitable.c: upstream's s32 animation tables (with its
  ANIM_TABLE slots) taken; the fork's intptr_t tables are gone
- src/game/othermodemicrocode.c: upstream's texture-count test taken in place
  of the fork's PORT_WORD_IS_INDEX
- src/game/bg.c: the two texture-number lookups are upstream's helper call
  (the fork's PORT_WORD_IS_HOST test inside them is gone); BG_ROOM_DATA(room)
  taken in place of the fork's sizeof(bg_room_data) stride at two places
- port/src/audio_stubs.c: deleted as upstream did (its alBnkfNew is upstream's
  port/src/audio_bnkf.c); the fork's 64-bit parts of it (portBnkfConvert,
  portSeqTableLoad, portBnkfOracle, portSeqOracle, the !IS_64_BIT guard of the
  in-place patch) are gone with it, text at main:port/src/audio_stubs.c
- src/game/bondview.h: the fork's LP64-003 unions are gone (field_B68_model,
  modeldatas_slots, watch_model, watch_rwdata_slots, gait_model_storage,
  gait_rwdata_slots, typed RenderPosView *field_23C); storage is upstream's
  Model plus u32 read-write words; at 32 bits the hand keeps the fork's eight
  console words (the RetroAchievements memory map's layout asserts need them),
  the watch and gait are upstream's
- src/game/bondhead.c lines 48, 470, 485: #if IS_64_BIT branches still name
  gait_model_storage (64-bit build only)
- src/game/gunfire.c, bondview2.c: flashvisptr and the watch init are
  upstream's form at 64 bits; portRenderDataFromWords stays in four #if
  IS_64_BIT branches
- scripts/port/abi_probe/probe.c and scripts/port/lp64_overlays_reviewed.txt
  still name the removed bondview.h members
- src/game/front.h: ptr_menu_videobuffer, frontGetPlayersFavoriteWeaponInHand,
  frontPrintText and display_aligned_white_text_to_screen have upstream's s32
  types (upstream's front.c defines them); the fork's pointer types for 64
  bits are gone
- port/src/romdata.c: sTextPatches is upstream's anonymous struct; the 64-bit
  and oracle converters get a struct PortTextPatch copy from the new
  romdataTextPatchesConv(), without the `was` check (simpler later: add `const
  char *was` to struct PortTextPatch in port_romconv.h)
- port/src/romdata.c: upstream's `#if UINTPTR_MAX > 0xFFFFFFFFu` exit block
  sits dead inside the fork's `#if !IS_64_BIT`
- port/src/audio_pc.c: the sound lock (GE_COMPARE, GE_AUDIO_LOCK) is rewritten
  for upstream's audio thread, untested
- src/bondtypes.h: the fork's Vertex.LinkOffset kept; upstream's 64-bit code
  reads LinkedTo as u32 (romfile_model.c 970-976) and will not compile against
  it
- port/include/port_hostptr.h: upstream's `#elif UINTPTR_MAX > 0xFFFFFFFFu`
  (pinned window below 2 GB) wins at 64 bits; the fork's `>> 32` test is
  unreachable; the two address models contradict each other
- port/src/romfile_bg.c, romfile_model.c, romfile_stan.c, romfile_setup.c: the
  fork's converters (portBgTablesLoad/Oracle, romfileModelConvertWide,
  romfileStanConvert/Record, portLp64RequireConverter(PORT_LP64_SETUPS)) sit
  beside upstream's widening (romfileBgWiden, romfileModelWiden,
  romfileStanHostPrefix, PORT_WIDEN); both active at 64 bits
- src/game/loadobjectmodel.c sizepropdef: the fork's portSetupWide branch
  returns first; upstream's romfileSetupHostWords branch is dead in the fork's
  #else
- src/game/objecthandler.h: the fork's 64-bit union holds a whole Model, so
  upstream's _Static_assert(sizeof(struct ModelSlot) == offsetof(Model, anim))
  fails at 64 bits
- src/game/model.c DLCOLLISION: the fork's comment-only 64-bit branch kept;
  upstream's PROMOTE_U32 / PORT_VTXLINK loop runs only at 32 bits
- src/game/textrelated.c: upstream's u32 fontchar.pixeldata taken; the fork's
  glyph calls cast it
- port/src/animdata.c, src/game/initanitable.c: the fork's intptr_t tables and
  portAnimHeadersConvert beside upstream's int32_t mod layout
- src/snd.h: the fork's width guard kept; upstream's UINTPTR_MAX form dropped
  (same meaning)

## Built by both sides, lost until put back, or unsure

- src/game/propobj.c rocket/grenade slide: the fork's SLIDE_FRICTION_STEP
  kept; upstream's GRENADE_SLIDE_CADENCE with portDemoCadenceActive(1) not
  taken (decide at the Gameplay stage)
- src/game/objecthandler.c hit pool: the fork's PORT_MODEL_HIT_ENTRIES kept
  over upstream's 4800 (MODELHITENTRIES_LEN); upstream's dry-pool log line
  kept
- src/game/dyn.c portDynAuditFrameEnd: the fork's pool report
  (portDynFrameEnd) kept; upstream's audit of a split frame's halves and of
  its sub arena (sPortFirstEnd, sPortSub, sPortStageHold) is not in it
- port/src/port_mission_clock.c (the fork's mission timer, moved out of
  gunfire.c): upstream's timer changes are not in it (the mm:ss.cc format with
  a dot cell; portRegimeCount() == 1 in portMissionTimerShown)
- port/src/port_sight.c (the fork's sight): upstream's changes are not in it
  (portSeatCrosshairColor in place of portPlayerCrosshairColor; the Co-Op HUD
  scale on the sight and the plus)
- src/game/gunfire.c gunDrawSight: upstream's match-over return carried in; it
  also hides the fork's ADS reticles at a multiplayer match's end
- src/game/gunfire.c: at 32 bits the four render-data templates are upstream's
  portRenderDataDefault, not the fork's word copies (unchecked that the values
  are the same)
- src/game/bondview2.c Damage Cooldown (FORK-143): the player count passed is
  portMultiRegime() ? 2 : 1, after upstream's change of the original test
- src/game/bondview.h: the hand's 32-bit layout is a hybrid (the fork's
  console words), a choice to confirm when the achievements build is made
- ~~port/fast3d/gfx_cc_glsl.cpp (upstream's new home of the shader text; LOST
  until put back): FORK-050 MSDF text sampling (opt_msdf, the four msdf0
  lines); GE_SHADER_BORDER for the browser and tvOS (FORK-123/130:
  midasWebSamplerSource, BORDER_PARAM/BORDER_ARG/WEB_BORDER0/1); precision
  highp float under __EMSCRIPTEN__ and tvOS (TV-002), also in the retained
  twin's vertex shader; float(three_point_filter) in mix() for GLSL ES~~
  Put back by Task 5 (`fdb9d356`); the browser's and Apple TV's text was
  not compiled
- ~~port/fast3d/gfx_opengl.cpp: ge_mip_active (FORK-052 font-mask mips, FORK-011
  icon LOD bias, FORK-053 HD pack mips), gfx_ge_dec_window (FORK-077) and
  gfx_ge_xray (FORK-110) are read here and set by nothing until gfx_pc's side
  is put back~~ Set again by Task 5 (`fdb9d356`): the fork's kind goes
  beside upstream's new mip argument of the sampler call
- port/fast3d/gfx_opengl.cpp: bloom mirror draws through two wrappers
  (gfx_opengl_bloom_begin_stream/_end_stream) because of upstream's stream
  ring; the direct fix is one line in gfx_bloom.inl
- port/fast3d/gfx_opengl.cpp: upstream's gfx_opengl_present_rect blits to
  framebuffer 0; with the fork's HDR Output the frame is a float target, so
  per-player windows with HDR on are probably wrong (unchecked)
- ~~port/fast3d/hd_texture_import.inl is included by nothing now and calls
  set_sampler_parameters with four arguments~~ Included by gfx_texture.inl
  again, with five arguments (Task 5, `fdb9d356`)
- port/src/audio_pc.c (LOST until put back): the browser's audio
  (../web/audio_config.h, ../web/audio_bridge.inl: portAudioWebPause,
  portAudioWebMetric, portAudioWebUpdateTarget), written against the SDL2
  queue
- port/src/audio_pc.c: portAudioPump and portAudioPumpForce are gone, as
  upstream's; GE_AUDIO_CAPTURE now records the audio thread's wall-clock
  frames, so a run not at 60 fields a second no longer gets one frame a field
  (audit_hit_sound.ps1 and the hit sound probe need a look); port_state.c
  restores game memory while the audio thread may be in alAudioFrame and
  should call portAudioSoftReset() first; the tvOS pause, the sound lock and
  the music export path are rewritten and untested; Rumble Lab's hook now runs
  on the audio thread
- port/src/joy_port.c: the fork's actions (aim_down_sights, suspend_points,
  quicksave, quickload, undo_load, three noclip, two lean, sprint_toggle, ten
  Graphics keys, achievement_challenges) go after upstream's 28 in
  PORT_ACTIONS; in the fork aim_down_sights to undo_load were numbers 21 to
  25; portJoyPortWalkActive and portJoyPortHeld are declared with no
  definition and no caller
- src/game/lv.c: the bench weapon tick now runs after the whole harness pass,
  not between the dual ZMG and spawn-weapon ticks
- port/fast3d/gfx_cc.h: SHADER_OPT_MSDF (fork) and SHADER_OPT_GE_XLU_CUT
  (upstream) were both bit 31; MSDF stays, upstream's moved to bit 27 (never
  stripped: set only with use_alpha); gfx_cc.cpp does not decode
  opt_ge_xlu_cut yet (upstream adds it in a later commit); the fork's
  SHADER_OPT_MSDF setter (s_RectMsdf of the old gfx_pc.cpp) is back in
  gfx_rect.inl since Task 5 (`fdb9d356`)
- src/game/chrai.h / propobj.c: upstream's g_PortWeaponSlots / g_PortHatSlots
  are set at each weaponCreate / hatCreate to the fork's MAX_WEAPON_SLOTS /
  MAX_HAT_SLOTS, so Reinforcements (FORK-081) and Dead Bodies Kept (FORK-114)
  keep their extra slots
- src/game/chrai.h: upstream's PC MAX_PROPS 2048 (mods with over 600 objects)
  is in the TARGET_N64 branch and not in effect; the fork's pool is 600 plus
  its shares (PORT_PROPS_STOCK)
- src/game/dyn.c: upstream's portTickGuard calls (spare arena, netplay split
  frames) are in the fork's N64 #else branches of the four allocators and
  never run; FORK-146's portDynAllocate replaces them; split frames unchecked
- src/game/bg.c GE_ROOM_AUDIT: upstream moved the block to
  port/src/harness_roomaudit.c with ROOMAUDIT_MAX_ROOMS 512 (the fork had
  MAXROOMCOUNT)
- port/src/headless_stubs.c: the fork's ten stubs that duplicated upstream's
  were removed
- ~~puff(): the fork's port/fast3d/third_party/puff/puff.c and upstream's
  port/src/port_puff.c are the same routine; only upstream's is built~~
  Wrong, and settled in Task 9 (`d2fc1dbe`): they take four arguments and
  five, the fork's is built and upstream's is left out (below)
- port/fast3d/gbiex_compat.h: the fork's G_HITMARKER_EXT, G_HUD_VECTOR_EXT and
  G_WEAPON_EXPORT_EXT (0x4d-0x4f) met upstream's G_HUDSCALE_EXT,
  G_RECTDEPTH_EXT and G_RECTSHIFT_EXT at the same numbers; the fork's are
  0x70-0x72 now (emitters in port_hud.c, port_weapon_export.c, gunfire.c;
  test_hud_vector.inl). Their handlers are back in gfx_interp.inl since
  Task 5 (`fdb9d356`). Found by the file select stopping on "Unknown GBI
  opcode 0x3f"

## Added by Task 5

Kept while the fork's window, renderer and video changes were put back
(`fdb9d356`, 2026-12-27). Several are judgments a helper made where
upstream had changed the code around a fork change.

- port/fast3d/gfx_geometry.inl: the fork's eye-space positions are
  multiplied by upstream's s_GeVtxScale (1 by default), as upstream's own
  are
- port/fast3d/gfx_rect.inl mip_filter: keeps upstream's font-glyph and
  !xlu_mask terms with the fork's text, icon and HD terms; the fork's
  hd_minify also takes !xlu_mask, which the fork never had
- port/fast3d/gfx_rect.inl: one rectangle can be both upstream's player-font
  glyph and the fork's MSDF glyph; which wins is not decided
- port/fast3d/gfx_texture.inl: upstream's player-font branch returns before
  the fork's open-font and Enhanced glyph blocks, so it wins for the same
  glyph
- port/fast3d/gfx_dxlu.inl: upstream's bound-texture record carries the
  fork's mip kind (a byte, not upstream's bool); the two resets of the
  decal window are not in upstream's new early branch (no triangles, only
  rims)
- port/fast3d/gfx_pc.cpp: with player windows the fork's icon-stage
  blanking (gfx_present_or_blank) is not reached
- port/fast3d/gfx_tri.inl: GE_TRIHOIST_CHECK does not compare upstream's
  newer hoisted fields; the seam copy and the text ring keep the fork's
  guard of 32 floats a vertex, and upstream's widest is 56 (a wider one is
  skipped, not overrun)
- port/fast3d/gfx_pc.cpp and gfx_tri.inl: two fill estimates, upstream's
  ge_hw_fill_wanted and the fork's s_GeHwLoadFill; the triangle path tests
  the fork's outside and upstream's inside
- port/src/video.c: skip_intro and hdr_paper_white are read and written by
  both sides; upstream's table takes each key before the fork's reader
  (FORK-121, FORK-082) sees it. One side must own each; Task 8 left
  both, and Skip Intro's page is the owner's to say (UPS-007 at the latest)
- port/src/video.c: upstream's hd_font beside the fork's font_style and
  text_antialiasing, two font systems with no key in common
- port/src/video_thread.c: the render thread is given to two stall watches
  on Windows, the fork's portStallWatchThread and upstream's
  portCrashNoteRenderThread; Task 7 kept both, so a stall with the tasks
  frozen prints the render thread twice
- port/src/video.c (macOS): upstream's videoDrawableToWindowUnits and then
  the fork's videoMacWindowPoints both turn the drawable into window units
- port/src/video.c (tvOS): upstream's gyro rule runs before the fork's
  "never block Auto-Aim on an Apple TV"; move the tvOS test above it if the
  fork's was meant to win
- port/src/video_thread.c (Apple): videoMacSystemExercise still uses
  SDL_SysWMinfo, which SDL3 lacks; a Uint32 holds SDL3's 64-bit window flags
- port/fast3d/gfx_sdl3.cpp (macOS): fullscreen goes through upstream's
  emulated-borderless path so that the fork's green-button code still sees
  its own changes; SDL_SyncWindow added in three places; two caches of the
  drawable's size (upstream's pub_* and the fork's mac_*). None of it was
  compiled
- port/fast3d/gfx_sdl3.cpp: high pixel density is asked for on every
  platform now (upstream's), where the fork asked on macOS only; a
  screenshot's row padding is not zeroed; GE_WINDOW_HIDDEN hides on Linux
  too; with renderer=gpu a weapon icon capture reaches no icon worker
- tools/pose_lab and tools/rumble_lab: their panels still call the SDL2
  interface backend on the event gfx_sdl3.cpp hands them (the plan's second
  download)
- port/src/port_pending.c: upstream's five view-layout stand-ins give the
  baseline's values, not 0 (the stage's record says why); upstream's Co-Op
  commit deletes them
- For UPS-003, port/fast3d/gfx_interp.inl: three fork changes assume
  display-list words as wide as a pointer, and upstream's Gwords are 32 bits
  on every host; PORT_IS_HOST_ADDR is upstream's window now. Nothing
  changes at 32 bits

## Added by Tasks 6 to 8

Kept while the fork's input, start-up, save and menu changes were put back
(`cc0e0850`, 2026-12-27). Most are a helper's note where upstream had
changed the code around a fork change, or where both sides now do one job.

- port/src/input_padfx.c and input_pending.c: upstream's DualSense trigger
  effects and trigger rumble (padN_adaptive_triggers, padN_trigger_rumble,
  portInputWeaponFired; stand-ins at this commit) and the fork's Adaptive
  Triggers and Reload Feel (FORK-127, port_trigger_sdl.c) do one job; which
  drives a pad is settled at UPS-006
- port/src/input_pc.c: the fork's s_PadRumbleUntil is not cleared by
  upstream's hush when the window loses focus
- port/src/input_pc.c (tvOS, not compiled): SDL_GAMEPAD_BUTTON_EAST is
  taken as the Siri Remote's Menu, unsure; portTvosAppEvent hands SDL3's
  event numbers to port_tvos.m, which is still SDL2; port_tvos_remote.h
  still includes SDL.h; the order of the remote's keys against
  portTvosRemoteKey is unsure
- port/src/input_mouse.c (macOS, not compiled): the wheel's sign under SDL3
  is unsure
- port/src/input_kbm.c: the fork's suspend-menu keys are read before
  upstream's test of which keyboard owns a player
- port/src/input_pc.c: the fork's browser guard around s_FreeDelta
  (input_pc.c#13) is not placed; upstream's input_mouse.c reads the
  variable in every build
- port/src/input_assign.c, input_raphnet.c: upstream's own code reads `s`
  in inputEntryLevel and `c` in inputRaphnetRecheck before they are set, as
  in `9b25caee`
- For UPS-003, port/src/crash_handlers.c and main.c: 28 fork changes to
  the crash handler's Win64 lines are parked; the file has two 64-bit
  stack walks and two families of address types side by side
- port/src/crash_handlers.c: a helper reads upstream's watchdog as ending
  GE_STALLTEST=exit after ten seconds with status 0 and no report, where
  the fork's comment expects status 3 (not run); a stall with the game's
  tasks frozen prints the render thread twice
- port/src/crash_report.c (178, 194, 591) and crash_handlers.c: upstream's
  report text names ProjectMidas.exe and ProjectMidas.syms; the fork's
  game is IronSights.exe
- port/src/main.c: upstream's early return for GE_ROOT skips the fork's
  making of the macOS and tvOS root; the fork's `#ifndef _WIN64` now wraps
  upstream's signal() calls; the fork's reset at a stage load (main.c#36)
  also resets upstream's lastLoad and loading; Sentry's chaining after
  upstream's sigaction handlers on POSIX is unchecked
- For UPS-003, src/game/objecthandler_2.c: the fork's 64-bit model path
  and upstream's are both there and would convert a model twice at 64
  bits; four fork changes were placed beside upstream's 64-bit branch by
  judgment (lines 433 to 481)
- For UPS-003, src/game/front.c: five of the fork's pointer types are
  parked (ptr_menu_videobuffer, frontPrintText, both forms of
  display_aligned_white_text_to_screen,
  frontGetPlayersFavoriteWeaponInHand); front.h and menu_internal.h keep
  upstream's s32
- src/game/front.c: the fork's pointer hit test of Rare's Erase prompt
  (port_erase_box) is dead code since upstream's own Erase dialog; remove
  it or move it to the dialog with the menus (UPS-007)
- port/src/harness_launch.c: GE_MENU takes upstream's letters (kticks,
  wbrief) and the fork's (k007); the fork's block also runs for
  upstream's; front.c#242 is marked carried in the ledger and is not in
  this file
- port/src/port_settings_reset.c, port_watchpages.c: the three held
  findings wait for upstream's Menus commit (UPS-007), which brings the
  option rows of the Tweaks and Fixes pages; Skip Intro's page is the
  owner's to say
- port/src/port_save_guard.c: a damaged save is reported in the log only;
  a midas.sav that is missing while its .bak exists is not restored
- web/src/backup.ts, persistent-files.ts: the browser's backup still
  names eeprom.bin only (UPS-004)
- src/game/ups_menus.h: what upstream's front.c and options.c share with
  the carried menus; it goes when the carried files go
- ~~scripts/port/test_save_widths.sh, test_inputrec_headless.sh: fail to
  link against upstream's save and input code~~ Both pass since Task 10
  (`d2fc1dbe`), with stand-ins

## Added by Tasks 9 to 12

Kept while the fork's own SDL2 files moved to SDL3 and the stage was
verified (2026-12-28). A line with a stage's name waits for that stage.

- CMakeLists.txt: `port/src/port_puff.c`, upstream's second `puff()`
  (five arguments; no caller in upstream's 1.1.0 at any commit), is left
  out of the video build, and the fork's `puff.c` is built again: the
  fork's PNG, pack and update readers call it with four arguments, and
  the ROM setup window crashed on upstream's. A later upstream caller of
  its own must be given another name first
- port/fast3d/save_transfer.cpp, port/src/port_rom_setup*.cpp,
  port_update_*.c: the Mac and Linux branches were moved to SDL3 by
  reading and never compiled (UPS-004); a helper was unsure of the drop
  event's file pointer lifetime, the blend mode `SDL_CreateSurface` gives
  a new surface, and `SDL_getenv` where the C library's was used
- port/src/port_baked_trace.c: the bake's sort is the C library's `qsort`
  off Apple, since SDL3's `SDL_qsort` is SDL's own code and not the
  platform's
- CMakeLists.txt, tools/rumble_lab/rumble_lab.cmake: the non-Windows
  branches still name SDL2 (UPS-004); Rumble Lab was moved by reading
  and not built
- scripts/port/bench/stock.py: a build of a commit from before the merge
  takes SDL2 and one from after takes SDL3, the second from the image's
  folder or the checkout's `third_party`; the `goldeneye` image was not
  rebuilt with its SDL3 step
- scripts/port/compare_win32.py, the release workflow,
  scripts/port/release_inputs.py and the Windows x64 row of README.md
  still name SDL2 (UPS-003 for x64, the landing for the workflow);
  package_windows.py, package_release.ps1 and START-HERE.txt name SDL3
- scripts/port/gen_softreset_ranges.py (upstream's post-link tool) fails
  a link on an object from a folder it does not know; it knows
  tools/pose_lab and tools/rumble_lab now. A new source folder needs a
  line there
- src/game/ups_menus_front.c, ups_menus_options.c: 61 tentative
  definitions upstream's front.c and options.c also have are `extern`
  now, and port_pending.c's `g_portWatchPage` gave way to the carried
  one; a sanitizer build (`-fno-common`) did not link before. The carried
  file still holds a dead duplicate of the file-select enum
- port/src/port_pending.c: `g_portCoopWatchArm` has a stand-in; upstream
  left it out and its Windows build drops the read as dead code (UPS-009
  deletes the file's Co-Op lines)
- port/src/input_internal.h: upstream's 28 actions keep their numbers and
  the fork's follow (ADS 28, noclip 33 to 35, lean 36 and 37;
  `PORTACT_COUNT` 49). `midas.ini` keeps binds by name; an input
  recording from before the merge names actions by number and replays a
  fork action as another. None is committed
- src/game/bondview2.c, the 32-bit respawn walk: upstream 1.1.0 steps past
  WATCH and CREDITS records by their own size at 32 bits, which the
  owner's decision of 2026-11-20 had left as the console's fixed step;
  `test_lp64_typed_respawn.c` expects one item added now. The comment at
  lines 13915 to 13917 and FORK-089's record describe the old walk: the
  owner's to say whether upstream's stays
- port/src/port_textures.c line 1491 calls `strpbrk`, which
  `include/string.h` does not declare (an `int` return at 64 bits;
  upstream's release still lacks it); line 1243 and the generated
  `device_icons.inc` have `/*` inside a comment. UPS-003
- Harnesses that wait for a stage: `test_tvos_menu_rows.py` (the watch's
  Port Options has two rows until UPS-007); `test_web_logo.py` (UPS-004);
  `test_abi_probe.sh`, `test_gfx_digest.sh`, `test_romconv.sh` and the
  64-bit halves of `test_buffers.sh`, `test_dyn.sh`, `test_ads.sh`,
  `test_lp64_address.sh`, `test_lp64_compare.sh` and
  `test_lp64_typed_reads.sh` (UPS-003)
- port/src/port_gfx_digest.cpp, the comparison build's wrapper, lacks
  upstream's five new renderer entries and the `mip` argument; adding
  them changes every digest, so it is the owner's to say (UPS-003)
- scripts/port/test_save_widths.c tests the `eeprom.bin` write path
  behind stand-ins; `midas.sav` has `test_save_guard.sh` and no width
  test
- scripts/port/test_startup_stamp.c: its stand-in takes `s32` where the
  fork's took pointers, as upstream's front.h declares; it returns to
  pointers with the parked types (UPS-003)
- port/src/audio_pc.c: upstream mixes sound on a thread of its own at the
  clock's pace, so `GE_AUDIO_CAPTURE` in an unpaced run (a benchmark's)
  records the run's seconds and not its frames: 8 seconds where `main`'s
  game records 63. Record sound from a paced run (`maxfps=60`)
- The four-player benchmark route (`temple-4p`) is not like for like: the
  branch draws one player and three "PRESS START" quarters until
  upstream's multiplayer arrives (UPS-009 and after)
- A hidden window costs less under SDL3: the buffer swap and the event
  pump took 3.5 ms a frame in `main`'s profile and 1.1 in the branch's.
  Unpaced frame rates of the two builds do not compare; the render and
  game times do
- With a `midas.ini` in the folder and `GE_WINDOW=1280x720`, `main`'s game
  built by `stock.py` opened a borderless 1920x1081 window where the
  branch's opened 1280x720; not traced

## Added by the driven play

- port/src/romfile_model.c, src/game/objecthandler_2.c: both sides had
  repaired the menu models' inline pictures; upstream's repair, in the
  game, is the one kept and the fork's, in the converter, is removed.
  FORK-018's text on `main` still describes the fork's
- scripts/port/embed_state_layout.py: a static that points at host memory
  in a file the suspend image saves must be cut from it (`SKIP_SYMBOL`).
  Upstream's later commits add state to `bg.c`, `chr.c` and their like:
  after each stage, search the diff of the saved files for `malloc`,
  `calloc`, `realloc` and `strdup`, and run `audit_states.ps1`
- port/src/audio_pc.c: anything that reads or writes the sound library's
  state from the game thread holds the sound frame's lock while upstream's
  sound thread runs (`portAudioStateBarrier` for the suspend points)
- CMakeLists.txt: upstream gives every C file an `-include`; a target's
  own `-include` must be one `SHELL:` item or CMake drops the option
- Code under a switch the branch's ordinary tree never sets
  (`GE_RETROACHIEVEMENTS`, and likely `GE_POSE_LAB`'s and the update
  test's) is not compiled by it: build one tree with each switch at the
  end of a stage
- `embed_state_layout.py`'s `PORT` list still names `audio_stubs.c`, which
  upstream removed; harmless, to tidy with the 64-bit stage

## Added by the owner's play

- Closed on 2026-12-30: the original game's behaviour, the same on `main`
  ([UPS-005's Task 8](upstream_1_1_0_ups_005.md#task-8-done)). It had been
  an open fault, to trace before the branch lands: after a switch from full
  screen to a window and back, the watch-raise animation at a pause felt
  about twice as fast (the owner, 2026-12-28, build 1368). Not known
  whether `main`'s game does it. The play's log shows frames after the
  switch on which the pacer waited 0.0 ms; the stage plan's last block
  has what is known. Compare both games with the switch made at a pause
  and in play, in a visible run when the owner frees the machine
- A suspend save or load stalls a frame for a third to two thirds of a
  second, and the sound's ten-second line then reports a low drain rate
  ("WRONG RATE"); check on `main`'s game whether its line does the same
  before treating it as the branch's

## Closed on 2027-01-01

Every line above was read again beside `main` after the landing (`31fb29f5`),
and this page is closed. What was still open was mended, or is listed under
"Known and left" in [FORK-150](../../fork_changes/FORK-150.md): Player
Windows in Co-Op and the prop pool for mods. The grenade slide is upstream's
(owner decision, 2027-01-01). Mended: the Co-Op
size of the sight and its colour by seat, HDR Output with Player Windows, and
the names in the crash report. The mission clock stays the fork's: solo only,
with its own format. Player Windows' frame for each match view was checked in
a hidden run of Temple with two players.
