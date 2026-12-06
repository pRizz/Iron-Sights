/* ROM-free driver for port/src/port_whats_new.c (FORK-117). The harness
 * (test_whats_new_game.sh) builds it against a list of its own and runs it
 * once a case: the module reads its record once a process.
 *
 *     driver ROOT [update] [open] [button]
 *     driver urls ADDRESS...
 *
 * prints what the module says for the folder ROOT/Data/Saves: with "update"
 * after portWhatsNewAfterUpdate, with "open" after portWhatsNewOpened. */
#include <stdio.h>
#include <string.h>

static const char *sRoot;
static int sShowResult, sShowCalls;   /* what the stand-in opener answers, and how often it was asked */

/* port_whats_new_ui.c's opener, which needs the game and a browser */
int portWhatsNewShowFullList(void)
{
    sShowCalls++;
    return sShowResult;
}

const char *portRootPath(const char *name)
{
    static char path[1024];

    snprintf(path, sizeof(path), "%s/%s", sRoot, name);
    return path;
}

#include "../../port/src/port_whats_new.c"

/* screen: the rows shown at once. split counts a heading or date left at a
 * screen's foot; cut counts a change whose later row starts a screen, which a
 * change longer than a watch screen cannot avoid. */
static void printPage(const char *name, int width, int screen)
{
    const char *line;
    int i, widest = 0, split = 0, cut = 0;

    for (i = 0; (line = portWhatsNewPageLine(width, i)) != NULL; i++) {
        const int length = (int) strlen(line) - 1;

        if (line[length] != '\n') {
            printf("%s line %d does not end its row\n", name, i);
        }
        widest = length > widest ? length : widest;
        if (i % screen == screen - 1 && length > 0 && line[0] != '-' && line[0] != ' '
            && portWhatsNewPageLine(width, i + 1) != NULL) {
            split++;
        }
        if (i % screen == 0 && line[0] == ' ') {
            cut++;
        }
    }
    /* rows of the last screen left under the closing line, for the sheet's button */
    printf("%s: room=%d\n", name, (screen - i % screen) % screen);
    printf("%s: split=%d\n", name, split);
    printf("%s: cut=%d\n", name, cut);
    printf("%s: rows=%d widest=%d\n", name, i, widest);
    printf("%s: first=%s", name, portWhatsNewPageLine(width, 0));
    printf("%s: second=%s", name, i > 1 ? portWhatsNewPageLine(width, 1) : "\n");
    printf("%s: last=%s", name, portWhatsNewPageLine(width, i - 1));
}

/* The address the button opens, made from the one a build knows itself by. */
static void printUrl(const char *releases)
{
    char url[64], small[40];
    const int made = portWhatsNewFullListUrl(releases, url, (int) sizeof(url));

    printf("url: %s -> %d %s\n", releases != NULL ? releases : "(null)", made, url);
    if (made && (portWhatsNewFullListUrl(releases, small, (int) sizeof(small)) || small[0] != '\0')) {
        printf("url: %s fits %d bytes\n", releases, (int) sizeof(small));
    }
}

/* The button: its words follow what the last press came to, a press asks the
 * opener once, and opening the page puts the first words back. */
static void printButton(void)
{
    static const int results[] = { PORT_WHATS_NEW_SHOWN_OPENED, PORT_WHATS_NEW_SHOWN_LINK,
                                   PORT_WHATS_NEW_SHOWN_FAILED };
    int i;

    printf("button: %s", portWhatsNewPage.action_label(0));
    printf("button: second=%s\n", portWhatsNewPage.action_label(1) != NULL ? "yes" : "none");
    printf("button: files=%d help=%s\n", portWhatsNewPage.has_files(), portWhatsNewPage.help_get);
    for (i = 0; i < 3; i++) {
        sShowResult = results[i];
        portWhatsNewPage.primary_action();
        printf("button: after %d=%s", results[i], portWhatsNewOpenLabel());
    }
    printf("button: asked=%d\n", sShowCalls);
    portWhatsNewOpened();
    printf("button: reopened=%s", portWhatsNewOpenLabel());
}

int main(int argc, char **argv)
{
    int i, screens = 0;

    if (argc < 2) {
        return 2;
    }
    if (strcmp(argv[1], "urls") == 0) {   /* no folder is read */
        for (i = 2; i < argc; i++) {
            printUrl(argv[i]);
        }
        printUrl(NULL);
        return 0;
    }
    sRoot = argv[1];
    for (i = 2; i < argc; i++) {
        if (strcmp(argv[i], "update") == 0) {
            portWhatsNewAfterUpdate();
        }
    }
    printf("new=%d unread=%d\n", portWhatsNewNewCount(), portWhatsNewUnread());
    for (i = 2; i < argc; i++) {
        if (strcmp(argv[i], "open") == 0) {
            portWhatsNewOpened();
            printf("opened: new=%d unread=%d\n", portWhatsNewNewCount(), portWhatsNewUnread());
        }
    }
    printPage("sheet", PORT_WHATS_NEW_SHEET_WIDTH, PORT_WHATS_NEW_SHEET_ROWS);
    printPage("watch", PORT_WHATS_NEW_WATCH_WIDTH, PORT_WHATS_NEW_WATCH_ROWS);
    /* the watch's button goes round every screen and back to the first */
    printf("watch: %s", portWhatsNewWatchActionLabel());
    do {
        portWhatsNewWatchAction();
        screens++;
    } while (strncmp(portWhatsNewWatchActionLabel(), "More (1 ", 8) != 0 && screens < 100);
    printf("watch: screens=%d\n", screens);
    printf("watch: row0=%s", portWhatsNewWatchLine(0));
    for (i = 2; i < argc; i++) {
        if (strcmp(argv[i], "button") == 0) {
            printButton();
        }
    }
    return 0;
}
