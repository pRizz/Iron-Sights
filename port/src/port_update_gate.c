/* The Mac updater's rules (port_update_gate.h): the handshake between the
 * worker's swap and a mission's load, the mark, and what may be replaced. */
#include <stddef.h>
#include <string.h>

#include "port_update_gate.h"

int portUpdateGateNext(int state, int event)
{
    const int swapping = state == PORT_UPDATE_GATE_SWAPPING || state == PORT_UPDATE_GATE_SWAPPING_AWAY;

    switch (event) {
    case PORT_UPDATE_GATE_TITLE_FRAME:
        return swapping ? PORT_UPDATE_GATE_SWAPPING : PORT_UPDATE_GATE_FRONT;
    case PORT_UPDATE_GATE_ASK:
        return state == PORT_UPDATE_GATE_FRONT ? PORT_UPDATE_GATE_SWAPPING : state;
    case PORT_UPDATE_GATE_LEAVE:
        return swapping ? PORT_UPDATE_GATE_SWAPPING_AWAY : PORT_UPDATE_GATE_AWAY;
    case PORT_UPDATE_GATE_COLLECT:
        /* back to what the game last said */
        return state == PORT_UPDATE_GATE_SWAPPING ? PORT_UPDATE_GATE_FRONT :
               state == PORT_UPDATE_GATE_SWAPPING_AWAY ? PORT_UPDATE_GATE_AWAY : state;
    default:
        return state;
    }
}

int portUpdateMarked(const struct PortUpdateState *state, const char *app, unsigned long long id)
{
    return state->no_swap[0] != '\0' && strcmp(state->no_swap, app) == 0 &&
           (state->no_swap_id == 0 || state->no_swap_id == id);
}

int portUpdateReplaceRule(int eligible, int replaceable, int sameDisk, int marked)
{
    return !eligible ? PORT_UPDATE_REPLACE_INELIGIBLE : !replaceable ? PORT_UPDATE_REPLACE_LOCKED :
           sameDisk < 0 ? PORT_UPDATE_REPLACE_NO_DISK : !sameDisk ? PORT_UPDATE_REPLACE_OTHER_DISK :
           marked ? PORT_UPDATE_REPLACE_MARKED : PORT_UPDATE_REPLACE_OK;
}

const char *portUpdateReplaceReason(int rule)
{
    switch (rule) {
    case PORT_UPDATE_REPLACE_LOCKED:     return "its folder cannot be written";
    case PORT_UPDATE_REPLACE_OTHER_DISK: return "the app is on another disk than its data";
    case PORT_UPDATE_REPLACE_NO_DISK:    return "its disk cannot be read";
    case PORT_UPDATE_REPLACE_MARKED:     return "the system refused an earlier swap";
    default:                             return NULL;
    }
}

int portUpdateLaunchMayInstall(int rule, int force)
{
    return rule == PORT_UPDATE_REPLACE_OK || (rule == PORT_UPDATE_REPLACE_MARKED && force);
}
