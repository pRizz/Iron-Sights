/* Temporary: stand-ins for features the next commits of this series add. They do nothing, so that
 * every commit links and runs. The commit that adds a feature takes its stand-ins out. */
#include <ultra64.h>
#include "bondtypes.h"
#include "bondconstants.h"
#include "bg.h"
#include "stan.h"
#include "chrai.h"
#include "port_game.h"
#include <os_extension.h>
#include "port_util.h"
#include "cartconst.h"
#include <assets/oddtextures.h>
#include "assets/image_externs.h"
#include <bondgame.h>
#include <bondconstants.h>
#include <boss.h>
#include <fr.h>
#include "language.h"
#include <joy.h>
#include <music.h>
#include <random.h>
#include <snd.h>
#include <macro.h>
#include "bondview.h"
#include "chr.h"
#include "chr_b.h"
#include "chraction.h"
#include "cheat.h"
#include "chrobjdata.h"
#include "file2.h"
#include "debugmenu_handler.h"
#include "gun.h"
#include "propobj.h"
#include "romdata_cdata.h"
#include "front.h"
#include "image_bank.h"
#include "lv.h"
#include "initanitable.h"
#include "mp_weapon.h"
#include "math_floor.h"
#include "objective_status.h"
#include "player.h"
#include "spectrum.h"
#include "textrelated.h"
#include "blood_animation.h"
#include "game/othermodemicrocode.h"
#include "game/bondwalk2.h"
#include "game/file2.h"
#include "objecthandler.h"
#include "dyn.h"
#include "assets/obseg/text/LtitleE.h"
#include "romdata.h"
#include "matrixmath.h"
#include "title.h"
#include <assets/font_dl.h>
#include "image.h"
#include "ob.h"
#include "gbi_extension.h"
#include "model.h"
#include "port_mpstats.h"
#include "menu_internal.h"
#include <memp.h>
#include "unk_092E50.h"
#include "boss.h"
#include <bondinv.h>
#include "frametiming.h"
#include "mpmenu.h"
#include "mp_music.h"
#include "file.h"
#include "assets/obseg/text/LmpmenuE.h"
#include "fr.h"
#include "assets/obseg/text/LoptionE.h"
#include "assets/obseg/text/LmiscE.h"
#include <bondtypes.h>
#include "snd.h"
#include "music.h"
#include "vi.h"
#include "loadobjectmodel.h"
#include "bondinv.h"
#include "othermodemicrocode.h"
#include "bondwalk2.h"
#include "port_soundtrack.h"

/* port/src/game_modes.c */
Gfx * portModeRender(Gfx *gdl) { return gdl; }
s32 portModeActive(void) { return 0; }
s32 portModeCtfCarrying(s32 seat) { return 0; }
s32 portModeCtfFlagRgb(u32 *rgb) { return 0; }
s32 portModeCtfFlagSwing(void) { return 0; }
s32 portModeCtfHandFlag(ModelRenderData *rd, Mtxf *gun) { return 0; }
s32 portModeCtfKnife(void) { return 0; }
s32 portModeCtfKnifeGone(void) { return 0; }
s32 portModeCtfNoTrigger(void) { return 0; }
s32 portModeFlagWeapon(void) { return 0; }
s32 portModePoints(s32 seat) { return 0; }
s32 portModeRadar(s32 k, coord3d *pos, u32 *rgb, s32 *skip) { return 0; }
/* UPS-003 (FORK-148): -1, not upstream's 0. bondview.c's bondviewGetRandomSpawnPadIndex takes a
 * result of 0 or more as a team's own start pad, so 0 put every multiplayer player on start pad 0, one
 * inside another (the play harness's strafe-temple-2p could not move). -1 is what the finished
 * function gives outside Capture the Flag. Upstream's Multiplayer commit deletes this line. */
s32 portModeSpawnPad(s32 seat) { return -1; }
/* UPS-007 (FORK-148): 1, not upstream's 0. front.c's check_if_mp_stage_unlocked asks it whether the
 * scenario can be played in an arena, and 0 locked every arena of the grid. 1 is what the finished
 * function gives for the scenarios there are now. */
s32 portModeStageOk(s32 stage, s32 scen) { return 1; }
u32 portModeModelShade(const Model *model, u32 fog, u32 *keep) { return 0; }
void portModeCtfGunShade(rgba_u8 *shade) { }
void portModeStageDraw(void) { }
void portModeStageStart(void) { }
void portModeTick(void) { }

/* UPS-008 (FORK-148), the fork's own stand-in: 1 for a scenario whose code a later commit brings, Co-Op
 * and the four modes above. front.c's scenario list draws such a row gray and never picks it, and asks
 * before it reads mp_player_counts, which has no rows for them yet. UPS-009 takes Co-Op out of it;
 * UPS-010 deletes it with its two calls. */
s32 portScenPending(s32 scen) { return scen == SCENARIO_COOP || scen >= SCENARIO_SWOPNPOP; }

/* port/src/game_overhead_names.c */
Gfx * portOverheadNamesRender(Gfx *gdl) { return gdl; }

/* port/src/game_swop.c */
void portSwopStageStart(void) { }
void portSwopTick(void) { }

/* port/src/game_viewlayout.c */
/* UPS-002 (FORK-148): 1, not upstream's 0. video.c portWideFactor multiplies the 3D's width by it, and
 * 0 drew every 3D scene as horizontal bands (the cast intro and each mission). 1 is what the finished
 * function gives outside Co-Op. */
f32 portCoopPartShape(void) { return 1.0f; }
s32 portCoopFullViews(void) { return 0; }
s32 portCoopHudPivotX(s32 right) { return 0; }
s32 portCoopHudScaleOn(void) { return 0; }
/* UPS-002 (FORK-148): upstream's stand-ins for these four returned 0, so its Core commit draws no
 * mission at all (lv.c loops over portPassPlayerCount()). Until its Co-Op commit brings the real ones
 * they give what the baseline asked at these places, getPlayerCount() and get_cur_playernum(), so
 * that a mission can be drawn and checked on the branch. Upstream's commit deletes these lines. */
s32 portPassPlayerCount(void) { return getPlayerCount(); }
s32 portSplitCell(s32 player, s32 *x, s32 *y, s32 *w, s32 *h) { return 0; }
s32 portSplitRect(s32 player, f32 r[4]) { return 0; }
s32 portViewPlayerCount(void) { return getPlayerCount(); }
s32 portViewSlot(void) { return get_cur_playernum(); }
s32 portViewSlotCount(void) { return getPlayerCount(); }
void portCoopCutsceneOwnerFirst(void) { }
void portSplitAnimTick(void) { }

/* port/src/level_mirror.c */
s32 g_portLevelMirror;
s32 g_portLevelMirrorMatch;
s32 portLevelMirrorWanted(void) { return 0; }
void portLevelMirrorBg(s32 nrooms) { }
void portLevelMirrorBgUndo(void) { }
void portLevelMirrorCheck(void) { }
void portLevelMirrorPads(void) { }
void portLevelMirrorStan(void *prefix) { }
void portLevelMirrorVtx(u8 *vtx, s32 nvtx) { }

/* port/src/menu_coopwatch.c */
Gfx * portCoopPausedBanner(Gfx *gdl) { return gdl; }
Gfx * portCoopWatchDraw(Gfx *gdl) { return gdl; }
s32 portCoopWatchUp(void) { return 0; }
s32 portModernWatchActive(void) { return 0; }
void portCoopMissionLost(void) { }
/* Iron Sights (FORK-148): upstream's stand-ins leave this one out, and its Windows build drops the
 * read in bondview2.c as dead code; a build that keeps it (the headless sanitizer one) did not link.
 * It goes with this file at upstream's Co-Op commit, which defines it in menu_coopwatch.c. */
f32 g_portCoopWatchArm[MAX_PLAYER_COUNT];
void portCoopWatchArmStep(s32 pn) { }
void portCoopWatchOpen(f32 *sx, f32 *sy) { }
void portCoopWatchTick(s32 pn) { }

/* port/src/menu_mpcheats.c */
Gfx * portMpCheatsDraw(Gfx *DL) { return DL; }
s32 portCheatStageIndex(s32 cheat) { return 0; }
s32 port_cheat_rows;
s8 port_cheat_row_locked[CHEAT_INVALID];
void portCheatLayoutFromCart(void) { }
void portMpCheatsTick(s32 press, s32 wheel, s32 dpx, s32 dpy) { }

/* port/src/menu_mpsetup.c: the lists, the limits and the teams are the fork's own until it arrives
 * (src/game/ups_menus_mpsetup.c, FORK-148) */
s32 port_mp_team_count;
s32 port_mp_team_random[MAX_PLAYER_COUNT];
/* UPS-007 (FORK-148): the finished function's colours, not upstream's 0, which drew the radar's team
 * marks black: red, blue, green, gold; kind 0 light, 1 strong, 2 pure. */
u32 portMpTeamRGB(s32 team, s32 kind)
{
    static const u32 rgb[4][3] = {
        { 0xFF7777, 0xFF0000, 0xFF0000 },
        { 0x8888FF, 0x2828FF, 0x0000FF },
        { 0x77FF77, 0x00D000, 0x00FF00 },
        { 0xFFD860, 0xFFC000, 0xFFC000 },
    };

    return rgb[team & 3][(kind < 0 || kind > 2) ? 0 : kind];
}
void portMpSetHarness(void) { }
void portMpTeamPicksFromSides(void) { }
void portMpTeamsRoll(s32 present) { }

/* port/src/port_mpcheats.c */
s32 portFixBodyHeight(void) { return 0; }
s32 portMpCheatDmOff(s32 id) { return 0; }
s32 portMpCheatOn(s32 id) { return 0; }
s32 portMpCheatOptionGet(const char *key, s32 *out) { return 0; }
s32 portMpCheatOptionSet(const char *key, s32 v) { return 0; }
void portMpCheatLogLine(char *buf, s32 n) { }

/* port/src/port_soundtrack.c */
const char * portSoundtrackRowHelp(s32 bind) { return (void *) ""; }
const char * portSoundtrackRowLabel(s32 bind) { return (void *) ""; }
const char * portSoundtrackRowValue(s32 bind, s32 *on) { return (void *) ""; }
s32 portSoundtrackOrderNth(s32 n) { return 0; }
s32 portSoundtrackRowDisabled(s32 bind) { return 0; }
s32 portSoundtrackTracks(void) { return 0; }
void portSoundtrackHarness(const char *s) { }
void portSoundtrackHover(s32 track) { }
void portSoundtrackLogList(void) { }
void portSoundtrackRowStep(s32 bind, s32 dir) { }
