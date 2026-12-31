/* A made-up DualSense for harness runs (FORK-149). GE_VPAD=<file> plugs one
 * of SDL's virtual gamepads into the game and plays the file's lines to it:
 * a session can then check what the game does with a pad, and what it sends
 * back, with no controller connected. Each rumble, light and trigger report
 * the game sends is logged as a "ge: vpad:" line with the poll it came on.
 * Never on without the variable, and never a player's setting.
 *
 * A line is a poll number (the game polls once a frame) and a command:
 *   100 button a 1              names as SDL_GetGamepadButtonFromString has them
 *   120 axis righttrigger 100   percent; sticks -100 to 100, triggers 0 to 100
 *   130 gyro 0 0.5 0            radians a second, held until the next gyro line
 *   140 touch 0.2 0.5           a finger at x y; "touch up" lifts it
 *   150 console cl_pad1_gyro 1  a console line
 *   160 focus 0                 the window lost (0) or gained (1) the focus
 *   170 unplug                  and "plug" puts it back
 *   180 quit                    ends the game as closing its window does
 * An empty line or one that starts with # is skipped. "type xbox" as the first
 * line plugs in an Xbox One pad instead, whose triggers rumble. */
#include "input_internal.h"

#if defined(__EMSCRIPTEN__) || defined(GE_TVOS)
void inputVirtualPadTick(void) {}
#else

#define VPAD_MAX_LINES 512
#define VPAD_LINE 120
#define DS5_RIGHT_TRIGGER 10
#define DS5_LEFT_TRIGGER 21

typedef struct
{
    int poll;
    char text[VPAD_LINE];
} VpadLine;

static VpadLine sLines[VPAD_MAX_LINES];
static int sLineCount;
static int sPoll;
static int sXbox;
static SDL_JoystickID sId;
static SDL_Joystick *sJoy;
static float sGyro[3];

static bool SDLCALL vpadRumble(void *user, Uint16 low, Uint16 high)
{
    (void) user;
    portConLogf("ge: vpad: poll %d ms %u rumble %u %u\n", sPoll, (unsigned) SDL_GetTicks(), low, high);
    return true;
}

static bool SDLCALL vpadRumbleTriggers(void *user, Uint16 left, Uint16 right)
{
    (void) user;
    portConLogf("ge: vpad: poll %d ms %u trigger rumble %u %u\n", sPoll, (unsigned) SDL_GetTicks(), left, right);
    return true;
}

static bool SDLCALL vpadLed(void *user, Uint8 r, Uint8 g, Uint8 b)
{
    (void) user;
    portConLogf("ge: vpad: poll %d light #%02X%02X%02X\n", sPoll, r, g, b);
    return true;
}

static void SDLCALL vpadPlayer(void *user, int index)
{
    (void) user;
    portConLogf("ge: vpad: poll %d player light %d\n", sPoll, index);
}

/* A DualSense report: which triggers it sets, their modes, and its motors. */
static bool SDLCALL vpadEffect(void *user, const void *data, int size)
{
    const Uint8 *d = data;

    (void) user;
    if (size < DS5_LEFT_TRIGGER + 11) return false;
    portConLogf("ge: vpad: poll %d effect enable %02X right %02X %02X %02X %02X left %02X motors %u %u\n",
                sPoll, d[0], d[DS5_RIGHT_TRIGGER], d[DS5_RIGHT_TRIGGER + 1], d[DS5_RIGHT_TRIGGER + 2],
                d[DS5_RIGHT_TRIGGER + 3], d[DS5_LEFT_TRIGGER], d[2], d[3]);
    return true;
}

static bool SDLCALL vpadSensors(void *user, bool on)
{
    (void) user;
    portConLogf("ge: vpad: poll %d sensors %s\n", sPoll, on ? "on" : "off");
    return true;
}

static void vpadPlug(void)
{
    static const SDL_VirtualJoystickTouchpadDesc touch = {2, {0, 0, 0}};
    static const SDL_VirtualJoystickSensorDesc sensors[2] = {{SDL_SENSOR_GYRO, 250.0f}, {SDL_SENSOR_ACCEL, 250.0f}};
    SDL_VirtualJoystickDesc desc;

    if (sJoy != NULL) return;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.vendor_id = sXbox ? 0x045E : 0x054C;
    desc.product_id = sXbox ? 0x02EA : 0x0CE6;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.axis_mask = (1u << SDL_GAMEPAD_AXIS_COUNT) - 1u;
    /* every button in the mask, so that a button's number is SDL's own */
    desc.nbuttons = sXbox ? SDL_GAMEPAD_BUTTON_DPAD_RIGHT + 1 : SDL_GAMEPAD_BUTTON_TOUCHPAD + 1;
    desc.button_mask = (1u << desc.nbuttons) - 1u;
    desc.name = sXbox ? "Harness Xbox One Controller" : "Harness DualSense";
    desc.SetPlayerIndex = vpadPlayer;
    desc.Rumble = vpadRumble;
    if (sXbox)
    {
        desc.RumbleTriggers = vpadRumbleTriggers;
    }
    else
    {
        desc.ntouchpads = 1;
        desc.touchpads = &touch;
        desc.nsensors = 2;
        desc.sensors = sensors;
        desc.SetLED = vpadLed;
        desc.SendEffect = vpadEffect;
        desc.SetSensorsEnabled = vpadSensors;
    }
    sId = SDL_AttachVirtualJoystick(&desc);
    sJoy = sId != 0 ? SDL_OpenJoystick(sId) : NULL;
    if (sJoy == NULL)
    {
        portConLogf("ge: vpad: could not plug it in: %s\n", SDL_GetError());
        return;
    }
    /* a virtual trigger rests at the axis's low end */
    SDL_SetJoystickVirtualAxis(sJoy, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, SDL_JOYSTICK_AXIS_MIN);
    SDL_SetJoystickVirtualAxis(sJoy, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, SDL_JOYSTICK_AXIS_MIN);
    portConLogf("ge: vpad: poll %d plugged in\n", sPoll);
}

static void vpadUnplug(void)
{
    if (sJoy == NULL) return;
    SDL_CloseJoystick(sJoy);
    sJoy = NULL;
    SDL_DetachVirtualJoystick(sId);
    portConLogf("ge: vpad: poll %d unplugged\n", sPoll);
}

static void vpadFocus(int on)
{
    SDL_Event event;

    SDL_zero(event);
    event.type = on ? SDL_EVENT_WINDOW_FOCUS_GAINED : SDL_EVENT_WINDOW_FOCUS_LOST;
    event.window.windowID = SDL_GetWindowID(gfx_sdl_get_window());
    SDL_PushEvent(&event);
}

static void vpadAxis(const char *name, float percent)
{
    const SDL_GamepadAxis axis = SDL_GetGamepadAxisFromString(name);
    const int trigger = axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER;
    const float value = trigger ? percent * 655.35f - 32768.0f : percent * 327.67f;

    if (axis == SDL_GAMEPAD_AXIS_INVALID) portConLogf("ge: vpad: no axis '%s'\n", name);
    else SDL_SetJoystickVirtualAxis(sJoy, axis, (Sint16) SDL_clamp(value, -32768.0f, 32767.0f));
}

static void vpadTouch(const char *text)
{
    static float x = 0.5f, y = 0.5f;
    const int down = SDL_sscanf(text, "touch %f %f", &x, &y) == 2;

    SDL_SetJoystickVirtualTouchpad(sJoy, 0, 0, down, x, y, down ? 1.0f : 0.0f);
}

static void vpadRun(const char *text)
{
    char name[32];
    float value;
    int on;

    portConLogf("ge: vpad: poll %d > %s\n", sPoll, text);
    if (SDL_strncmp(text, "console ", 8) == 0) { portConRunLine(text + 8); return; }
    if (SDL_sscanf(text, "focus %d", &on) == 1) { vpadFocus(on); return; }
    if (SDL_strcmp(text, "plug") == 0) { vpadPlug(); return; }
    if (SDL_strcmp(text, "quit") == 0)
    {
        SDL_Event event;
        SDL_zero(event);
        event.type = SDL_EVENT_QUIT;
        SDL_PushEvent(&event);
        return;
    }
    if (sJoy == NULL) return;
    if (SDL_strcmp(text, "unplug") == 0) vpadUnplug();
    else if (SDL_strncmp(text, "touch", 5) == 0) vpadTouch(text);
    else if (SDL_sscanf(text, "gyro %f %f %f", &sGyro[0], &sGyro[1], &sGyro[2]) == 3) return;
    else if (SDL_sscanf(text, "axis %31s %f", name, &value) == 2) vpadAxis(name, value);
    else if (SDL_sscanf(text, "button %31s %d", name, &on) == 2)
    {
        const SDL_GamepadButton button = SDL_GetGamepadButtonFromString(name);
        if (button == SDL_GAMEPAD_BUTTON_INVALID) portConLogf("ge: vpad: no button '%s'\n", name);
        else SDL_SetJoystickVirtualButton(sJoy, button, on != 0);
    }
    else portConLogf("ge: vpad: not understood: %s\n", text);
}

static void vpadLoad(const char *path)
{
    size_t size = 0;
    char *file = SDL_LoadFile(path, &size);
    char *next = NULL, *line;

    if (file == NULL)
    {
        portConLogf("ge: vpad: no script %s\n", path);
        return;
    }
    for (line = SDL_strtok_r(file, "\r\n", &next); line != NULL; line = SDL_strtok_r(NULL, "\r\n", &next))
    {
        int poll, used = 0;
        if (line[0] == '#') continue;
        if (SDL_strcmp(line, "type xbox") == 0) { sXbox = 1; continue; }
        if (SDL_sscanf(line, "%d %n", &poll, &used) < 1 || sLineCount >= VPAD_MAX_LINES) continue;
        sLines[sLineCount].poll = poll;
        SDL_strlcpy(sLines[sLineCount].text, line + used, VPAD_LINE);
        sLineCount++;
    }
    SDL_free(file);
}

/* Once a poll, from portInputPollTick, before the pads are read. */
void inputVirtualPadTick(void)
{
    static int state = -1, next;

    if (state < 0)
    {
        const char *path = getenv("GE_VPAD");
        state = path != NULL && path[0] != '\0';
        if (state)
        {
            vpadLoad(path);
            vpadPlug();
        }
    }
    if (!state) return;
    sPoll++;
    while (next < sLineCount && sLines[next].poll <= sPoll) vpadRun(sLines[next++].text);
    if (sJoy != NULL && !sXbox)
    {
        const float still[3] = {0.0f, SDL_STANDARD_GRAVITY, 0.0f};
        SDL_SendJoystickVirtualSensorData(sJoy, SDL_SENSOR_GYRO, SDL_GetTicksNS(), sGyro, 3);
        SDL_SendJoystickVirtualSensorData(sJoy, SDL_SENSOR_ACCEL, SDL_GetTicksNS(), still, 3);
    }
}
#endif
