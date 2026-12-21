/* RetroAchievements pop-ups: the queue, the progress line and the
 * challenges (port_ra_toast.h, FORK-136, RA-003). Pure. */
#include <string.h>

#include "port_ra_toast.h"

#define FADE_IN_MS 200u
#define FADE_OUT_MS 400u

typedef struct Toast {
    int kind;
    char title[PORT_RA_TOAST_TITLE];
    char text[PORT_RA_TOAST_TEXT];
} Toast;

typedef struct Challenge {
    unsigned id;
    char title[PORT_RA_TOAST_TITLE];
} Challenge;

static Toast sQueue[PORT_RA_TOAST_QUEUE]; /* sQueue[0] is the one shown */
static int sCount;
static int sStarted;       /* sQueue[0] has been shown: sStartMs is when */
static unsigned sStartMs;
static int sProgress;
static char sProgressTitle[PORT_RA_TOAST_TITLE];
static char sProgressText[PORT_RA_TOAST_TEXT];
static Challenge sChallenges[PORT_RA_TOAST_CHALLENGES];
static int sChallengeCount;

static const char *const sLabels[PORT_RA_TOAST_KINDS] = {
    "ACHIEVEMENT UNLOCKED", "NOT AWARDED",         "RETROACHIEVEMENTS", "GAME COMPLETED",
    "RETROACHIEVEMENTS",    "ACHIEVEMENTS PAUSED", "ACHIEVEMENTS ACTIVE",
};

static const unsigned sMillis[PORT_RA_TOAST_KINDS] = { 5000u, 5000u, 5000u, 8000u, 6000u, 6000u, 3000u };

const char *portRaToastLabel(int kind)
{
    return (kind >= 0 && kind < PORT_RA_TOAST_KINDS) ? sLabels[kind] : "";
}

unsigned portRaToastMillis(int kind)
{
    return (kind >= 0 && kind < PORT_RA_TOAST_KINDS) ? sMillis[kind] : 0u;
}

/* One character of UTF-8 text as ASCII: returns how many bytes of text it
 * took and writes what stands for it (at most three characters) to out. */
static size_t asciiOne(const char *text, char out[4])
{
    const unsigned char c = (unsigned char) text[0];
    size_t length = 1;

    out[0] = '?';
    out[1] = '\0';
    if (c == '\n' || c == '\r' || c == '\t') {
        out[0] = ' ';
        return 1;
    }
    if (c >= 0x20 && c < 0x7f) {
        out[0] = (char) c;
        return 1;
    }
    if (c < 0xc0) {
        return 1; /* a control, or a continuation byte with no lead */
    }
    length = c >= 0xf0 ? 4 : c >= 0xe0 ? 3 : 2;
    {
        size_t i;

        for (i = 1; i < length; i++) {
            if (((unsigned char) text[i] & 0xc0) != 0x80) {
                return i; /* cut short: one '?' for what there was */
            }
        }
    }
    if (c == 0xe2 && (unsigned char) text[1] == 0x80) { /* U+2010 to U+2026: the typographic marks */
        switch ((unsigned char) text[2]) {
        case 0x98: case 0x99:
            out[0] = '\'';
            break;
        case 0x9c: case 0x9d:
            out[0] = '"';
            break;
        case 0x90: case 0x91: case 0x92: case 0x93: case 0x94:
            out[0] = '-';
            break;
        case 0xa6:
            memcpy(out, "...", 4);
            break;
        default:
            break;
        }
    }
    return length;
}

size_t portRaToastAscii(char *out, size_t size, const char *maybe_text)
{
    const char *text = maybe_text;
    size_t used = 0;

    if (out == NULL || size == 0) {
        return 0;
    }
    while (text != NULL && *text != '\0') {
        char piece[4];
        size_t n, taken = asciiOne(text, piece);

        for (n = 0; piece[n] != '\0'; n++) {
        }
        if (used + n >= size) {
            break;
        }
        memcpy(out + used, piece, n);
        used += n;
        text += taken;
    }
    out[used] = '\0';
    return used;
}

void portRaToastReset(void)
{
    sCount = 0;
    sStarted = 0;
    sProgress = 0;
    sChallengeCount = 0;
}

static int holdsItsPlace(int kind)
{
    return kind == PORT_RA_TOAST_UNLOCK || kind == PORT_RA_TOAST_COMPLETE;
}

int portRaToastRings(int kind)
{
    return kind == PORT_RA_TOAST_UNLOCK || kind == PORT_RA_TOAST_COMPLETE;
}

static void removeAt(int index)
{
    memmove(&sQueue[index], &sQueue[index + 1], (size_t) (sCount - index - 1) * sizeof(sQueue[0]));
    sCount--;
}

int portRaToastPush(int kind, const char *title, const char *maybe_text)
{
    Toast toast;
    int i;

    if (kind < 0 || kind >= PORT_RA_TOAST_KINDS) {
        return 0;
    }
    memset(&toast, 0, sizeof(toast));
    toast.kind = kind;
    portRaToastAscii(toast.title, sizeof(toast.title), title);
    portRaToastAscii(toast.text, sizeof(toast.text), maybe_text);
    for (i = 0; i < sCount; i++) {
        if (sQueue[i].kind == kind && strcmp(sQueue[i].title, toast.title) == 0) {
            return 0; /* already waiting */
        }
    }
    if (sCount == PORT_RA_TOAST_QUEUE) {
        for (i = 1; i < sCount && holdsItsPlace(sQueue[i].kind); i++) {
        }
        if (i == sCount) {
            return 0;
        }
        removeAt(i);
    }
    sQueue[sCount++] = toast;
    return 1;
}

void portRaToastProgress(const char *title, const char *measured)
{
    sProgress = 1;
    portRaToastAscii(sProgressTitle, sizeof(sProgressTitle), title);
    portRaToastAscii(sProgressText, sizeof(sProgressText), measured);
}

void portRaToastProgressHide(void)
{
    sProgress = 0;
}

void portRaToastChallenge(unsigned id, const char *title, int on)
{
    int i;

    for (i = 0; i < sChallengeCount && sChallenges[i].id != id; i++) {
    }
    if (!on) {
        if (i < sChallengeCount) {
            memmove(&sChallenges[i], &sChallenges[i + 1], (size_t) (sChallengeCount - i - 1) * sizeof(sChallenges[0]));
            sChallengeCount--;
        }
        return;
    }
    if (i == sChallengeCount) {
        if (sChallengeCount == PORT_RA_TOAST_CHALLENGES) {
            return; /* a fifth is under way all the same; it has no line */
        }
        sChallengeCount++;
    }
    sChallenges[i].id = id;
    portRaToastAscii(sChallenges[i].title, sizeof(sChallenges[i].title), title);
}

void portRaToastIndicatorsClear(void)
{
    sProgress = 0;
    sChallengeCount = 0;
}

int portRaToastAny(void)
{
    return sCount > 0 || sProgress || sChallengeCount > 0;
}

void portRaToastView(unsigned now_ms, PortRaToastView *out)
{
    int i;

    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    out->label = out->title = out->text = out->progress_title = out->progress_text = "";
    if (sCount > 0 && sStarted && now_ms - sStartMs >= sMillis[sQueue[0].kind]) {
        removeAt(0);
        sStarted = 0;
    }
    if (sCount > 0) {
        unsigned elapsed, total = sMillis[sQueue[0].kind];

        if (!sStarted) {
            sStarted = 1;
            sStartMs = now_ms;
            out->began = 1;
        }
        elapsed = now_ms - sStartMs;
        out->popup = 1;
        out->kind = sQueue[0].kind;
        out->label = sLabels[sQueue[0].kind];
        out->title = sQueue[0].title;
        out->text = sQueue[0].text;
        out->alpha = 255u;
        if (elapsed < FADE_IN_MS) {
            out->alpha = elapsed * 255u / FADE_IN_MS;
        } else if (total - elapsed < FADE_OUT_MS) {
            out->alpha = (total - elapsed) * 255u / FADE_OUT_MS;
        }
    }
    out->progress = sProgress;
    if (sProgress) {
        out->progress_title = sProgressTitle;
        out->progress_text = sProgressText;
    }
    out->challenges = sChallengeCount;
    for (i = 0; i < sChallengeCount; i++) {
        out->challenge[i] = sChallenges[i].title;
    }
}
