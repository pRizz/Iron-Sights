/**
 * GE_OBJTEST="<fields>:<c|a|s><number>[,...]" (test harness): at a stage time
 * in 60 Hz fields, do to a tagged setup object what the player would have had
 * to walk the level for: `c` collects it (as AI_BondCollectObject does) and
 * `a` marks it activated (what a use press sets, read by
 * if_object_was_activated). A mission's ending script can then run with no
 * route played, for example Runway's with "600:c2,660:a3" (the ignition key,
 * then the plane). `s` sets stage flags instead, its number the flags' value:
 * what a stage's script sets when an objective is met or failed (FORK-147).
 * Each step fires once in a process. Never a midas.ini key.
 */
#include <stdio.h>
#include <stdlib.h>
#include <ultra64.h>
#include <bondconstants.h>
#include "game/chr.h"
#include "game/chraction.h"
#include "game/lv.h"
#include "game/objective_status.h"
#include "game/propobj.h"

enum { OBJTEST_STEPS = 8 };

struct ObjTestStep
{
    s32 fields;
    char kind;
    s32 tag;
    s32 done;
};

static struct ObjTestStep sSteps[OBJTEST_STEPS];
static s32 sStepCount = -1; /* -1 until GE_OBJTEST is read */

static void objTestParse(void)
{
    const char *text = getenv("GE_OBJTEST");

    sStepCount = 0;
    while (text != NULL && *text != '\0' && sStepCount < OBJTEST_STEPS)
    {
        struct ObjTestStep *step = &sSteps[sStepCount];
        s32 used = 0;

        if (sscanf(text, "%d:%c%d%n", &step->fields, &step->kind, &step->tag, &used) < 3
            || (step->kind != 'c' && step->kind != 'a' && step->kind != 's'))
        {
            fprintf(stderr, "ge: objtest: cannot read \"%s\" (want <fields>:<c|a|s><number>[,...])\n", text);
            return;
        }
        sStepCount++;
        text += used;
        if (*text == ',')
        {
            text++;
        }
    }
}

static void objTestRun(struct ObjTestStep *step)
{
    ObjectRecord *obj;

    step->done = 1;
    if (step->kind == 's')
    {
        chrSetStageFlags(NULL, step->tag);
        fprintf(stderr, "ge: objtest: set stage flags %#x at field %d\n", (u32) step->tag, (s32) g_GlobalTimer);
        return;
    }
    obj = objFindByTagId(step->tag);
    if (obj == NULL || obj->prop == NULL)
    {
        fprintf(stderr, "ge: objtest: no object with tag %d in this stage\n", step->tag);
        return;
    }
    if (step->kind == 'c')
    {
        TICKOP op = propPickupByPlayer(obj->prop, FALSE);

        propExecuteTickOperation(obj->prop, op);
    }
    else
    {
        obj->runtime_bitflags |= RUNTIMEBITFLAG_ACTIVATED;
    }
    fprintf(stderr, "ge: objtest: %s tag %d at field %d\n",
            step->kind == 'c' ? "collected" : "activated", step->tag, (s32) g_GlobalTimer);
}

/** Called once a rendered frame of a mission, with the player's context live. */
void portObjTestTick(void)
{
    s32 i;

    if (sStepCount < 0)
    {
        objTestParse();
    }
    for (i = 0; i < sStepCount; i++)
    {
        if (!sSteps[i].done && g_GlobalTimer >= sSteps[i].fields)
        {
            objTestRun(&sSteps[i]);
        }
    }
}
