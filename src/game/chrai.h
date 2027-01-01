#ifndef _CHRAI_H_
#define _CHRAI_H_
#include <ultra64.h>

#include <bondtypes.h>

#define CHRAI_TICKRATE_F 60.0f

/* LP64-002: a script operand the interpreter reads as signed (tvcmd.time,
 * an intptr_t). The tables write negative values as unsigned hex literals
 * such as 0xFFFFFE00, which would zero-extend into a 64-bit element; going
 * through s32 sign-extends them and leaves the 32-bit bytes unchanged. */
#define MONSIGNED(v) ((uintptr_t) (intptr_t) (s32) (v))

/*
Stop Scolling:
00000000
Sets both scroll timers to zero
*/
#define MONSTOPSCROLL() 0x0
/*
Horizontal Scroll:
00000001	xxxxxxxx	tttttttt
[x] 'width' value like in image mapping to shift the image; short hex percent
[t]ime the move occurs in
*/
#define MONHORZSCROLL(x,t) 0x1, MONSIGNED(x), t
/*
Vertical Scroll:
00000002	yyyyyyyy	tttttttt
[y] 'height' value like in image mapping to shift image; short hex percent
[t]ime the move occurs in
*/
#define MONVERTSCROLL(y,t) 0x2, MONSIGNED(y), t
/*
Horizontal Scroll Nonadditive:
00000003	xxxxxxxx	tttttttt
[x] 'width' value shifting the image from original position; short hex percent
[t]ime the move occurs in
*/
#define MONHORZSCROLLNA(x,t) 0x3, MONSIGNED(x), t
/*
Vertical Scroll Nonadditive:
00000004	yyyyyyyy	tttttttt
[y] 'height' value shifting the image from original position; short hex percent
[t]ime the move occurs in
*/
#define MONVERTSCROLLNA(y,t) 0x4, MONSIGNED(y), t
/*
Zoom Width:
00000005	xxxxxxxx	tttttttt
[x] zoom factor as a short hex percentage
[t]ime for complete zoom
*/
#define MONZOOMWIDTH(x,t) 0x5, MONSIGNED(x), t
/*
Zoom Height:
00000006	yyyyyyyy	tttttttt
[x] zoom factor as a short hex percentage
[t]ime for complete zoom
*/
#define MONZOOMHEIGHT(y,t) 0x6, MONSIGNED(y), t

#define MONZOOMSQUARE(w,t) MONZOOMWIDTH(w, t), MONZOOMHEIGHT(w, t)

/*
Use image:
00000007	000000xx
xx is image number in global image list, starting with 0=BOND
*/
#define MONUSEIMAGE(x) 0x7, x
/*
Hold for Time:
00000008	tttttttt
[t]ime to hold; necessary to break loops, like the 03 action command
*/
#define MONHOLDTIME(t) 0x8, MONSIGNED(t)
/*
Jump to Routine:
00000009	pppppppp
[p]ointer to another animation routine where processing resumes
*/
#define MONJUMPTO(p) 0x9, (uintptr_t) (p)
/*
Jump on Chance:
0000000A	pppppppp	0000xxxx
[p]ointer to another animation routine where processing resumes
[x] value to test against a random value.  Jump if rand < xxxx
*/
#define MONJUMPCHANCE(p,x) 0xA, (uintptr_t) (p), x
/*
Loop:
0000000B
restarts group from the beginning of the current animation
*/
#define MONLOOP() 0xB
/*
Stop Animation:
0000000C
Unconditionally stops the animation using the S1 flag.
*/
#define MONSTOPANIM() 0xC
/*
RGBA:
0000000D	RRGGBBAA	tttttttt
New [R]ed, [G]reen, [B]lue, and [A]lpha components
[t]ime for complete transition
*/
#define MONRGBA(rgba, t) 0xD, rgba, t
/*
Set Rotation:
0000000E	rrrrrrrr
set image [r]otation; 0x2000 rotates 360 degrees
primarily used to reset rotation to 0
*/
#define MONSETROTATION(r) 0xE, MONSIGNED(r)
/*
Rotate Image:
0000000F	rrrr.rrrr
[r]otate image incrementally rrrr.rrrr%;
0x2000 rotates approximately 45 degrees, 0x1555 to mimic a clock
*/
#define MONROTATEIMAGE(r) 0xF, MONSIGNED(r)

#define COLOR_WHITE 0xFFFFFFFF

#define COLOR_SILVER 0xC8C8C8FF
#define COLOR_MINESHAFT 0x383838FF
#define COLOR_MINESHAFT2 0x323232FF
#define COLOR_MINESHAFT3 0x202020FF
#define COLOR_CODGRAY 0x0A0A0AFF
#define COLOR_GRAY 0x808080FF
#define COLOR_BLACK 0x000000FF

#define COLOR_PERSIANRED 0xC83232FF
#define COLOR_THUNDERBIRD 0xC81414FF
#define COLOR_ALIZARINCRIMSON 0xDC2828FF
#define COLOR_DIESEL 0x280000FF
#define COLOR_LOTUS 0x803838FF
#define COLOR_GOVERNORBAY 0x3232C8FF
#define COLOR_CYPRUS 0x004040FF
#define COLOR_MINSK 0x303080FF

#define COLOR_PESTO 0x808032FF
#define COLOR_VERDUNGREEN 0x404000FF
#define COLOR_APPLE 0x32C832FF
#define COLOR_APPLE2 0x38C838FF
#define COLOR_STRONGGREEN 0x00C800FF
#define COLOR_GREEN 0x0AFF0AFE
#define COLOR_TOMTHUMB 0x406440FF
#define COLOR_SANFELIX 0x0A640AFE
#define COLOR_SEAGREEN 0x308030FF
#define COLOR_GREENKELP 0x1E381EFF
#define COLOR_DARKGREEN 0x0A960AFF
#define COLOR_ALMOSTDARKGREEN 0x0A960AFE
#define COLOR_DARKGREEN2 0x0A780AFF
#define COLOR_DARKERGREEN 0x087808FF
#define COLOR_DEEPFIR 0x003C00FF
#define COLOR_BARELYGREEN 0x00800000
#define COLOR_BARELYGREENOPAQUE 0x008000FF

#define TWO_PERCENT_CHANCE 0x051E
#define TEN_PERCENT_CHANCE 0x1999
#define TWENTY_PERCENT_CHANCE 0x3333
#define FOURTY_PERCENT_CHANCE 0x6666
#define SIXTY_PERCENT_CHANCE 0x9999
#define HUNDRED_PERCENT_CHANCE 0xFFFF

#define SFX_RELATED_LEN 8
#ifdef TARGET_N64
/* PC: an expanded mod places more objects than retail's 600 (Goldfinger's
 * Dam: the 628th object found no prop and its model was never made) - its
 * own code grows the pool in the expansion pak; here memory is free */
#define MAX_PROPS 2048
#else
/* Visual Dead Bodies Kept (FORK-114): the prop pool, the run-time hat slots
 * and the on-screen list are sized for its largest level. A stage uses only
 * its own share: portDeadBodiesStageProps() props are threaded onto the free
 * list (initobjects.c) and portDeadBodiesHatSlots() hat slots are searched,
 * which are Rare's 600 and 10 at Original. port_dead_bodies_game.c asserts
 * these against port_dead_bodies_pools.h. */
#include "port_dead_bodies_pools.h"
/* Reinforcements (FORK-081) add a share of the props, gun records and hat
 * records for each slot they add, the same way: the arrays hold the heaviest
 * level and a stage uses its own share (port_reinforcements_pools.h). */
#include "port_reinforcements_pools.h"
#define MAX_PROPS (PORT_PROPS_STOCK + PORT_DEAD_BODIES_MOST_PROPS + PORT_REINFORCEMENTS_MOST_PROPS)
#endif
#ifdef TARGET_N64
#define PTR_LIST_OBJECT_LOOKUP_INDICES_LEN 512
#else
/* FORK-146: roomGetProps lists each prop near a place once. Upstream 1.1.0
 * stops it at the list's end and leaves the rest out; here the list holds
 * every prop there can be, and the -1, so none is left out. The heaviest
 * level's figure at every level (23 KB): the list is made before a stage knows
 * its Reinforcements share. Whole 16 bytes, as the 32-bit bank does not align
 * what follows. */
#define PTR_LIST_OBJECT_LOOKUP_INDICES_LEN ((MAX_PROPS + 1 + 7) & ~7)
#endif
#define BSS_8007161C_LEN 256
#define BSS_8007161C_DATA_LEN 16
#ifdef TARGET_N64
#define MAX_WEAPON_SLOTS 30
#define WEAPON_SLOTS_LEN MAX_WEAPON_SLOTS
#define MAX_HAT_SLOTS 10
#define HAT_SLOTS_LEN MAX_HAT_SLOTS
#else
#define MAX_WEAPON_SLOTS portReinforcementsWeaponSlots()   /* FORK-081: this stage's */
#define WEAPON_SLOTS_LEN (PORT_WEAPON_SLOTS_STOCK + PORT_REINFORCEMENTS_MOST_GUNS)
#define MAX_HAT_SLOTS (portDeadBodiesHatSlots() + portReinforcementsHatSlots())   /* FORK-114, FORK-081: this stage's */
#define HAT_SLOTS_LEN (PORT_HAT_SLOTS_STOCK + PORT_DEAD_BODIES_MOST_SLOTS + PORT_REINFORCEMENTS_MOST_HATS)
#endif
#define VANILLA_WEAPON_SLOTS 30
#define VANILLA_HAT_SLOTS 10
extern s32 g_PortWeaponSlots;   /* propobj.c: live pool sizes (see above) */
extern s32 g_PortHatSlots;
#define MAX_AMMO_CRATES 20
#define PROJECTILES_ARR_MAX 20
#define PROXIMITYARRMAX 30 /*canonical name for max mines*/
#define EMBEDMENT_ARR_MAX 40
#ifdef TARGET_N64
#define ONSCREEN_PROP_LIST_LEN 500
#else
/* FORK-114: every prop and the list's NULL end. Rare's 500 was already less
 * than the 600 props that chraiUpdateOnscreenPropCount may write. */
#define ONSCREEN_PROP_LIST_LEN (MAX_PROPS + 1)
#endif



/**
 * Getting a match on alloc_lookup_buffers makes it seem
 * the struct is just one continuous array. (or maybe there's no struct....)
*/
struct roomproplistblock
{
    s16 propnums[16];
};

extern struct SetupPtrs g_SetupPtrs;

/* A monitor script command, laid over the script's elements. Moved here from
 * propobj.c (LP64-002) so scripts/port/test_monitor_script.sh drives the same
 * cursor and jump reads as process_monitor_animation_microcode. */
struct tvcmd {
    uintptr_t type;
    intptr_t time; /* signed operand, or the jump target's address */
    uintptr_t arg2;
};

/* The command at the monitor's cursor; offset counts script elements. */
static inline struct tvcmd *monitorScriptCommand(MonitorRecord *mon)
{
    return (struct tvcmd *) &mon->cmdlist[mon->offset];
}

/* The script a MONJUMPTO or MONJUMPCHANCE command continues in. */
static inline uintptr_t *monitorScriptJumpTarget(struct tvcmd *cmd)
{
    return (uintptr_t *) cmd->time;
}

extern uintptr_t monAnimRadarSub1[];
extern uintptr_t monAnimRadarSub2[];
extern uintptr_t monAnimRadarSub3[];
extern uintptr_t monAnim0BRadar[];
extern uintptr_t monAnim0CSpinningCube[];
extern uintptr_t monAnim17RandImageEffect[];
extern uintptr_t monRandEffectChanceSHUTTLE1[];
extern uintptr_t monRandEffectChanceSHUTTLE2[];
extern uintptr_t monRandEffectChanceEARTHFULL1[];
extern uintptr_t monRandEffectChanceEARTHFULL2[];
extern uintptr_t monRandEffectChanceBLUESTARS[];
extern uintptr_t monRandEffectChanceGALAXY1[];
extern uintptr_t monRandEffectChanceGALAXY2[];
extern uintptr_t monRandEffectChanceEARTHTEXT[];
extern uintptr_t monRandEffectChanceTARGETEARTH[];
extern uintptr_t monRandEffectChanceGALAXY3[];
extern uintptr_t monRandChanceScrollOrZoomRandRGBN[];
extern uintptr_t D_80031B10[];
extern uintptr_t monRandChanceScrollOrZoomRed[];
extern uintptr_t monRandChanceScrollOrZoomGreen[];
extern uintptr_t monRandChanceScrollOrZoomBlue[];
extern uintptr_t monRandChanceScrollOrZoom[];
extern uintptr_t monAnim27RandomEffectScrollRight[];
extern uintptr_t monAnim28RandomEffectScrollUpFast[];
extern uintptr_t monAnim29RandomEffectScrollUp[];
extern uintptr_t monAnim2ARandEffectScrollZoom1[];
extern uintptr_t monAnim2ARandEffectScrollZoom2[];
extern uintptr_t monAnim2CRandEffectWaitRoute[];
extern uintptr_t monAnim2DRandEffectFlash[];
extern uintptr_t monAnim00Bond[];
extern uintptr_t monAnim34[];
extern uintptr_t monAnim35Taser[];
extern WeaponObjRecord* proxy_mine_table[30];
extern f32 gasTimeToFullOpacity;
extern u32 gasDoesDamageFlag;
extern f32 difficulty ;
extern stagesetup g_CurrentSetup;
extern s16 * ptr_list_object_lookup_indices;
extern PropRecord g_Props[];

extern PropRecord *g_ActivePropsTail;
extern PropRecord *g_ActivePropsHead;
extern PropRecord *g_FreeProps;

extern s32                                g_OnScreenPropCount;
extern PropRecord **                      g_LastOnScreenProp;
extern PropRecord *                       g_OnScreenPropList[];
extern PropRecord *                       g_InteractProp;
extern s16 *                              RoomPropListBlockIndices;
extern struct roomproplistblock *         RoomPropListBlocks;
extern sfxRecord                          sfx_related[];
extern struct WeaponObjRecord             g_WeaponSlots[];
extern struct HatRecord                   g_HatSlots[];
extern struct AmmoCrateRecord             g_AmmoCrates[];
extern struct Projectile                  g_Projectiles[];
extern struct Embedment                   g_Embedments[];
extern struct coord3d                     flt_CODE_bss_80075B78;
extern struct coord3d                     flt_CODE_bss_80075B88;


extern MonitorRecord g_MonitorAnimController;
extern MonitorRecord g_UnknownAnimController;
extern MonitorRecord g_TaserAnimController;

extern stagesetup                        *g_ptrStageSetupFile;
extern char *setup_text_pointers[];

void               alarmDeactivate(void);
s32                chraiitemsize(u8 *AIList, s32 offset);
void               check_deactivate_gas_sound(void);
void               chrpropTick(void);
void               propsTick(void);
void               chraiUpdateOnscreenPropCount(void);
void               chrpropUpdateAutoaimTarget(void);
void               chraiCheckUseHeldItems(void);
bool               bond_interact_object(void);
void               propsTickPlayer(void);
void               chrpropRegisterRoom(PropRecord *, s16);
void               chrpropDeregisterRoom(PropRecord *, s16); /* chrprop.c */
PropRecord*        chrpropAllocate(void);
void               chrpropReparent(PropRecord *newChild, PropRecord *host);
void               chrpropDelist(PropRecord *prop);
void               chrpropDeregisterRooms(PropRecord *);
void               chrpropUpdateRoomList(PropRecord *prop, coord3d *bbmin, coord3d *bbmax, f32 radius);
void               chrpropRegisterRooms(PropRecord *posData);
void               chrpropActivate(PropRecord *);
void               chrpropEnable(PropRecord *);
void               chrpropActivateThisFrame(PropRecord *);
AIRecord          *ailistFindById(s32 ID);
void               chraiGetCollisionBounds(PropRecord *prop, struct rect4f **polygon, s32 *edges, f32 *arg3, f32 *arg4);
void               sub_GAME_7F03D058(PropRecord *prop, bool unset);
void               chraiGetCollisionBoundsWithoutY(PropRecord *prop, struct rect4f **polygon, s32 *edges);
s32                chrpropTestPointInPolygon(coord3d *point, struct rect4f *polygon, s32 edges);
void               roomGetProps(s32 *roomids);
ObjectRecord      *scan_position_data_table_for_normal_object_at_preset(s32 arg0);
Gfx               *chrpropsRenderPass(Gfx *arg0, s32 roomid, s32 arg2);
PropRecord        *chrpropGetActiveTail(void);
void               propsDefragRoomProps(void);
void               chraiGetPropRoomIds(PropRecord *self, s32 *roomids);
void               chrpropFree(PropRecord *prop);
void               chrpropDisable(PropRecord *prop);
f32                chrpropBBOXGetXmin(ModelRoData_BoundingBoxRecord *modelBoundingBox);
f32                chrpropBBOXGetYmin(ModelRoData_BoundingBoxRecord *modelBoundingBox);
f32                chrpropBBOXGetYmax(ModelRoData_BoundingBoxRecord *modelBoundingBox);
f32                chrpropBBOXGetZmin(ModelRoData_BoundingBoxRecord *modelBoundingBox);
ObjectRecord      *sub_GAME_7F03FAB0(struct coord3d *pos, s32 RoomID);
void               chrpropGetCollisionBounds(PropRecord *arg0, f32 *arg1, f32 *arg2, f32 *arg3);
f32                sub_GAME_7F03CFE8(PropRecord *arg0);
f32                chrpropSumMatrixPosX(struct ModelRoData_BoundingBoxRecord *bbox, Mtxf *arg1);
f32                chrpropSumMatrixNegX(struct ModelRoData_BoundingBoxRecord *bbox, Mtxf *arg1);
f32                chrpropSumMatrixPosY(struct ModelRoData_BoundingBoxRecord *bbox, Mtxf *arg1);
f32                chrpropSumMatrixNegY(struct ModelRoData_BoundingBoxRecord *bbox, Mtxf *arg1);
f32                chrpropSumMatrixPosZ(struct ModelRoData_BoundingBoxRecord *bbox, Mtxf *arg1);
f32                chrpropSumMatrixNegZ(struct ModelRoData_BoundingBoxRecord *bbox, Mtxf *arg1);
void               sub_GAME_7F03F540(struct ModelRoData_BoundingBoxRecord *bbox, Mtxf *arg1, struct rect4f* arg2, struct collision_data *arg3);
void               projectRectCornersTo2D(struct coord3d *arg0, struct coord2d *arg1, struct coord2d *arg2, struct coord2d *arg3, struct coord2d *arg4);
void               sub_GAME_7F03E6A0(PropRecord *prop);
struct PropRecord *propFindForInteract(void);
void ai(PropDefHeaderRecord *Entityp, PROP_TYPE EntityType);
void chrpropDetach(PropRecord* prop);
s32 propDoorGetCdTypes(PropRecord* prop);
s32 sub_GAME_7F03DB70(s32* roomids1, s32* roomids2);
bool doorIsPadlockFree(DoorRecord* door);
#endif
