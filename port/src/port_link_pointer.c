/* The rule for the system's hand pointer over a link (FORK-138); see
 * port_link_pointer.h. Pure, so scripts/port/test_link_pointer.sh can ask it
 * everything; input_pc.c asks it each poll. */
#include "port_link_pointer.h"

int portLinkPointerWanted(int mouse_on, int captured, int focused, int pointer_in_window, int over_link,
                          unsigned now_ms, unsigned over_at_ms)
{
    if (!mouse_on || captured || !focused || !pointer_in_window || !over_link) {
        return 0;
    }
    /* unsigned, so a clock that has wrapped still gives the time gone by */
    return now_ms - over_at_ms < PORT_LINK_POINTER_HOLD_MS;
}
