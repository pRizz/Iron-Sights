/* The Siri Remote's keys as a remote (TV-003 Task 5, owner decision
 * 2026-12-09). Where SDL opens no remote controller, as in the tvOS
 * simulator, the remote's presses arrive as keys (port_remote.h). This file
 * turns them into a virtual controller of the remote's shape (Apple's vendor
 * ID, the touch surface as the left stick, Select a, Menu b, Play/Pause x;
 * no right stick, no Start), so they take the Apple Remote layout and its
 * prompts as the remote does on a device. The virtual remote is attached at
 * the first such key, so a device whose remote SDL opens never shows it;
 * that first press only wakes it. A keyboard on a device would drive it
 * too. */
#if defined(GE_TVOS) && defined(GE_VIDEO)
#include <SDL3/SDL.h>

#include "port_console.h"
#include "port_remote.h"
#include "port_tvos_remote.h"

static PortRemoteKeys sKeys;
static SDL_Joystick *sRemote;
static int sWanted;
static int sFailed;

int portTvosRemoteKey(const SDL_KeyboardEvent *key)
{
    const int control = portRemoteKeyControl((int) key->scancode);

    if (control == PORT_REMOTE_CTL_NONE)
    {
        return 0;
    }
    if (key->type == SDL_EVENT_KEY_DOWN && !key->repeat)
    {
        portRemoteKeysPress(&sKeys, control);
        sWanted = 1;
    }
    else if (key->type == SDL_EVENT_KEY_UP)
    {
        portRemoteKeysRelease(&sKeys, control);
    }
    return 1;
}

/* The virtual remote, opened here so this file can set its controls. */
static void remoteAttach(void)
{
    SDL_VirtualJoystickDesc desc;
    SDL_JoystickID id;

    /* UPS-004: SDL3's names (SDL2: SDL_JoystickAttachVirtualEx and an index). South, east and
     * west are the remote's a, b and x. */
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = 2;
    desc.nbuttons = 3;
    desc.vendor_id = PORT_REMOTE_VENDOR;
    desc.product_id = 0x0004;
    desc.button_mask = (1u << SDL_GAMEPAD_BUTTON_SOUTH) | (1u << SDL_GAMEPAD_BUTTON_EAST)
                     | (1u << SDL_GAMEPAD_BUTTON_WEST);
    desc.axis_mask = (1u << SDL_GAMEPAD_AXIS_LEFTX) | (1u << SDL_GAMEPAD_AXIS_LEFTY);
    desc.name = "Siri Remote (keys)";
    id = SDL_AttachVirtualJoystick(&desc);
    if (id == 0)
    {
        sFailed = 1;
        portConLogf("ge: tvos: the remote's keys have no virtual remote: %s\n", SDL_GetError());
        return;
    }
    sRemote = SDL_OpenJoystick(id);
    if (sRemote == NULL)
    {
        sFailed = 1;
        portConLogf("ge: tvos: the virtual remote did not open: %s\n", SDL_GetError());
        return;
    }
    portConLogf("ge: tvos: the remote's keys drive a virtual remote\n");
}

void portTvosRemoteTick(void)
{
    int x;
    int y;

    if (!sWanted || sFailed)
    {
        return;
    }
    if (sRemote == NULL)
    {
        remoteAttach();
        if (sRemote == NULL)
        {
            return;
        }
    }
    /* virtual button indices follow the mask's order: a, b, x */
    SDL_SetJoystickVirtualButton(sRemote, 0, portRemoteKeysLevel(&sKeys, PORT_REMOTE_CTL_SELECT) != 0);
    SDL_SetJoystickVirtualButton(sRemote, 1, portRemoteKeysLevel(&sKeys, PORT_REMOTE_CTL_MENU) != 0);
    SDL_SetJoystickVirtualButton(sRemote, 2, portRemoteKeysLevel(&sKeys, PORT_REMOTE_CTL_PLAYPAUSE) != 0);
    portRemoteKeysAxes(&sKeys, &x, &y);
    SDL_SetJoystickVirtualAxis(sRemote, 0, (Sint16) x);
    SDL_SetJoystickVirtualAxis(sRemote, 1, (Sint16) y);
}

void portTvosRemoteTickConsume(void)
{
    static Uint64 last_ms;
    const Uint64 now_ms = SDL_GetTicks();
    const Uint64 elapsed_ms = last_ms != 0 ? now_ms - last_ms : 0;

    last_ms = now_ms;
    portRemoteKeysSettle(&sKeys, elapsed_ms > 60000 ? 60000u : (unsigned) elapsed_ms);
}
#endif
