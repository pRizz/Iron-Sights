/* The update probe's window watch (UPD-007 Task 1): lists the windows on the
 * screen again and again, so that a case can tell whether macOS showed
 * something while the probe ran. scripts/port/update_probe_screen.py
 * compiles, starts and reads it. It only looks: at a window's owner, process
 * and layer, never its title. macOS checks the caller's screen recording and
 * input permissions as it starts, with preflight queries, which never prompt.
 *
 *   update_probe_windows <ms between samples> <seconds at most>
 *
 * It ends when its standard input closes. Each sample is
 *
 *   sample<TAB><ms since 1970>
 *   window<TAB><pid><TAB><layer><TAB><owner>     one for each window */
#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static unsigned long long nowMs(clockid_t clock)
{
    return clock_gettime_nsec_np(clock) / 1000000ULL;
}

static int numberOf(CFDictionaryRef window, CFStringRef key)
{
    CFNumberRef number = CFDictionaryGetValue(window, key);
    int value = -1;

    if (number != NULL)
    {
        CFNumberGetValue(number, kCFNumberIntType, &value);
    }
    return value;
}

/* A tab or a line break in a name would split the line. */
static void printOwner(CFDictionaryRef window)
{
    CFStringRef name = CFDictionaryGetValue(window, kCGWindowOwnerName);
    char text[1024] = "(no name)";
    char *at;

    if (name != NULL && !CFStringGetCString(name, text, sizeof(text), kCFStringEncodingUTF8))
    {
        snprintf(text, sizeof(text), "(unreadable name)");
    }
    for (at = text; *at != '\0'; at++)
    {
        if ((unsigned char) *at < ' ')
        {
            *at = ' ';
        }
    }
    puts(text);
}

static int sample(void)
{
    CFArrayRef windows = CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly, kCGNullWindowID);
    CFIndex i;

    if (windows == NULL)
    {
        fprintf(stderr, "update probe windows: the window server gave no list\n");
        return 0;
    }
    printf("sample\t%llu\n", nowMs(CLOCK_REALTIME));
    for (i = 0; i < CFArrayGetCount(windows); i++)
    {
        CFDictionaryRef window = CFArrayGetValueAtIndex(windows, i);

        printf("window\t%d\t%d\t", numberOf(window, kCGWindowOwnerPID), numberOf(window, kCGWindowLayer));
        printOwner(window);
    }
    CFRelease(windows);
    return fflush(stdout) == 0;
}

int main(int argc, char **argv)
{
    struct pollfd input = {0, POLLIN, 0};
    const int interval = (argc == 3) ? atoi(argv[1]) : 0;
    const int seconds = (argc == 3) ? atoi(argv[2]) : 0;
    const unsigned long long deadline = nowMs(CLOCK_UPTIME_RAW) + (unsigned long long) seconds * 1000ULL;

    if (interval < 1 || seconds < 1)
    {
        fprintf(stderr, "usage: update_probe_windows <ms between samples> <seconds at most>\n");
        return 2;
    }
    while (nowMs(CLOCK_UPTIME_RAW) < deadline)
    {
        if (!sample())
        {
            return 1;
        }
        if (poll(&input, 1, interval) != 0)
        {
            return 0; /* closed: the runner has what it needs */
        }
    }
    fprintf(stderr, "update probe windows: still wanted after %d s\n", seconds);
    return 1;
}
