/* The damaged-save guard (port_save_guard.c, FORK-148): a save that is one is left alone, one
 * that is not is kept under another name and the backup takes its place. argv[1] is an empty
 * folder the driver may fill. */
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "../../port/src/port_save_guard.c"

static char lastLog[2048];
static int logLines;
void portConLogf(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(lastLog, sizeof(lastLog), fmt, args);
    va_end(args);
    logLines++;
}

static const char WHOLE[] = "; Project Midas save\n[save]\nversion=4\n\n[folder1]\nbond=0\ndam.agent=75\n";
static const char OLDER[] = "[save]\nversion=4\n\n[folder1]\nbond=0\ndam.agent=90\n";
static const char NO_FOLDER[] = "[save]\nversion=4\nsome text a full disk left\n";

static char dir[900];
static const char *in(const char *name)
{
    static char path[4][1024];
    static int next;
    char *out = path[next++ & 3];
    snprintf(out, sizeof(path[0]), "%s/%s", dir, name);
    return out;
}

static void put(const char *name, const char *bytes, size_t size)
{
    FILE *fp = fopen(in(name), "wb");
    assert(fp != NULL);
    assert(fwrite(bytes, 1, size, fp) == size);
    assert(fclose(fp) == 0);
}

static int holds(const char *name, const char *bytes, size_t size)
{
    char got[512];
    size_t n;
    FILE *fp = fopen(in(name), "rb");
    if (fp == NULL) return 0;
    n = fread(got, 1, sizeof(got), fp);
    fclose(fp);
    return n == size && memcmp(got, bytes, size) == 0;
}

static int there(const char *name) { return guardExists(in(name)); }

static void clear(void)
{
    static const char *const names[] = { "midas.sav", "midas.sav.bak", "midas.sav.damaged", "midas.sav.damaged-2",
        "midas.sav.damaged-3", "midas.sav.damaged-4", "midas.sav.damaged-5", "midas.sav.damaged-6",
        "midas.sav.damaged-7", "midas.sav.damaged-8", "midas.sav.damaged-9" };
    size_t i;
    for (i = 0; i < sizeof(names) / sizeof(names[0]); i++) remove(in(names[i]));
    logLines = 0;
    lastLog[0] = '\0';
}

static void testWholeAndAbsent(void)
{
    /* no save at all: a first start, nothing touched, nothing said */
    clear();
    assert(portSaveGuardBeforeLoad(in("midas.sav")) == PORT_SAVE_GUARD_WHOLE);
    assert(!there("midas.sav") && !there("midas.sav.damaged") && logLines == 0);
    assert(portSaveGuardOpen(in("midas.sav")) == NULL);
    /* a save, with a damaged backup beside it: both left as they are */
    put("midas.sav", WHOLE, sizeof(WHOLE) - 1);
    put("midas.sav.bak", "", 0);
    assert(portSaveGuardBeforeLoad(in("midas.sav")) == PORT_SAVE_GUARD_WHOLE);
    assert(holds("midas.sav", WHOLE, sizeof(WHOLE) - 1) && holds("midas.sav.bak", "", 0));
    assert(!there("midas.sav.damaged") && logLines == 0);
    /* a folder heading is all the reader needs; an indented one counts, folder 5 does not */
    put("midas.sav", "  [folder4]\n", 12);
    assert(portSaveGuardWhole(in("midas.sav")));
    put("midas.sav", "[folder5]\n[folder0]\n[folders]\n", 30);
    assert(!portSaveGuardWhole(in("midas.sav")));
}

static void testRestored(void)
{
    static const char ZEROS[64];
    FILE *fp;
    char line[64];
    /* an emptied file: kept, and the backup read in its place */
    clear();
    put("midas.sav", "", 0);
    put("midas.sav.bak", OLDER, sizeof(OLDER) - 1);
    assert(portSaveGuardBeforeLoad(in("midas.sav")) == PORT_SAVE_GUARD_RESTORED);
    assert(holds("midas.sav", OLDER, sizeof(OLDER) - 1) && holds("midas.sav.bak", OLDER, sizeof(OLDER) - 1));
    assert(holds("midas.sav.damaged", "", 0) && logLines == 1 && strstr(lastLog, "midas.sav.damaged") != NULL);
    /* a zeroed file, with a folder heading after the zeros: a second name, the first kept */
    put("midas.sav", ZEROS, sizeof(ZEROS));
    fp = fopen(in("midas.sav"), "ab");
    assert(fp != NULL && fputs("[folder1]\n", fp) >= 0 && fclose(fp) == 0);
    fp = portSaveGuardOpen(in("midas.sav"));
    assert(fp != NULL && fgets(line, sizeof(line), fp) != NULL && strcmp(line, "[save]\n") == 0);
    fclose(fp);
    assert(holds("midas.sav.damaged", "", 0) && there("midas.sav.damaged-2") && logLines == 2);
    /* text with no folder in it */
    put("midas.sav", NO_FOLDER, sizeof(NO_FOLDER) - 1);
    assert(portSaveGuardBeforeLoad(in("midas.sav")) == PORT_SAVE_GUARD_RESTORED);
    assert(holds("midas.sav.damaged-3", NO_FOLDER, sizeof(NO_FOLDER) - 1));
}

static void testNoBackup(void)
{
    int n;
    char name[64];
    /* damaged with no backup, and with a damaged one: kept, and no save left to load as empty */
    clear();
    put("midas.sav", NO_FOLDER, sizeof(NO_FOLDER) - 1);
    assert(portSaveGuardBeforeLoad(in("midas.sav")) == PORT_SAVE_GUARD_SET_ASIDE);
    assert(!there("midas.sav") && holds("midas.sav.damaged", NO_FOLDER, sizeof(NO_FOLDER) - 1));
    assert(strstr(lastLog, "no whole backup") != NULL);
    put("midas.sav", "", 0);
    put("midas.sav.bak", NO_FOLDER, sizeof(NO_FOLDER) - 1);
    assert(portSaveGuardOpen(in("midas.sav")) == NULL);
    assert(!there("midas.sav") && there("midas.sav.damaged-2") && there("midas.sav.bak"));
    /* every name taken: the last is replaced, the earlier ones stay */
    for (n = 3; n <= 9; n++) {
        snprintf(name, sizeof(name), "midas.sav.damaged-%d", n);
        put(name, "x", 1);
    }
    put("midas.sav", "", 0);
    put("midas.sav.bak", WHOLE, sizeof(WHOLE) - 1);
    assert(portSaveGuardBeforeLoad(in("midas.sav")) == PORT_SAVE_GUARD_RESTORED);
    assert(holds("midas.sav.damaged-9", "", 0) && holds("midas.sav.damaged-8", "x", 1));
    assert(holds("midas.sav.damaged", NO_FOLDER, sizeof(NO_FOLDER) - 1) && holds("midas.sav", WHOLE, sizeof(WHOLE) - 1));
    clear();
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    snprintf(dir, sizeof(dir), "%s", argv[1]);
    testWholeAndAbsent();
    testRestored();
    testNoBackup();
    puts("Save guard checks passed: whole and absent saves untouched, damaged ones kept and the backup restored, no backup, names used up.");
    return 0;
}
