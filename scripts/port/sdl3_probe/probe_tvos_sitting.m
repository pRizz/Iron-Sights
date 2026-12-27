/* UPS-000's Apple TV probe: the owner's sitting (T4, T7, and T8 by ear).
 *
 * The television's own screen says what to do, since the probe has no
 * other window: a label over the picture gives the step and the last input
 * that arrived. The screen is blue while Menu should reach the program
 * (the hint clear), green while it should go to tvOS and the Home screen
 * (the hint set), then grey. Only an input that can be the remote's Menu
 * answers the first two steps; the owner's first sitting counted a
 * keyboard's Y, so any other key is now shown and not counted. A step that
 * gets no answer in STEP_SECONDS is printed as unanswered and the next one
 * starts: in the simulator the remote's Back never reached the program, and
 * the sitting stood still. A tone plays, to be heard stopping at the Home
 * screen and starting on return. */
#import "probe_tvos.h"

bool gSitting, gHintSet;
static int sPhase;             /* 0 Menu with the hint clear, 1 with it set, 2 both answered */
static Uint64 sMenuWhileSetAt; /* when a press reached the program with the hint set */
static UILabel *sLabel;
static char sLast[200];
static Uint64 sStepStarted;
static int sOthers, sShownLeft = -1; /* inputs that were not Menu; the seconds last written on the screen */
#define STEP_SECONDS 60

static const char *const kScreen[3] = {
    "Step 1 of 3\nPress MENU (or Back) on the remote once",
    "Step 2 of 3\nPress MENU (or Back) once more.\nIf the Home screen shows, open \"SDL3 probe\" again",
    ("Step 3 of 3\nPress the remote's other buttons, then a controller's, and move a stick.\n"
     "Then press Control-C in Terminal"),
};
static const char *const kTerminal[3] = {
    ("step 1 of 3, blue screen: press Menu (or Back) on the remote once; the hint is clear, so it should reach "
     "the program"),
    ("step 2 of 3, green screen: press Menu once more; the hint is set, so it should go to the Home screen. If it "
     "does, open \"SDL3 probe\" again"),
    ("step 3 of 3, grey screen: press the remote's other buttons, then a controller's, and move a stick; then "
     "press Control-C here"),
};

static void show_step(void)
{
    UIView *root;
    if (!gSitting) return;
    if (!NSThread.isMainThread) {
        dispatch_async(dispatch_get_main_queue(), ^{ show_step(); });
        return;
    }
    root = ui_window().rootViewController.view;
    if (root == nil) return;
    if (sLabel == nil) {
        sLabel = [[UILabel alloc] initWithFrame:CGRectInset(root.bounds, 160, 90)];
        sLabel.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
        sLabel.numberOfLines = 0;
        sLabel.textAlignment = NSTextAlignmentCenter;
        sLabel.font = [UIFont boldSystemFontOfSize:54];
        sLabel.textColor = UIColor.whiteColor;
        [root addSubview:sLabel];
    }
    sShownLeft = sPhase < 2 ? STEP_SECONDS - (int)((SDL_GetTicks() - sStepStarted) / 1000) : -1;
    sLabel.text = [NSString stringWithFormat:@"%s%s%s%s", kScreen[sPhase],
                   sPhase < 2 ? [NSString stringWithFormat:@"\n(%d s left for this step)", sShownLeft].UTF8String : "",
                   sLast[0] != '\0' ? "\n\nLast input: " : "", sLast];
}

void sitting_phase(int phase)
{
    sPhase = phase;
    gHintSet = phase == 1;
    sMenuWhileSetAt = 0;
    sStepStarted = SDL_GetTicks();
    SDL_SetHint(SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS, gHintSet ? "1" : "0");
    if (!gSitting) return;
    say("probe: sitting: %s", kTerminal[phase]);
    show_step();
}

void sitting_input(const char *what, bool maybeMenu)
{
    const bool counted = sPhase < 2 && maybeMenu;
    if (!gSitting) return;
    SDL_snprintf(sLast, sizeof(sLast), "%s%s", what, sPhase < 2 && !maybeMenu ? " (not Menu: not counted)" : "");
    if (!counted) sOthers++;
    if (counted && sPhase == 0) {
        say("probe: T4-clear: yes: with SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS clear the press reached the program "
            "as %s", what);
        sitting_phase(1);
        return;
    }
    if (counted && sMenuWhileSetAt == 0) {
        say("probe: event: with the hint set the press reached the program as %s", what);
        sMenuWhileSetAt = SDL_GetTicks();
    }
    show_step();
}

void sitting_background(void)
{
    if (!gSitting || sPhase > 1) return;
    answer(sPhase == 1 ? "T4-set" : "T4-clear", sPhase == 1, "with SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS %s the "
           "program went to the background; a press had reached it first %d", sPhase == 1 ? "set" : "clear",
           (int)(sMenuWhileSetAt != 0));
    sitting_phase(sPhase + 1);
}

int sitting_run(bool audible)
{
    static const float colours[3][3] = { { 0.05f, 0.05f, 0.4f }, { 0.05f, 0.35f, 0.05f }, { 0.2f, 0.2f, 0.2f } };
    SDL_KeyboardID *keyboards;
    int count = 0;
    gSitting = true;
    tone_start(audible);
    keyboards = SDL_GetKeyboards(&count);
    SDL_free(keyboards);
    say("probe: note: sitting: %d keyboard(s) attached, SDL_HasKeyboard %d; SDL3's view sends a remote's press as a "
        "key only while none is (SDL_uikitview.m)", count, (int)SDL_HasKeyboard());
    sitting_phase(0);
    for (;;) {
        const int left = STEP_SECONDS - (int)((SDL_GetTicks() - sStepStarted) / 1000);
        if (sPhase < 2 && sMenuWhileSetAt == 0 && left <= 0) {
            say("probe: %s: unanswered: in %d s nothing that can be the remote's Menu reached the program and it did "
                "not go to the background; %d other input(s) arrived so far", sPhase == 1 ? "T4-set" : "T4-clear",
                STEP_SECONDS, sOthers);
            sitting_phase(sPhase + 1);
        } else if (sPhase < 2 && left != sShownLeft) {
            show_step();
        }
        if (sPhase == 1 && sMenuWhileSetAt != 0 && SDL_GetTicks() - sMenuWhileSetAt > 3000) {
            answer("T4-set", false, "with SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS set the press reached the program "
                   "and it was still in the foreground 3 s later");
            sitting_phase(2);
        }
        frames_for(1, colours[sPhase][0], colours[sPhase][1], colours[sPhase][2], NULL);
    }
}
