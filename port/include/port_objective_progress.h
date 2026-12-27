#ifndef PORT_OBJECTIVE_PROGRESS_H
#define PORT_OBJECTIVE_PROGRESS_H
#include <bondtypes.h>

/* True when all active prerequisites are complete, no objective has failed and
 * the exit objective asks for nothing more than reaching the exit. */
s32 portMainObjectivesComplete(s32 stage, s32 difficulty, s32 count,
    struct objective_entry *const *objectives, const OBJECTIVESTATUS *statuses);
/* True while an objective this difficulty asks for reads failed: the game
 * lets play go on, and the mission can no longer be completed (the Mission
 * Status Mark's cross, FORK-147). */
s32 portMissionObjectiveFailed(s32 difficulty, s32 count,
    struct objective_entry *const *objectives, const OBJECTIVESTATUS *statuses);
/* The cue's second line: "To finish: " and the exit objective's own name, or
 * "Finish the mission" where the stage has no exit objective. The text is
 * valid until the next call. */
const char *portMainObjectivesNextStep(s32 stage, s32 difficulty, s32 count,
    struct objective_entry *const *objectives);
#endif
