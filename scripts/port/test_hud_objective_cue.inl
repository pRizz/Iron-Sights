/* The "all main objectives complete" cue (FORK-008), included by test_hud.c
 * after its HUD stubs. Each fixture objective is a run of setup records, as
 * the game's are: a start, its conditions and an end. */
typedef struct { struct objective_entry start; u32 steps[12]; } CueObjective;
static s32 cueStageFlags;

s32 sizepropdef(struct PropDefHeaderRecord *record)
{
    switch (record->type) {
        case PROPDEF_OBJECTIVE_START: return sizeof(struct objective_entry) / 4;
        case PROPDEF_OBJECTIVE_COMPLETE_CONDITION: case PROPDEF_OBJECTIVE_FAIL_CONDITION: return 2;
        case PROPDEF_OBJECTIVE_ENTER_ROOM: return 4;
        case PROPDEF_OBJECTIVE_END: return 1;
        default: assert(!"a record the cue's walk should never meet"); return 1;
    }
}
bool chrHasStageFlag(ChrRecord *self, s32 flags) { (void) self; return (cueStageFlags & flags) == flags; }
u8 *langGet(s32 slot) { return (u8 *)(slot == 7 ? "Escape with Natalya\n" : slot == 8 ? "Pursue Ourumov\n   and Natalya\n" : ""); }

/* Writes an objective's conditions after its start: pairs of record type and
 * value, closed by the end record. */
static void cueSteps(CueObjective *objective, s32 pairs, const s32 *steps)
{
    u32 *at = objective->steps;
    s32 i;
    memset(objective, 0, sizeof(*objective));
    ((PropDefHeaderRecord *)&objective->start)->type = PROPDEF_OBJECTIVE_START;
    for (i = 0; i <= pairs; i++) {
        PropDefHeaderRecord *record = (PropDefHeaderRecord *)at;
        record->type = i < pairs ? steps[i*2] : PROPDEF_OBJECTIVE_END;
        if (i < pairs) at[1] = steps[i*2+1];
        at += sizepropdef(record);
        assert(at <= objective->steps + 12);
    }
}

static void testMainObjectiveCue(void)
{
    CueObjective entries[5];
    struct objective_entry *objectives[5] = {&entries[0].start, &entries[1].start, &entries[2].start,
        &entries[3].start, &entries[4].start};
    OBJECTIVESTATUS statuses[5] = {
        OBJECTIVESTATUS_COMPLETE, OBJECTIVESTATUS_COMPLETE, OBJECTIVESTATUS_COMPLETE,
        OBJECTIVESTATUS_COMPLETE, OBJECTIVESTATUS_INCOMPLETE
    };
    s32 i;
    for (i = 0; i < 5; i++) { cueSteps(&entries[i], 0, NULL); entries[i].start.difficulty = DIFFICULTY_AGENT; }

    /* Dam's jump and Depot's train are final actions, not prerequisites. */
    assert(!portMainObjectivesComplete(LEVELID_DAM, DIFFICULTY_AGENT, 1, objectives, statuses));
    assert(portMainObjectivesComplete(LEVELID_DAM, DIFFICULTY_AGENT, 4, objectives, statuses));
    assert(portMainObjectivesComplete(LEVELID_DEPOT, DIFFICULTY_AGENT, 5, objectives, statuses));
    statuses[2] = OBJECTIVESTATUS_INCOMPLETE;
    assert(!portMainObjectivesComplete(LEVELID_DEPOT, DIFFICULTY_AGENT, 5, objectives, statuses));
    statuses[2] = OBJECTIVESTATUS_COMPLETE;

    /* A live casualty safeguard is permitted; a failed one blocks the cue. */
    assert(portMainObjectivesComplete(LEVELID_FACILITY, DIFFICULTY_AGENT, 5, objectives, statuses));
    assert(portMainObjectivesComplete(LEVELID_SILO, DIFFICULTY_AGENT, 5, objectives, statuses));
    assert(portMainObjectivesComplete(LEVELID_CAVERNS, DIFFICULTY_AGENT, 5, objectives, statuses));
    statuses[4] = OBJECTIVESTATUS_FAILED;
    assert(!portMainObjectivesComplete(LEVELID_FACILITY, DIFFICULTY_AGENT, 5, objectives, statuses));
    statuses[4] = OBJECTIVESTATUS_INCOMPLETE;
    statuses[1] = OBJECTIVESTATUS_INCOMPLETE;
    assert(portMainObjectivesComplete(LEVELID_STREETS, DIFFICULTY_AGENT, 3, objectives, statuses));
    statuses[1] = OBJECTIVESTATUS_FAILED;
    assert(!portMainObjectivesComplete(LEVELID_STREETS, DIFFICULTY_AGENT, 3, objectives, statuses));
    statuses[1] = OBJECTIVESTATUS_COMPLETE;
    assert(!portMainObjectivesComplete(LEVELID_STREETS, DIFFICULTY_AGENT, 2, objectives, statuses));

    /* Ordinary missions still require every difficulty-active objective. */
    statuses[1] = OBJECTIVESTATUS_INCOMPLETE;
    assert(!portMainObjectivesComplete(LEVELID_FRIGATE, DIFFICULTY_AGENT, 2, objectives, statuses));
    entries[1].start.difficulty = DIFFICULTY_SECRET;
    assert(portMainObjectivesComplete(LEVELID_FRIGATE, DIFFICULTY_AGENT, 2, objectives, statuses));
    entries[1].start.difficulty = DIFFICULTY_AGENT;
    statuses[1] = OBJECTIVESTATUS_COMPLETE;

    portHudReset(0);
    portHudObjectiveProgress(LEVELID_DEPOT, DIFFICULTY_AGENT, 5, objectives, statuses);
    assert(phState[0].toastCount == 1 && phState[0].toasts[0].index == -1);
    assert(phState[0].mainObjectivesNotified);
    portHudObjectiveProgress(LEVELID_DEPOT, DIFFICULTY_AGENT, 5, objectives, statuses);
    assert(phState[0].toastCount == 1);
    statuses[0] = OBJECTIVESTATUS_INCOMPLETE;
    portHudObjectiveProgress(LEVELID_DEPOT, DIFFICULTY_AGENT, 5, objectives, statuses);
    assert(!phState[0].mainObjectivesNotified);
    assert(!phState[0].toastCount);
    statuses[0] = OBJECTIVESTATUS_COMPLETE;
    portHudReset(0);
    assert(!phState[0].mainObjectivesNotified);
    portHudObjective(0, 0, OBJECTIVESTATUS_COMPLETE, "first");
    portHudObjective(1, 1, OBJECTIVESTATUS_COMPLETE, "pending");
    portHudObjectiveProgress(LEVELID_DEPOT, DIFFICULTY_AGENT, 5, objectives, statuses);
    assert(phState[0].toastCount == 3);
    /* The summary follows the pending objective that completed the set. */
    assert(phState[0].toasts[0].index == 0);
    assert(phState[0].toasts[1].index == 1);
    assert(phState[0].toasts[2].index == -1);
    portHudOptionSet("objective_notifications", 0);
    assert(!phState[0].toastCount && !phState[0].mainObjectivesNotified);
    portHudOptionSet("objective_notifications", 1);
}

/* Bunker 2's and Archives' exit objective also needs Natalya out of her cell
 * or following: leaving without her fails the mission, so the cue waits. */
static void testExitObjectiveStep(void)
{
    static const s32 escape[] = { PROPDEF_OBJECTIVE_FAIL_CONDITION, 0x100,
        PROPDEF_OBJECTIVE_COMPLETE_CONDITION, 0x800, PROPDEF_OBJECTIVE_ENTER_ROOM, 51 };
    static const s32 exitFlag[] = { PROPDEF_OBJECTIVE_COMPLETE_CONDITION, 0x800 };
    static const s32 exitRoom[] = { PROPDEF_OBJECTIVE_ENTER_ROOM, 3 };
    CueObjective entries[5];
    struct objective_entry *objectives[5] = {&entries[0].start, &entries[1].start, &entries[2].start,
        &entries[3].start, &entries[4].start};
    OBJECTIVESTATUS statuses[5] = {
        OBJECTIVESTATUS_COMPLETE, OBJECTIVESTATUS_COMPLETE, OBJECTIVESTATUS_COMPLETE,
        OBJECTIVESTATUS_COMPLETE, OBJECTIVESTATUS_INCOMPLETE
    };
    s32 i;
    for (i = 0; i < 5; i++) cueSteps(&entries[i], 0, NULL);

    /* Arrange: every other objective is done and Natalya is still locked up. */
    cueSteps(&entries[4], 3, escape);
    entries[4].start.text = 7;
    cueStageFlags = 0;
    assert(!portMainObjectivesComplete(LEVELID_BUNKER2, DIFFICULTY_AGENT, 5, objectives, statuses));
    assert(!portMainObjectivesComplete(LEVELID_ARCHIVES, DIFFICULTY_AGENT, 5, objectives, statuses));
    portHudReset(0);
    portHudObjectiveProgress(LEVELID_BUNKER2, DIFFICULTY_AGENT, 5, objectives, statuses);
    assert(!phState[0].toastCount && !phState[0].mainObjectivesNotified);

    /* Act / assert: freeing her shows the cue, which names what is left. */
    cueStageFlags = 0x800;
    assert(portMainObjectivesComplete(LEVELID_BUNKER2, DIFFICULTY_AGENT, 5, objectives, statuses));
    portHudObjectiveProgress(LEVELID_BUNKER2, DIFFICULTY_AGENT, 5, objectives, statuses);
    assert(phState[0].toastCount == 1 && phState[0].toasts[0].index == -1);
    assert(strcmp(phState[0].toasts[0].text, "To finish: Escape with Natalya") == 0);
    /* Archives clears the flag when a shot scares her off: the cue goes too. */
    cueStageFlags = 0;
    portHudObjectiveProgress(LEVELID_ARCHIVES, DIFFICULTY_AGENT, 5, objectives, statuses);
    assert(!phState[0].toastCount && !phState[0].mainObjectivesNotified);
    portHudReset(0);

    /* An exit with no room is its own flag, and a room alone asks nothing more. */
    cueSteps(&entries[4], 1, exitFlag);
    assert(portMainObjectivesComplete(LEVELID_DEPOT, DIFFICULTY_AGENT, 5, objectives, statuses));
    cueSteps(&entries[4], 1, exitRoom);
    assert(portMainObjectivesComplete(LEVELID_SURFACE2, DIFFICULTY_AGENT, 5, objectives, statuses));
    /* A prerequisite's own flag is judged by its status, never by this walk. */
    cueSteps(&entries[0], 3, escape);
    assert(portMainObjectivesComplete(LEVELID_SURFACE2, DIFFICULTY_AGENT, 5, objectives, statuses));

    /* The second line: the exit objective's name, wrapped text joined; Streets
     * names its pursuit, and a safeguard or a stage with no exit names none. */
    entries[4].start.text = 7; entries[3].start.text = 8;
    assert(strcmp(portMainObjectivesNextStep(LEVELID_BUNKER2, DIFFICULTY_AGENT, 5, objectives),
        "To finish: Escape with Natalya\n") == 0);
    assert(strcmp(portMainObjectivesNextStep(LEVELID_STREETS, DIFFICULTY_AGENT, 5, objectives),
        "To finish: Pursue Ourumov\n   and Natalya\n") == 0);
    portHudObjective(-1, 0, OBJECTIVESTATUS_COMPLETE, portMainObjectivesNextStep(LEVELID_STREETS, DIFFICULTY_AGENT, 5, objectives));
    assert(strcmp(phState[0].toasts[0].text, "To finish: Pursue Ourumov and Natalya") == 0);
    portHudReset(0);
    assert(strcmp(portMainObjectivesNextStep(LEVELID_FACILITY, DIFFICULTY_AGENT, 5, objectives), "Finish the mission") == 0);
    assert(strcmp(portMainObjectivesNextStep(LEVELID_FRIGATE, DIFFICULTY_AGENT, 5, objectives), "Finish the mission") == 0);
    assert(strcmp(portMainObjectivesNextStep(LEVELID_STREETS, DIFFICULTY_AGENT, 1, objectives), "Finish the mission") == 0);
    entries[4].start.text = 0;
    assert(strcmp(portMainObjectivesNextStep(LEVELID_BUNKER2, DIFFICULTY_AGENT, 5, objectives), "Finish the mission") == 0);
}
