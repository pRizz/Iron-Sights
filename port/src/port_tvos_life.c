/* Leaving and coming back on tvOS (TV-003 Task 6): see
 * port/include/port_tvos_life.h. tvOS only, so every other build's objects
 * stay as they were. */
#ifdef GE_TVOS
#include "port_tvos_life.h"

int portTvosLifeEvent(PortTvosLife *life, int event)
{
    if (life->last_event == event + 1)
    {
        return 0;
    }
    life->last_event = event + 1;
    switch (event)
    {
    case PORT_TVOS_WILL_BACKGROUND:
        life->leave_watch = 1;
        break;
    case PORT_TVOS_DID_BACKGROUND:
        life->background = 1;
        break;
    case PORT_TVOS_WILL_FOREGROUND:
    case PORT_TVOS_DID_FOREGROUND:
        life->background = 0;
        break;
    default:
        break;
    }
    return 1;
}

int portTvosLifeWaiting(const PortTvosLife *life)
{
    return life->background;
}

int portTvosLifeStartHeld(PortTvosLife *life, int play_live)
{
    if (life->leave_watch)
    {
        life->leave_watch = 0;
        life->start_ticks = play_live ? PORT_TVOS_START_TICKS : 0;
    }
    return life->start_ticks > 0;
}

void portTvosLifeTick(PortTvosLife *life)
{
    if (life->start_ticks > 0)
    {
        life->start_ticks--;
    }
}

int portTvosHomeMenuAllowed(int intro_screen, int files_idle)
{
    return intro_screen || files_idle;
}
#endif
