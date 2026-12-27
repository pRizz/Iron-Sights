/* UPS-000's Mac probe, the owner's sitting (scripts/port/upstream_1_1_0_ups_000.md,
 * M4, M5 and M8): the questions that need eyes and hands. `probe_mac sitting`
 * opens a window and walks through them; each step's instruction is the
 * window's title and a line on the terminal, and each answer is a line as the
 * hidden run's are. S skips a step, and closing the window ends the sitting. */
#include "probe_mac.h"

#include <stdio.h>
#include <string.h>

#define STEP_MS (sCheck ? 300 : 180000)
#define SHORT_MS 5000
/* SDL's DualSense output report (DS5EffectsState_t), as port_trigger_sdl.c fills it */
#define DS5_REPORT_SIZE 47
#define DS5_ENABLE_RIGHT_TRIGGER 0x04
#define DS5_RIGHT_TRIGGER_OFFSET 10
#define DS5_MODE_RESIST 0x01
#define DS5_MODE_OFF 0x05

static bool sCheck; /* `sitting-check`: the steps run to their deadlines with the window never shown */
static bool sSitting, sQuit, sEntered, sLeft, sClicked, sPressed, sPasteAsked, sDropped;
static int sKey, sKeys, sScancode, sPadButton;
static unsigned sKeyboard, sMouse;
static float sRelative[2];
static SDL_JoystickID sPad;
static char sDropKind[24];

void sitting_event(const SDL_Event *event)
{
    if (!sSitting) return;
    switch (event->type) {
    case SDL_EVENT_QUIT:
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        sQuit = true;
        break;
    case SDL_EVENT_KEY_DOWN:
        sKeys++;
        sScancode = (int)event->key.scancode;
        sKeyboard = (unsigned)event->key.which;
        if (event->key.scancode == SDL_SCANCODE_Y) sKey = 'y';
        if (event->key.scancode == SDL_SCANCODE_N) sKey = 'n';
        if (event->key.scancode == SDL_SCANCODE_S) sKey = 's';
        if (event->key.scancode == SDL_SCANCODE_V && (event->key.mod & SDL_KMOD_GUI)) sPasteAsked = true;
        break;
    case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
        sEntered = true;
        break;
    case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:
        sLeft = true;
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        sClicked = true;
        sMouse = (unsigned)event->button.which;
        break;
    case SDL_EVENT_MOUSE_MOTION:
        sRelative[0] += event->motion.xrel;
        sRelative[1] += event->motion.yrel;
        break;
    case SDL_EVENT_GAMEPAD_ADDED:
        SDL_OpenGamepad(event->gdevice.which);
        break;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        sPressed = true;
        sPad = event->gbutton.which;
        sPadButton = (int)event->gbutton.button;
        break;
    case SDL_EVENT_DROP_FILE: {
        const char *dot = event->drop.data != NULL ? strrchr(event->drop.data, '.') : NULL;
        SDL_strlcpy(sDropKind, dot != NULL ? dot : "(no extension)", sizeof(sDropKind));
        sDropped = true;
        break;
    }
    default:
        break;
    }
}

/* Shows INSTRUCTION, then pumps until *MAYBEFLAG, a Y or N key when KEYS, an
 * S, the window's closing or the deadline; returns 'f', 'y', 'n', 's', 'q'
 * or 't'. */
static int wait_for(const char *maybeInstruction, const bool *maybeFlag, bool keys, int ms)
{
    const Uint64 deadline = SDL_GetTicks() + (Uint64)ms;
    if (maybeInstruction != NULL) {
        SDL_SetWindowTitle(gWindow, maybeInstruction);
        printf("probe: sitting: %s\n", maybeInstruction);
        fflush(stdout);
    }
    sKey = 0;
    while (SDL_GetTicks() < deadline) {
        pump();
        if (sQuit) return 'q';
        if (maybeFlag != NULL && *maybeFlag) return 'f';
        if (sKey == 's' || (keys && sKey != 0)) return sKey;
        SDL_Delay(5);
    }
    return 't';
}

static void skipped(const char *question, int why)
{
    printf("probe: %s: skipped: %s\n", question,
           why == 's' ? "by the owner" : why == 'q' ? "the window was closed" : "nothing happened in time");
    fflush(stdout);
}

static bool full_screen_flag(void)
{
    return (SDL_GetWindowFlags(gWindow) & SDL_WINDOW_FULLSCREEN) != 0;
}

/* M4b: two halves, white and twice white, with the layer asking for values
 * above white as HDR Output does: once frames are on the screen, since the
 * game turns HDR Output on in play (port_macos_edr.c). The first sitting set
 * the switch before the first frame and the screen's headroom never rose, so
 * the step now times the headroom, which says whether macOS took the request,
 * before it asks what the owner sees. */
static void hdr_step(bool floatBuffer)
{
    const int settle = sCheck ? 100 : 1500, watch = sCheck ? 300 : 8000;
    struct probe_ns before, ns;
    double peak, roseAt = -1.0;
    Uint64 started;
    bool asked;
    int key;
    SDL_SetAtomicInt(&gScene, 1);
    wait_for("M4: wait a few seconds: the right half should turn brighter than the left", NULL, false, settle);
    probe_ns_read(ns_window(gWindow), &before);
    asked = probe_ns_set_edr(ns_window(gWindow), true);
    started = SDL_GetTicks();
    peak = before.headroom;
    do {
        wait_for(NULL, NULL, false, 100);
        probe_ns_read(ns_window(gWindow), &ns);
        if (ns.headroom > peak) peak = ns.headroom;
        if (roseAt < 0.0 && ns.headroom > before.headroom + 0.05) roseAt = (double)(SDL_GetTicks() - started) / 1000.0;
    } while (!sQuit && SDL_GetTicks() - started < (Uint64)watch && (roseAt < 0.0 || SDL_GetTicks() - started < 3000));
    answer("M4b-headroom", roseAt >= 0.0, "float back buffer %d; the switch was set %d ms after the scene was shown, "
           "on a %s behind a %s: taken %d, still set %d; the screen's headroom was %.2f before and at most %.2f in "
           "%.1f s (it first rose after %.1f s; -1 is never), of %.2f at most", (int)floatBuffer, settle,
           ns.layerClass, ns.viewClass, (int)asked, (int)ns.edrWanted, before.headroom, peak,
           (double)(SDL_GetTicks() - started) / 1000.0, roseAt, ns.potential);
    key = wait_for("M4: is the RIGHT half brighter than the left? Press Y or N (S skips)", NULL, true, STEP_MS);
    probe_ns_read(ns_window(gWindow), &ns);
    if (key == 'y' || key == 'n') {
        answer("M4b", key == 'y', "the owner pressed %c for whether the right half (2.0) is brighter than the left "
               "(1.0); screen headroom %.2f of %.2f then", key, ns.headroom, ns.potential);
    } else {
        skipped("M4b", key);
    }
    probe_ns_set_edr(ns_window(gWindow), false);
    SDL_SetAtomicInt(&gScene, 0);
    if (sKeys > 0) {
        answer("M8-keyboard", true, "%d key down event(s), the last scancode %d from keyboard id %u", sKeys,
               sScancode, sKeyboard);
    } else {
        skipped("M8-keyboard", key);
    }
}

/* M5a: the program enters the system's fullscreen and leaves it. */
static void fullscreen_self_step(void)
{
    struct probe_ns in, out;
    bool asked, flagIn, left;
    sEntered = sLeft = false;
    asked = SDL_SetWindowFullscreen(gWindow, true);
    wait_for("M5: the program is entering fullscreen, and leaves it by itself", &sEntered, false, SHORT_MS);
    probe_ns_read(ns_window(gWindow), &in);
    flagIn = full_screen_flag();
    wait_for(NULL, NULL, false, 1500);
    SDL_SetWindowFullscreen(gWindow, false);
    left = wait_for(NULL, &sLeft, false, SHORT_MS) == 'f';
    wait_for(NULL, NULL, false, 1000);
    probe_ns_read(ns_window(gWindow), &out);
    answer("M5a", asked && sEntered && in.fullScreen && flagIn && left && !out.fullScreen && !full_screen_flag(),
           "SDL_SetWindowFullscreen(true) -> %d, SDL_EVENT_WINDOW_ENTER_FULLSCREEN %d, the NSWindow in the system's "
           "fullscreen %d, SDL_WINDOW_FULLSCREEN %d; then (false): SDL_EVENT_WINDOW_LEAVE_FULLSCREEN %d, the "
           "NSWindow in fullscreen %d, the flag %d", (int)asked, (int)sEntered, (int)in.fullScreen, (int)flagIn,
           (int)left, (int)out.fullScreen, (int)full_screen_flag());
}

/* M5b: the green button takes the window in, SDL says so, and the program leaves. */
static void fullscreen_button_step(void)
{
    struct probe_ns in, out;
    bool flagIn, left;
    int key;
    sEntered = sLeft = false;
    key = wait_for("M5: click the green button, or press Control-Command-F, to enter fullscreen (S skips)",
                   &sEntered, false, STEP_MS);
    if (key != 'f') {
        probe_ns_read(ns_window(gWindow), &in);
        if (!in.fullScreen) { skipped("M5b", key); return; }
    }
    wait_for(NULL, NULL, false, 1500);
    probe_ns_read(ns_window(gWindow), &in);
    flagIn = full_screen_flag();
    SDL_SetWindowFullscreen(gWindow, false);
    left = wait_for("M5: the program is leaving the fullscreen the button entered", &sLeft, false, SHORT_MS) == 'f';
    wait_for(NULL, NULL, false, 1000);
    probe_ns_read(ns_window(gWindow), &out);
    answer("M5b", in.fullScreen && sEntered && flagIn && left && !out.fullScreen,
           "after the green button: the NSWindow in the system's fullscreen %d, SDL_EVENT_WINDOW_ENTER_FULLSCREEN "
           "%d, SDL_WINDOW_FULLSCREEN %d; the program's SDL_SetWindowFullscreen(false) then: "
           "SDL_EVENT_WINDOW_LEAVE_FULLSCREEN %d, the NSWindow in fullscreen %d", (int)in.fullScreen,
           (int)sEntered, (int)flagIn, (int)left, (int)out.fullScreen);
}

static void mouse_step(void)
{
    bool relative, moved = false;
    Uint64 deadline;
    int key;
    sClicked = false;
    key = wait_for("M8: click inside this window, then move the mouse (S skips)", &sClicked, false, STEP_MS);
    if (key != 'f') { skipped("M8-mouse", key); return; }
    relative = SDL_SetWindowRelativeMouseMode(gWindow, true);
    sRelative[0] = sRelative[1] = 0.0f;
    deadline = SDL_GetTicks() + 10000;
    while (!moved && !sQuit && SDL_GetTicks() < deadline) {
        pump();
        moved = sRelative[0] * sRelative[0] + sRelative[1] * sRelative[1] > 400.0f;
        SDL_Delay(5);
    }
    answer("M8-mouse", relative && moved, "SDL_SetWindowRelativeMouseMode -> %d, relative motion %.0f,%.0f from "
           "mouse id %u", (int)relative, sRelative[0], sRelative[1], sMouse);
    SDL_SetWindowRelativeMouseMode(gWindow, false);
}

static bool send_trigger(SDL_Gamepad *pad, Uint8 mode)
{
    Uint8 report[DS5_REPORT_SIZE] = { 0 };
    report[0] = DS5_ENABLE_RIGHT_TRIGGER;
    report[DS5_RIGHT_TRIGGER_OFFSET] = mode;
    report[DS5_RIGHT_TRIGGER_OFFSET + 1] = 0x40; /* where the pull starts to resist */
    report[DS5_RIGHT_TRIGGER_OFFSET + 2] = 0xFF; /* how hard */
    return SDL_SendGamepadEffect(pad, report, sizeof(report));
}

static void controller_step(void)
{
    SDL_Gamepad *pad;
    bool sent;
    int key;
    sPressed = false;
    key = wait_for("M8: press any button on a controller (S skips)", &sPressed, false, STEP_MS);
    if (key != 'f') { skipped("M8-controller", key); return; }
    pad = SDL_GetGamepadFromID(sPad);
    answer("M8-controller", pad != NULL, "gamepad \"%s\", type %s, button %d down", SDL_GetGamepadName(pad),
           SDL_GetGamepadStringForType(SDL_GetGamepadType(pad)), sPadButton);
    if (pad == NULL) return;
    sent = SDL_RumbleGamepad(pad, 0xC000, 0xC000, 600);
    key = wait_for("M8: did the controller rumble? Press Y or N (S skips)", NULL, true, STEP_MS);
    if (key == 'y' || key == 'n') {
        answer("M8-rumble", sent && key == 'y', "SDL_RumbleGamepad -> %d, the owner pressed %c", (int)sent, key);
    } else {
        skipped("M8-rumble", key);
    }
    if (SDL_GetGamepadType(pad) != SDL_GAMEPAD_TYPE_PS5) {
        printf("probe: M8-trigger: skipped: the controller is not a DualSense\n");
        return;
    }
    sent = send_trigger(pad, DS5_MODE_RESIST);
    key = wait_for("M8: pull R2 slowly: does it resist partway down? Press Y or N (S skips)", NULL, true, STEP_MS);
    send_trigger(pad, DS5_MODE_OFF);
    if (key == 'y' || key == 'n') {
        answer("M8-trigger", sent && key == 'y', "SDL_SendGamepadEffect with the %d-byte DualSense report -> %d, "
               "the owner pressed %c", DS5_REPORT_SIZE, (int)sent, key);
    } else {
        skipped("M8-trigger", key);
    }
}

/* The clipboard's text is measured and never printed. */
static void clipboard_step(void)
{
    char *text;
    size_t length;
    int key;
    sPasteAsked = false;
    key = wait_for("M8: with some text copied, press Command-V here (S skips)", &sPasteAsked, false, STEP_MS);
    if (key != 'f') { skipped("M8-clipboard", key); return; }
    text = SDL_GetClipboardText();
    length = text != NULL ? strlen(text) : 0;
    SDL_free(text);
    answer("M8-clipboard", length > 0 && (long)length == probe_ns_clipboard_length(),
           "SDL_HasClipboardText %d, SDL_GetClipboardText gave %zu bytes and the pasteboard's own text is %ld bytes",
           (int)SDL_HasClipboardText(), length, probe_ns_clipboard_length());
}

static void box_step(void)
{
    const SDL_MessageBoxButtonData buttons[] = {
        { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Yes" },
        { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "No" },
    };
    const SDL_MessageBoxData box = { SDL_MESSAGEBOX_INFORMATION, gWindow, "SDL3 probe",
                                     "M8: a message box with two buttons. Press either.", 2, buttons, NULL };
    int pressed = -1;
    bool shown;
    if (sQuit) { skipped("M8-box", 'q'); return; }
    printf("probe: sitting: M8: a message box with two buttons opens; press either\n");
    fflush(stdout);
    shown = SDL_ShowMessageBox(&box, &pressed);
    answer("M8-box", shown && (pressed == 0 || pressed == 1), "SDL_ShowMessageBox -> %d%s%s, the button pressed "
           "was %s", (int)shown, shown ? "" : ": ", shown ? "" : SDL_GetError(),
           pressed == 1 ? "Yes" : pressed == 0 ? "No" : "neither");
}

static void drop_step(void)
{
    int key;
    sDropped = false;
    key = wait_for("M8: drag any file from the Finder onto this window (S skips)", &sDropped, false, STEP_MS);
    if (key != 'f') { skipped("M8-drop", key); return; }
    answer("M8-drop", true, "SDL_EVENT_DROP_FILE arrived with a path ending %s", sDropKind);
}

static void tone_step(void)
{
    SDL_AudioStream *tone = tone_start(true);
    const int key = wait_for("Tone: did you hear a two-second tone? Press Y or N (S skips)", NULL, true, STEP_MS);
    if (key == 'y' || key == 'n') {
        answer("tone", tone != NULL && key == 'y', "an audible tone was queued %d, the owner pressed %c",
               (int)(tone != NULL), key);
    } else {
        skipped("tone", key);
    }
}

int sitting_run(bool check, bool onlyHdr)
{
    GLint type = 0;
    SDL_Thread *thread;
    sSitting = true;
    sCheck = check;
    /* a float back buffer, as a game launched with HDR Output on asks for */
    if (!make_window("SDL3 probe", check, true)) {
        answer("M4b", false, "no window with a float back buffer: %s", SDL_GetError());
        return 1;
    }
    glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER, GL_BACK_LEFT, GL_FRAMEBUFFER_ATTACHMENT_COMPONENT_TYPE,
                                          &type);
    if (!check) SDL_RaiseWindow(gWindow);
    thread = start_render_thread();
    hdr_step(type == GL_FLOAT);
    if (onlyHdr) {
        stop_render_thread(thread);
        printf("probe: sitting done\n");
        SDL_Quit();
        return 0;
    }
    if (!check) {
        fullscreen_self_step();
        fullscreen_button_step();
    }
    mouse_step();
    controller_step();
    clipboard_step();
    if (!check) box_step();
    drop_step();
    if (!check) tone_step();
    stop_render_thread(thread);
    printf("probe: sitting done\n");
    SDL_Quit();
    return 0;
}
