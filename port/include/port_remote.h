#ifndef PORT_REMOTE_H
#define PORT_REMOTE_H

/* The Siri Remote as a controller (TV-003 Task 5, port/src/port_remote.c).
 * On an Apple TV, SDL opens the remote as a game controller; from tvOS 14
 * SDL reads every controller through its physical input profile and reports
 * vendor 0x05AC product 4 for each, the remote included, so the remote is
 * told apart by its shape: no right stick and no Start. Its touch surface is
 * leftx/lefty, its click a (on the second-generation remote the centre
 * of the clickpad; its ring is the d-pad), Menu b (a short pulse: it cannot
 * be held) and Play/Pause x (SDL 2.32.10's SDL_mfijoystick.m). The tvOS simulator has no
 * remote controller: there its buttons arrive as keys. */

/* SDL_GameControllerButton and SDL_GameControllerAxis values, which
 * input_pc.c checks against SDL's at compile time; this file needs no SDL. */
#define PORT_REMOTE_BUTTON_A 0
#define PORT_REMOTE_BUTTON_B 1
#define PORT_REMOTE_BUTTON_X 2
#define PORT_REMOTE_BUTTON_DPAD_UP 11
#define PORT_REMOTE_BUTTON_DPAD_DOWN 12
#define PORT_REMOTE_BUTTON_DPAD_LEFT 13
#define PORT_REMOTE_BUTTON_DPAD_RIGHT 14
#define PORT_REMOTE_AXIS_LEFTX 0
#define PORT_REMOTE_AXIS_LEFTY 1
#define PORT_REMOTE_VENDOR 0x05AC

/* 1 when a controller of VENDOR, with or without a right stick and a Start
 * button, is the remote: the match term "remote" in gamecontrollerdefault.txt. */
int portRemoteShape(unsigned vendor, int has_right_stick, int has_start);

/* How far a press on the clickpad's ring pushes the menu pointer, of the
 * 70 front.c lets a stick give it. */
#define PORT_REMOTE_RING_POINTER 60

/* The menu pointer's push from the ring's UP, DOWN, LEFT and RIGHT (1 held):
 * DX and DY, + right and down, as front.c's pointer reads its stick. Returns
 * 1 when the ring pushes it. In play the ring is the C buttons instead. */
int portRemoteRingPointer(int up, int down, int left, int right, int *dx, int *dy);

/* What player 1's slot holds, for portRemoteP1Taker. */
#define PORT_REMOTE_P1_EMPTY 0
#define PORT_REMOTE_P1_REMOTE 1
#define PORT_REMOTE_P1_CONTROLLER 2

/* On an Apple TV the remote is always connected first, so it holds player 1
 * and a controller woken later was player 2, which no menu answers (TV-004
 * Task 7, owner decision 2026-12-10). After a hotplug, the player slot whose
 * device should take player 1, or -1 to leave the slots: a controller
 * arriving (ADDED 1) in slot ARRIVED_SLOT, not the remote (ARRIVED_IS_REMOTE
 * 0), takes it from the remote (P1 PORT_REMOTE_P1_REMOTE); when a device
 * leaves (ADDED 0) player 1 empty, the remote in REMOTE_SLOT (-1 none) takes
 * it back. */
int portRemoteP1Taker(int added, int p1, int arrived_slot, int arrived_is_remote, int remote_slot);

/* What the remote calls SDL button BUTTON ("Select", "Menu", "Play/Pause",
 * "Clickpad Up" and the ring's other three), or
 * NULL for a button it does not have. */
const char *portRemoteButtonName(int button);

/* What the remote calls SDL axis AXIS pushed DIR (< 0 left or up): "Touch
 * Surface Left" and so on; NULL for an axis it does not have. */
const char *portRemoteAxisName(int axis, int dir);

/* 1 when BUTTON, pressed on a controller that IS_REMOTE, ends a bind capture
 * instead of being bound: Menu, which the remote sends as a pulse. */
int portRemoteCaptureCancels(int is_remote, int button);

/* The folder's "Press A" for a row that acts on Select, worded for the
 * remote when IS_REMOTE (it has no A). */
const char *portRemoteAcceptPrompt(int is_remote);

/* How to unbind in a capture, on tvOS: no player there has a Delete key
 * (the keyboard is never a player), and the remote's Menu ends the capture
 * (portRemoteCaptureCancels). */
const char *portRemoteUnbindHint(int is_remote);

/* tvOS's own help line for a folder row's help KEY (port_option_help.c),
 * or NULL to keep the shared one: the bind rows' line names no key, and
 * About's promises no links. */
const char *portRemoteHelpFor(const char *key);

/* A Yes / No box's answer after a stick push on tvOS: PICK of N answers, the
 * stick's direction now and last tick (0 rest, 1 right, 2 left, 3 down, 4 up).
 * A fresh push left or right steps once, as the keyboard does, since the
 * remote's swipes jump the crosshair past an answer's small box. */
int portRemoteDlgStep(int pick, int n, int dir, int last);

/* The credits' skip hint on tvOS: the remote's Start is Play/Pause. */
const char *portRemoteSkipPrompt(int is_remote);

/* THE REMOTE AS KEYS. Where SDL opens no remote controller (the tvOS
 * simulator), its presses arrive as these SDL scancodes (SDL_uikitview.m):
 * the clickpad and swipes as arrows, the click as Return, Menu as Escape and
 * Play/Pause as Pause. port_tvos_remote.c turns them into a virtual remote
 * of the shape above, so they work as the remote does on a device. */
#define PORT_REMOTE_SC_RETURN 40
#define PORT_REMOTE_SC_ESCAPE 41
#define PORT_REMOTE_SC_PAUSE 72
#define PORT_REMOTE_SC_RIGHT 79
#define PORT_REMOTE_SC_LEFT 80
#define PORT_REMOTE_SC_DOWN 81
#define PORT_REMOTE_SC_UP 82

enum
{
    PORT_REMOTE_CTL_NONE = -1,
    PORT_REMOTE_CTL_SELECT,
    PORT_REMOTE_CTL_MENU,
    PORT_REMOTE_CTL_PLAYPAUSE,
    PORT_REMOTE_CTL_UP,
    PORT_REMOTE_CTL_DOWN,
    PORT_REMOTE_CTL_LEFT,
    PORT_REMOTE_CTL_RIGHT,
    PORT_REMOTE_CTL_COUNT
};

/* A press stays down for at least PORT_REMOTE_MIN_HOLD_MS and at least
 * PORT_REMOTE_MIN_HOLD_TICKS game ticks: SDL releases a swipe's arrow at the
 * next event pump, and a quick click's press and release can arrive in one.
 * The game reads the stick from each tick's last controller sample, and the
 * first tick after a press may have read it before the press was polled;
 * the second cannot have, so a tap moves the stick for at least one tick.
 * The time keeps a tap the same length at 60 ticks a second (six ticks) as
 * on the simulator, whose ticks are 400 ms apart; a hold counted in ticks
 * alone crossed the whole screen there. Wall time, not game time, which
 * stops while the game is paused or its controls are locked. */
#define PORT_REMOTE_MIN_HOLD_MS 100
#define PORT_REMOTE_MIN_HOLD_TICKS 2

typedef struct
{
    unsigned char down[PORT_REMOTE_CTL_COUNT];
    unsigned char ticks_left[PORT_REMOTE_CTL_COUNT]; /* of the minimum hold */
    unsigned short ms_left[PORT_REMOTE_CTL_COUNT];   /* of the minimum hold */
} PortRemoteKeys;

/* The remote control SCANCODE stands for, or PORT_REMOTE_CTL_NONE. */
int portRemoteKeyControl(int scancode);

void portRemoteKeysPress(PortRemoteKeys *keys, int control);
void portRemoteKeysRelease(PortRemoteKeys *keys, int control);

/* 1 while CONTROL is held, or until its press's minimum hold is over. */
int portRemoteKeysLevel(const PortRemoteKeys *keys, int control);

/* The touch surface the arrows make: SDL axis values, y positive down. */
void portRemoteKeysAxes(const PortRemoteKeys *keys, int *x, int *y);

/* At each game tick, with the milliseconds since the last: one tick and
 * ELAPSED_MS of each minimum hold are over. */
void portRemoteKeysSettle(PortRemoteKeys *keys, unsigned elapsed_ms);

#endif
