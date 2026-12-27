/* RetroAchievements pop-ups: the queue, the progress line and the
 * challenges (port_ra_toast.h, FORK-136, RA-003). Pure. */
#include <string.h>

#include "port_ra_toast.h"

#define FADE_IN_MS 200u
#define FADE_OUT_MS 400u
#define DRAWN_STEP_MAX_MS 250u

typedef struct Toast {
    int kind;
    int unseen;      /* pop-ups are off: it takes its turn only to ring */
    unsigned achievement;
    unsigned millis; /* how long it stays: its kind's time, longer for long text */
    char title[PORT_RA_TOAST_TITLE];
    char text[PORT_RA_TOAST_TEXT];
} Toast;

typedef struct Challenge {
    unsigned id;
    PortRaWhere named; /* the missions and the difficulty its description names */
    char title[PORT_RA_TOAST_TITLE];
    char text[PORT_RA_TOAST_TEXT];
} Challenge;

static Toast sQueue[PORT_RA_TOAST_QUEUE]; /* sQueue[0] is the one shown */
static int sCount;
static int sStarted;       /* sQueue[0] has been shown: sStartMs is when */
static unsigned sStartMs;
static int sProgress;
static char sProgressTitle[PORT_RA_TOAST_TITLE];
static char sProgressText[PORT_RA_TOAST_TEXT];
static Challenge sChallenges[PORT_RA_TOAST_CHALLENGES_KEPT];
static int sChallengeCount;
static int sLevel = -1;    /* the mission being played, PORT_RA_LEVEL_... */
static int sDifficulty = -1; /* and its difficulty, PORT_RA_DIFFICULTY_... */
static int sMarksWake = 1; /* the marks changed since the last view: they are whole again */
static unsigned sMarksMs;  /* when they last changed, on the view's clock */
static int sCards;         /* the challenges are open as cards since sCardsMs */
static int sCardsToggle;   /* the control was pressed since the last view */
static unsigned sCardsMs;
static int sPopups = PORT_RA_POPUPS_ALL; /* the Achievements page's settings */
static int sMarks = 1;

static const char *const sLabels[PORT_RA_TOAST_KINDS] = {
    "ACHIEVEMENT UNLOCKED", "NOT AWARDED",         "RETROACHIEVEMENTS", "GAME COMPLETED",
    "RETROACHIEVEMENTS",    "ACHIEVEMENTS PAUSED", "ACHIEVEMENTS ACTIVE", "CHALLENGE STARTED",
    "CHALLENGE ENDED",
};

/* An unlock and a challenge have a description to read: seven seconds. The
 * pause's end and a challenge's end were three: the owner found a lost
 * challenge's notice gone too soon in play, and both are five. */
static const unsigned sMillis[PORT_RA_TOAST_KINDS] = { 7000u, 5000u, 5000u, 8000u, 6000u, 6000u, 5000u, 7000u, 5000u };
#define READ_FREE_CHARACTERS 60u
#define READ_MS_A_CHARACTER 60u

const char *portRaToastLabel(int kind)
{
    return (kind >= 0 && kind < PORT_RA_TOAST_KINDS) ? sLabels[kind] : "";
}

unsigned portRaToastDrawnMs(unsigned host_ms)
{
    static unsigned drawn, last;
    static int begun;
    unsigned step = begun ? host_ms - last : 0u;

    if (step > DRAWN_STEP_MAX_MS) {
        step = DRAWN_STEP_MAX_MS;
    }
    begun = 1;
    last = host_ms;
    drawn += step;
    return drawn;
}

int portRaToastTop(int view_top, int reserved_bottom)
{
    const int top = view_top + 24;

    return reserved_bottom + 3 > top ? reserved_bottom + 3 : top;
}

unsigned portRaToastMillis(int kind)
{
    return (kind >= 0 && kind < PORT_RA_TOAST_KINDS) ? sMillis[kind] : 0u;
}

unsigned portRaToastTime(int kind, size_t characters)
{
    const unsigned base = portRaToastMillis(kind);
    unsigned more;

    if (characters <= READ_FREE_CHARACTERS) {
        return base;
    }
    more = (unsigned) (characters - READ_FREE_CHARACTERS) * READ_MS_A_CHARACTER;
    return more > base ? base * 2u : base + more;
}

int portRaToastWrap(const char *text, int width, PortRaToastMeasure measure, void *context, PortRaToastLine *lines,
                    int most)
{
    const char *at = text;
    int count = 0;

    if (text == NULL || measure == NULL || lines == NULL) {
        return 0;
    }
    while (*at == ' ') {
        at++;
    }
    while (*at != '\0' && count < most) {
        size_t best = 0, end = 0;

        while (count < most - 1) { /* the last line takes the rest unmeasured */
            int wide;

            for (end++; at[end] != '\0' && at[end] != ' '; end++) {
            }
            wide = measure(at, end, context);
            if (wide <= 0 || wide > width) {
                break;
            }
            best = end;
            if (at[end] == '\0') {
                break;
            }
        }
        if (best == 0) {
            best = strlen(at);
        }
        lines[count].start = at;
        lines[count].length = best;
        count++;
        for (at += best; *at == ' '; at++) {
        }
    }
    return count;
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
    sLevel = sDifficulty = -1;
    sCards = sCardsToggle = 0;
    sMarksWake = 1;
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

void portRaToastSettings(int popups, int marks)
{
    sPopups = popups < PORT_RA_POPUPS_OFF ? PORT_RA_POPUPS_OFF : popups > PORT_RA_POPUPS_ALL ? PORT_RA_POPUPS_ALL : popups;
    if ((marks != 0) != sMarks) {
        sMarks = marks != 0;
        sMarksWake = 1;
    }
}

/* 1 when the Achievement Pop-ups setting shows a pop-up of this kind. */
static int popupShown(int kind)
{
    if (sPopups == PORT_RA_POPUPS_ALL) {
        return 1;
    }
    return sPopups == PORT_RA_POPUPS_UNLOCKS && kind != PORT_RA_TOAST_LOGIN && kind != PORT_RA_TOAST_CHALLENGE &&
           kind != PORT_RA_TOAST_CHALLENGE_ENDED;
}

int portRaToastPush(int kind, const char *title, const char *maybe_text)
{
    return portRaToastPushFor(kind, title, maybe_text, 0u);
}

int portRaToastPushFor(int kind, const char *title, const char *maybe_text, unsigned achievement)
{
    Toast toast;
    int i;

    if (kind < 0 || kind >= PORT_RA_TOAST_KINDS) {
        return 0;
    }
    if (!popupShown(kind) && !portRaToastRings(kind)) {
        return 0;
    }
    memset(&toast, 0, sizeof(toast));
    toast.kind = kind;
    toast.achievement = achievement;
    toast.unseen = !popupShown(kind);
    toast.millis = portRaToastTime(kind, portRaToastAscii(toast.title, sizeof(toast.title), title) +
                                             portRaToastAscii(toast.text, sizeof(toast.text), maybe_text));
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
    if (toast.unseen) {
        toast.millis = PORT_RA_TOAST_UNSEEN_MS;
    }
    sQueue[sCount++] = toast;
    return 1;
}

int portRaToastHolds(unsigned achievement)
{
    int i;

    for (i = 0; achievement != 0u && i < sCount; i++) {
        if (sQueue[i].achievement == achievement) {
            return 1;
        }
    }
    return 0;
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

static int challengeShown(const Challenge *challenge)
{
    return portRaWhereShows(challenge->named, sLevel, sDifficulty);
}

void portRaToastMission(int level, int difficulty)
{
    sLevel = level;
    sDifficulty = difficulty;
    sMarksWake = 1;
}

void portRaToastCardsToggle(void)
{
    sCardsToggle = 1;
}

void portRaToastChallenge(unsigned id, const char *title, const char *maybe_text, PortRaWhere named, int on)
{
    int i;

    for (i = 0; i < sChallengeCount && sChallenges[i].id != id; i++) {
    }
    if (!on) {
        if (i < sChallengeCount) {
            sMarksWake |= challengeShown(&sChallenges[i]); /* a mark goes */
            memmove(&sChallenges[i], &sChallenges[i + 1], (size_t) (sChallengeCount - i - 1) * sizeof(sChallenges[0]));
            sChallengeCount--;
        }
        return;
    }
    if (i == sChallengeCount) {
        if (sChallengeCount == PORT_RA_TOAST_CHALLENGES_KEPT) {
            return; /* it is under way all the same; it has no mark */
        }
        sChallengeCount++;
        sMarksWake |= portRaWhereShows(named, sLevel, sDifficulty); /* a mark comes */
    }
    sChallenges[i].id = id;
    sChallenges[i].named = named;
    portRaToastAscii(sChallenges[i].title, sizeof(sChallenges[i].title), title);
    portRaToastAscii(sChallenges[i].text, sizeof(sChallenges[i].text), maybe_text);
}

int portRaToastChallengeAt(int index, unsigned *id, const char **title, int *shown)
{
    if (index < 0 || index >= sChallengeCount) {
        return 0;
    }
    if (id != NULL) {
        *id = sChallenges[index].id;
    }
    if (title != NULL) {
        *title = sChallenges[index].title;
    }
    if (shown != NULL) {
        *shown = challengeShown(&sChallenges[index]);
    }
    return 1;
}

void portRaToastIndicatorsClear(void)
{
    sProgress = 0;
    sChallengeCount = 0;
}

int portRaToastAny(void)
{
    int i;

    for (i = 0; i < sChallengeCount && !challengeShown(&sChallenges[i]); i++) {
    }
    /* a press with nothing to open is forgotten by the view, which this lets run */
    return sCount > 0 || (sProgress && sPopups == PORT_RA_POPUPS_ALL) || (sMarks && i < sChallengeCount) || sCardsToggle;
}

/* The marks' opacity this long after they last changed. */
static unsigned marksAlpha(unsigned quiet_ms)
{
    unsigned faded;

    if (quiet_ms <= PORT_RA_TOAST_MARKS_QUIET_MS) {
        return 255u;
    }
    faded = quiet_ms - PORT_RA_TOAST_MARKS_QUIET_MS;
    if (faded >= PORT_RA_TOAST_MARKS_FADE_MS) {
        return PORT_RA_TOAST_MARKS_DIM;
    }
    return 255u - (255u - PORT_RA_TOAST_MARKS_DIM) * faded / PORT_RA_TOAST_MARKS_FADE_MS;
}

/* How long open cards stay: as a pop-up's time, by what there is to read. */
static unsigned cardsTime(size_t characters)
{
    size_t more = characters > READ_FREE_CHARACTERS ? (characters - READ_FREE_CHARACTERS) * READ_MS_A_CHARACTER : 0;

    if (more > PORT_RA_TOAST_CARDS_MS) {
        more = PORT_RA_TOAST_CARDS_MS;
    }
    return PORT_RA_TOAST_CARDS_MS + (unsigned) more;
}

void portRaToastView(unsigned now_ms, PortRaToastView *out)
{
    int i;

    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    out->label = out->title = out->text = out->progress_title = out->progress_text = "";
    if (sCount > 0 && sStarted && now_ms - sStartMs >= sQueue[0].millis) {
        removeAt(0);
        sStarted = 0;
    }
    if (sCount > 0) {
        unsigned elapsed, total = sQueue[0].millis;

        if (!sStarted) {
            sStarted = 1;
            sStartMs = now_ms;
            out->began = 1;
        }
        elapsed = now_ms - sStartMs;
        out->popup = !sQueue[0].unseen;
        out->kind = sQueue[0].kind;
        out->achievement = sQueue[0].achievement;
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
    out->progress = sProgress && sPopups == PORT_RA_POPUPS_ALL;
    if (out->progress) {
        out->progress_title = sProgressTitle;
        out->progress_text = sProgressText;
    }
    {
        size_t characters = 0;

        for (i = 0; i < sChallengeCount; i++) {
            if (sMarks && out->challenges < PORT_RA_TOAST_CHALLENGES && challengeShown(&sChallenges[i])) {
                out->challenge_id[out->challenges] = sChallenges[i].id;
                out->challenge[out->challenges] = sChallenges[i].title;
                out->challenge_text[out->challenges] = sChallenges[i].text;
                out->challenges++;
                characters += strlen(sChallenges[i].title) + strlen(sChallenges[i].text);
            }
        }
        if (sCardsToggle) {
            sCardsToggle = 0;
            sCards = !sCards;
            sCardsMs = now_ms;
        }
        if (sCards && (out->challenges == 0 || now_ms - sCardsMs >= cardsTime(characters))) {
            sCards = 0; /* nothing left to show, or they have had their time */
        }
        if (sCards || sMarksWake) {
            sMarksWake = 0;
            sMarksMs = now_ms; /* open cards keep the marks whole for when they close */
        }
        out->cards = sCards;
        out->marks_alpha = marksAlpha(now_ms - sMarksMs);
    }
}
