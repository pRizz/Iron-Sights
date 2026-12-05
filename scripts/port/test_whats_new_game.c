/* ROM-free driver for port/src/port_whats_new.c (FORK-117). The harness
 * (test_whats_new_game.sh) builds it against a list of its own and runs it
 * once a case: the module reads its record once a process.
 *
 *     driver ROOT [update] [open]
 *
 * prints what the module says for the folder ROOT/Data/Saves: with "update"
 * after portWhatsNewAfterUpdate, with "open" after portWhatsNewOpened. */
#include <stdio.h>
#include <string.h>

static const char *sRoot;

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
    printf("%s: split=%d\n", name, split);
    printf("%s: cut=%d\n", name, cut);
    printf("%s: rows=%d widest=%d\n", name, i, widest);
    printf("%s: first=%s", name, portWhatsNewPageLine(width, 0));
    printf("%s: second=%s", name, i > 1 ? portWhatsNewPageLine(width, 1) : "\n");
    printf("%s: last=%s", name, portWhatsNewPageLine(width, i - 1));
}

int main(int argc, char **argv)
{
    int i, screens = 0;

    if (argc < 2) {
        return 2;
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
    return 0;
}
