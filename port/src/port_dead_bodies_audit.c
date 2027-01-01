/* Visual Dead Bodies Kept (FORK-114): the audit variables
 * (port_dead_bodies_audit.h). Nothing here runs unless one is set. */
#include <stdio.h>
#include <stdlib.h>
#include <ultra64.h>
#include <bondconstants.h>
#include <bondtypes.h>
#include <memp.h>
#include "game/chr.h"
#include "game/chraction.h"
#include "game/chrai.h"
#include "game/model.h"
#include "port_dead_bodies.h"
#include "port_dead_bodies_audit.h"
#include "port_state.h"

extern s32 g_GlobalTimer;
extern s32 chrGetNumFree(void);
extern PropRecord *getCurrentPlayerProp(void);

#define STATUS_TICKS (5 * 60)

static s32 lastStatus, lastKill;

static s32 envNumber(const char *name)
{
    const char *env = getenv(name);
    return env != NULL ? atoi(env) : 0;
}

static s32 logEnabled(void)
{
    static s32 cached = -1;
    if (cached < 0) cached = envNumber("GE_DEAD_BODIES_LOG") != 0;
    return cached;
}

static s32 killTicks(void)
{
    static s32 cached = -1;
    if (cached < 0) cached = envNumber("GE_DEAD_BODIES_KILL");
    return cached > 0 ? cached : 0;
}

/* GE_DEAD_BODIES_LEVEL=N: the level a stage loads at, read at each load. */
s32 portDeadBodiesAuditLevel(s32 setting)
{
    const char *env = getenv("GE_DEAD_BODIES_LEVEL");
    return env != NULL ? atoi(env) : setting;
}

void portDeadBodiesAuditStage(s32 stageCount)
{
    lastStatus = 0;
    lastKill = 0;
    if (!logEnabled()) return;
    fprintf(stderr, "[dead bodies] stage keeps %d: +%d slots, %d props, %d hat slots, +%d vertex and +%d list bytes a frame, +%d blood vertices in +%d batches\n",
        stageCount, portDeadBodiesStageSlots(), portDeadBodiesStageProps(), portDeadBodiesHatSlots(),
        portDeadBodiesVtxBytes(), portDeadBodiesGfxBytes(), portDeadBodiesBloodVertices(), portDeadBodiesBloodBatches());
}

static s32 freeProps(void)
{
    PropRecord *prop;
    s32 count = 0;
    for (prop = g_FreeProps; prop != NULL && count <= MAX_PROPS; prop = prop->prev) count++;
    return count;
}

/* The node after this one, with the model's own head in its file's slot. */
static ModelNode *nextNode(Model *model, ModelNode *node)
{
    if ((node->Opcode & 0xFF) == MODELNODE_OPCODE_HEAD) modelApplyHeadRelations(model, node);
    if (node->Child != NULL) return node->Child;
    while (node != NULL && node->Next == NULL) node = node->Parent;
    return node != NULL ? node->Next : NULL;
}

/* Records of the characters' models whose display list is not their file's.
 * There are none unless something wrote over a record: the renderer would
 * then run whatever the pointer names, and crash. */
static s32 badLists(void)
{
    s32 i, bad = 0;
    for (i = 0; i < g_NumChrSlots; i++)
    {
        Model *model = g_ChrSlots[i].model;
        ModelNode *node = model != NULL ? model->obj->RootNode : NULL;
        for (; node != NULL; node = nextNode(model, node))
        {
            if ((node->Opcode & 0xFF) != MODELNODE_OPCODE_DLCOLLISION) continue;
            bad += modelGetNodeRwData(model, node)->DisplayListCollisions.gdl != node->Data->DisplayListCollisions.Primary;
        }
    }
    return bad;
}

static void logStatus(void)
{
    s32 fading, drawn, shots;
    const s32 kept = portDeadBodiesAuditCounts(&fading, &drawn, &shots);
    fprintf(stderr, "[dead bodies] t=%d kept %d fading %d drawn %d; %d of %d chr slots free, %d of %d props free, stage bank %d bytes left, %d hits on kept bodies, %d bad list pointers\n",
        g_GlobalTimer, kept, fading, drawn, chrGetNumFree(), g_NumChrSlots, freeProps(), portDeadBodiesStageProps() + portReinforcementsStageProps(),
        (s32)mempGetBankSizeLeft(MEMPOOL_STAGE), shots, badLists());
}

/* GE_DEAD_BODIES_KILL_WITHIN: only a guard this near Bond, in game units. */
static f32 killWithin(void)
{
    static f32 cached = -1.0f;
    if (cached < 0.0f) cached = (f32)envNumber("GE_DEAD_BODIES_KILL_WITHIN");
    return cached > 0.0f ? cached : 0.0f;
}

/* GE_DEAD_BODIES_KILL_SEEN=1: only a guard drawn this frame. */
static s32 killSeen(void)
{
    static s32 cached = -1;
    if (cached < 0) cached = envNumber("GE_DEAD_BODIES_KILL_SEEN") != 0;
    return cached;
}

s32 portDeadBodiesAuditHidden(void)
{
    static s32 cached = -1;
    if (cached < 0) cached = envNumber("GE_DEAD_BODIES_HIDE") != 0;
    return cached;
}

/* GE_DEAD_BODIES_STAINS=1: a guard killed here is first stained on every part,
 * head included, as a long fight would, so a run fills the stain store. */
static void stain(ChrRecord *chr)
{
    extern void chrCreateBloodStain(Model *model, s32 hitpart, ModelNode *root, coord3d *pos);
    static s32 stains = -1;
    ModelNode *node;
    coord3d pos = { 0.0f, 0.0f, 0.0f };
    if (stains < 0) stains = envNumber("GE_DEAD_BODIES_STAINS") != 0;
    if (!stains) return;
    for (node = chr->model->obj->RootNode; node != NULL; node = nextNode(chr->model, node))
    {
        if ((node->Opcode & 0xFF) == MODELNODE_OPCODE_DLCOLLISION) chrCreateBloodStain(chr->model, 0, node, &pos);
    }
}

/* The living guard nearest Bond dies as from a blast at Bond's feet. */
static void killNearest(void)
{
    PropRecord *bond = getCurrentPlayerProp();
    ChrRecord *best = NULL;
    f32 bestDist = 0.0f;
    const f32 within = killWithin();
    s32 i;
    if (bond == NULL) return;
    for (i = 0; i < g_NumChrSlots; i++)
    {
        ChrRecord *chr = &g_ChrSlots[i];
        f32 dx, dz, dist;
        /* a guard: Bond's own body in the intro is a character too */
        if (chr->model == NULL || chr->prop == NULL || chr->prop->type != PROP_TYPE_CHR) continue;
        if (chrIsDead(chr) || (chr->chrflags & CHRFLAG_INVINCIBLE)) continue;
        if (killSeen() && !(chr->prop->flags & PROPFLAG_ONSCREEN)) continue;
        dx = chr->prop->pos.f[0] - bond->pos.f[0];
        dz = chr->prop->pos.f[2] - bond->pos.f[2];
        dist = dx * dx + dz * dz;
        if (best == NULL || dist < bestDist)
        {
            best = chr;
            bestDist = dist;
        }
    }
    if (best != NULL && within > 0.0f && bestDist > within * within) return;
    if (best == NULL) return;
    stain(best);
    chrlvExplosionDamage(best, &bond->pos, 4.0f, 0);
}

/* GE_DEAD_BODIES_STATE=S,L: a quick suspend point is written at tick S and
 * loaded, once, at tick L. The statics here belong to the process, not to the
 * world image, so they still know after the load that it has been done. */
static void suspendAndLoad(void)
{
    static s32 saveTick = -1, loadTick, saved, loaded;
    if (saveTick < 0)
    {
        const char *env = getenv("GE_DEAD_BODIES_STATE");
        saveTick = 0;
        if (env != NULL) sscanf(env, "%d,%d", &saveTick, &loadTick);
    }
    if (saveTick <= 0) return;
    if (!saved && g_GlobalTimer >= saveTick)
    {
        saved = TRUE;
        logStatus();
        fprintf(stderr, "[dead bodies] t=%d suspend point written\n", g_GlobalTimer);
        portStateRequest(PORT_STATE_QUICK, 0);
    }
    else if (saved && !loaded && g_GlobalTimer >= loadTick)
    {
        loaded = TRUE;
        logStatus();
        fprintf(stderr, "[dead bodies] t=%d suspend point loaded\n", g_GlobalTimer);
        portStateRequest(PORT_STATE_QUICK, 1);
    }
}

void portDeadBodiesAuditFrame(void)
{
    /* a loaded suspend point puts the clock back */
    if (g_GlobalTimer < lastStatus) lastStatus = g_GlobalTimer;
    if (g_GlobalTimer < lastKill) lastKill = g_GlobalTimer;
    suspendAndLoad();
    if (killTicks() > 0 && g_GlobalTimer - lastKill >= killTicks())
    {
        lastKill = g_GlobalTimer;
        killNearest();
    }
    if (logEnabled() && g_GlobalTimer - lastStatus >= STATUS_TICKS)
    {
        lastStatus = g_GlobalTimer;
        logStatus();
    }
}
