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
- port/fast3d/gfx_cc_glsl.cpp (upstream's new home of the shader text; LOST
  until put back): FORK-050 MSDF text sampling (opt_msdf, the four msdf0
  lines); GE_SHADER_BORDER for the browser and tvOS (FORK-123/130:
  midasWebSamplerSource, BORDER_PARAM/BORDER_ARG/WEB_BORDER0/1); precision
  highp float under __EMSCRIPTEN__ and tvOS (TV-002), also in the retained
  twin's vertex shader; float(three_point_filter) in mix() for GLSL ES
- port/fast3d/gfx_opengl.cpp: ge_mip_active (FORK-052 font-mask mips, FORK-011
  icon LOD bias, FORK-053 HD pack mips), gfx_ge_dec_window (FORK-077) and
  gfx_ge_xray (FORK-110) are read here and set by nothing until gfx_pc's side
  is put back
- port/fast3d/gfx_opengl.cpp: bloom mirror draws through two wrappers
  (gfx_opengl_bloom_begin_stream/_end_stream) because of upstream's stream
  ring; the direct fix is one line in gfx_bloom.inl
- port/fast3d/gfx_opengl.cpp: upstream's gfx_opengl_present_rect blits to
  framebuffer 0; with the fork's HDR Output the frame is a float target, so
  per-player windows with HDR on are probably wrong (unchecked)
- port/fast3d/hd_texture_import.inl is included by nothing now and calls
  set_sampler_parameters with four arguments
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
  SHADER_OPT_MSDF setter (s_RectMsdf of the old gfx_pc.cpp) is not in the .inl
  files yet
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
- puff(): the fork's port/fast3d/third_party/puff/puff.c (the open font atlas)
  and upstream's port/src/port_puff.c are the same routine; only upstream's is
  built; which copy stays is to be settled (the fork's file and its baseline
  line remain)
- port/fast3d/gbiex_compat.h: the fork's G_HITMARKER_EXT, G_HUD_VECTOR_EXT and
  G_WEAPON_EXPORT_EXT (0x4d-0x4f) met upstream's G_HUDSCALE_EXT,
  G_RECTDEPTH_EXT and G_RECTSHIFT_EXT at the same numbers; the fork's are
  0x70-0x72 now (emitters in port_hud.c, port_weapon_export.c, gunfire.c;
  test_hud_vector.inl); upstream's interpreter steps over them until their
  handlers are back (Task 5). Found by the file select stopping on "Unknown
  GBI opcode 0x3f"
