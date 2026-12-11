/* The Siri Remote as a controller (TV-003 Task 5): see port/include/port_remote.h. */
#include <stddef.h>
#ifdef GE_TVOS
#include <string.h>
#endif

#include "port_remote.h"

int portRemoteShape(unsigned vendor, int has_right_stick, int has_start)
{
    return vendor == PORT_REMOTE_VENDOR && !has_right_stick && !has_start;
}

const char *portRemoteButtonName(int button)
{
    switch (button)
    {
    case PORT_REMOTE_BUTTON_A:
        return "Select";
    case PORT_REMOTE_BUTTON_B:
        return "Menu";
    case PORT_REMOTE_BUTTON_X:
        return "Play/Pause";
    case PORT_REMOTE_BUTTON_DPAD_UP:
        return "Clickpad Up";
    case PORT_REMOTE_BUTTON_DPAD_DOWN:
        return "Clickpad Down";
    case PORT_REMOTE_BUTTON_DPAD_LEFT:
        return "Clickpad Left";
    case PORT_REMOTE_BUTTON_DPAD_RIGHT:
        return "Clickpad Right";
    default:
        return NULL;
    }
}

const char *portRemoteAxisName(int axis, int dir)
{
    switch (axis)
    {
    case PORT_REMOTE_AXIS_LEFTX:
        return (dir < 0) ? "Touch Surface Left" : "Touch Surface Right";
    case PORT_REMOTE_AXIS_LEFTY:
        return (dir < 0) ? "Touch Surface Up" : "Touch Surface Down";
    default:
        return NULL;
    }
}

int portRemoteRingPointer(int up, int down, int left, int right, int *dx, int *dy)
{
    *dx = (right - left) * PORT_REMOTE_RING_POINTER;
    *dy = (down - up) * PORT_REMOTE_RING_POINTER;
    return *dx != 0 || *dy != 0;
}

int portRemoteYieldTo(int arrived_slot, int arrived_is_remote, int remote_slot)
{
    return (!arrived_is_remote && remote_slot >= 0 && remote_slot < arrived_slot) ? remote_slot : -1;
}

int portRemoteP1Refill(int controller_slot, int remote_slot)
{
    if (controller_slot > 0)
    {
        return controller_slot;
    }
    return remote_slot > 0 ? remote_slot : -1;
}

int portRemoteCaptureCancels(int is_remote, int button)
{
    return is_remote && button == PORT_REMOTE_BUTTON_B;
}

const char *portRemoteAcceptPrompt(int is_remote)
{
    return is_remote ? "Press Select\n" : "Press A\n";
}

const char *portRemoteUnbindHint(int is_remote)
{
#ifdef GE_TVOS   /* TV-003 Task 8: no player there has a Delete key */
    return is_remote ? "Hold Unbinds, Menu Cancels\n" : "Hold to Unbind\n";
#else
    return is_remote ? "Hold Unbinds, Menu Cancels\n" : "Del or Hold to Unbind\n";
#endif
}

int portRemoteKeyControl(int scancode)
{
    switch (scancode)
    {
    case PORT_REMOTE_SC_RETURN:
        return PORT_REMOTE_CTL_SELECT;
    case PORT_REMOTE_SC_ESCAPE:
        return PORT_REMOTE_CTL_MENU;
    case PORT_REMOTE_SC_PAUSE:
        return PORT_REMOTE_CTL_PLAYPAUSE;
    case PORT_REMOTE_SC_UP:
        return PORT_REMOTE_CTL_UP;
    case PORT_REMOTE_SC_DOWN:
        return PORT_REMOTE_CTL_DOWN;
    case PORT_REMOTE_SC_LEFT:
        return PORT_REMOTE_CTL_LEFT;
    case PORT_REMOTE_SC_RIGHT:
        return PORT_REMOTE_CTL_RIGHT;
    default:
        return PORT_REMOTE_CTL_NONE;
    }
}

static int remoteControlValid(int control)
{
    return control >= 0 && control < PORT_REMOTE_CTL_COUNT;
}

void portRemoteKeysPress(PortRemoteKeys *keys, int control)
{
    if (!remoteControlValid(control))
    {
        return;
    }
    keys->down[control] = 1;
    keys->ticks_left[control] = PORT_REMOTE_MIN_HOLD_TICKS;
    keys->ms_left[control] = PORT_REMOTE_MIN_HOLD_MS;
}

void portRemoteKeysRelease(PortRemoteKeys *keys, int control)
{
    if (remoteControlValid(control))
    {
        keys->down[control] = 0;
    }
}

int portRemoteKeysLevel(const PortRemoteKeys *keys, int control)
{
    if (!remoteControlValid(control))
    {
        return 0;
    }
    return keys->down[control] || keys->ticks_left[control] > 0 || keys->ms_left[control] > 0;
}

void portRemoteKeysAxes(const PortRemoteKeys *keys, int *x, int *y)
{
    *x = 32767 * (portRemoteKeysLevel(keys, PORT_REMOTE_CTL_RIGHT) - portRemoteKeysLevel(keys, PORT_REMOTE_CTL_LEFT));
    *y = 32767 * (portRemoteKeysLevel(keys, PORT_REMOTE_CTL_DOWN) - portRemoteKeysLevel(keys, PORT_REMOTE_CTL_UP));
}

void portRemoteKeysSettle(PortRemoteKeys *keys, unsigned elapsed_ms)
{
    int control;

    for (control = 0; control < PORT_REMOTE_CTL_COUNT; control++)
    {
        if (keys->ticks_left[control] > 0)
        {
            keys->ticks_left[control]--;
        }
        keys->ms_left[control] = (unsigned short) (keys->ms_left[control] > elapsed_ms ? keys->ms_left[control] - elapsed_ms : 0);
    }
}

/* tvOS's alone (TV-003 Task 8), so the other builds' objects stay as they were */
#ifdef GE_TVOS
const char *portRemoteHelpFor(const char *key)
{
    if (key != NULL && strcmp(key, "@bind") == 0)
    {
        return "Press, then a button to add. Hold a button to unbind.";
    }
    if (key != NULL && strcmp(key, "@about") == 0)
    {
        return "Build version, commit and timestamp.";   /* tvOS opens no links */
    }
    return NULL;
}

int portRemoteDlgStep(int pick, int n, int dir, int last)
{
    if (dir == last)
    {
        return pick;
    }
    if (dir == 2 && pick > 0)
    {
        return pick - 1;
    }
    if (dir == 1 && pick < n - 1)
    {
        return pick + 1;
    }
    return pick;
}

const char *portRemoteSkipPrompt(int is_remote)
{
    return is_remote ? "Press Play/Pause to Skip\n" : "Press Start to Skip\n";
}
#endif
