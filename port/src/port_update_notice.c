/* The rules of the pop-up that says the app was moved (port_update_notice.h,
 * FORK-095 UPD-007). */
#include <stdio.h>
#include <string.h>

#include "port_update.h"
#include "port_update_notice.h"

/* In 60ths of a second, as PORT_UPDATE_NOTICE_FRAMES. */
#define FADE_IN_FRAMES 20
#define FADE_OUT_FRAMES 40

int portUpdateNoticeOwed(const char *movedTo, const char *told, const char *running)
{
    return movedTo[0] != '\0' && strcmp(movedTo, running) == 0 && strcmp(movedTo, told) != 0;
}

int portUpdateNoticeAlpha(int frame)
{
    const int left = PORT_UPDATE_NOTICE_FRAMES - frame;

    if (frame < 0 || left <= 0) {
        return 0;
    }
    if (frame < FADE_IN_FRAMES) {
        return 255 * frame / FADE_IN_FRAMES;
    }
    return left < FADE_OUT_FRAMES ? 255 * left / FADE_OUT_FRAMES : 255;
}

float portUpdateNoticeAdvance(float at, float ticks)
{
    const float next = at + ticks;

    return next < (float) PORT_UPDATE_NOTICE_FRAMES ? next : -1.0f;
}

int portUpdateNoticeOldDeletable(const char *movedFrom)
{
    /* A disk image's app cannot be deleted. A translocated path is macOS's
     * copy of an app whose own path cannot be learned, so nothing is said of
     * it. */
    return movedFrom[0] != '\0' && !portUpdateStartsWith(movedFrom, "/Volumes/") &&
           strstr(movedFrom, "/AppTranslocation/") == NULL;
}

const char *portUpdateNoticePlace(const char *runsFrom)
{
    if (strcmp(runsFrom, "/Applications") == 0) {
        return "Applications";
    }
    return strcmp(runsFrom, "~/Applications") == 0 ? "your Applications folder" : runsFrom;
}

const char *portUpdateNoticeHeading(void)
{
    return "MOVED TO APPLICATIONS";
}

void portUpdateNoticeBody(char *out, size_t size, const char *place, int oldDeletable)
{
    snprintf(out, size, "Iron Sights now runs from %s so it can update itself. %s"
             "To turn updates off: Iron Sights > System > Updates",
             place, oldDeletable ? "The old copy can be deleted. " : "");
}

void portUpdateNoticeRemoved(char *out, size_t size, const char *app)
{
    const char *end = strrchr(app, '/'), *name = app;
    const char *at;

    /* The last folder's name, as the Updates page names one that is no
     * Applications folder; both of those end in that word. The disk's top has
     * none: "/", as the log's line says it. */
    for (at = app; end != NULL && at < end; at++) {
        if (*at == '/') {
            name = at + 1;
        }
    }
    if (end == app) {
        end = app + 1;
    }
    snprintf(out, size, "The update could not start, so Iron Sights was removed from %.*s. "
             "Open your other copy of the game to keep playing.", end != NULL ? (int) (end - name) : 0, name);
}

/* The first space at or after AT, or the text's end. */
static char *wordEnd(char *at)
{
    while (*at != '\0' && *at != ' ') {
        at++;
    }
    return at;
}

/* Where the line that begins at AT ends: after as many words as fit, and one at
 * least. */
static char *lineEnd(char *at, int width, PortUpdateNoticeMeasure measure)
{
    char *end = wordEnd(at);

    while (*end != '\0') {
        char *next = wordEnd(end + 1);
        const char kept = *next;
        int fits;

        *next = '\0';
        fits = measure(at) <= width;
        *next = kept;
        if (!fits) {
            break;
        }
        end = next;
    }
    return end;
}

int portUpdateNoticeWrap(char *text, int width, PortUpdateNoticeMeasure measure, const char **lines, int most)
{
    char *at = text;
    int count = 0;

    while (count < most && *at != '\0') {
        char *end;

        lines[count++] = at;
        if (count == most) {
            break;
        }
        end = lineEnd(at, width, measure);
        at = end;
        if (*end != '\0') {
            *end = '\0';
            at = end + 1;
        }
    }
    return count;
}
