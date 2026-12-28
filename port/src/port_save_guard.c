/* port_save_guard.c - a damaged midas.sav is set aside, never loaded as empty (FORK-148).
 *
 * Upstream 1.1.0's save (port_save.c) is a text file its reader takes line by line, skipping what
 * it does not know. A file that opens and holds nothing it knows (emptied by a full disk, zeroed
 * by a failed write, overwritten by another program) therefore loads as four empty folders, and
 * the next save writes those over it and over its backup one save later. A player's whole
 * progress is at stake, so before the load this checks the file. One that is not a save is
 * renamed to midas.sav.damaged, kept for the player, and the backup upstream's writer leaves at
 * every save, midas.sav.bak, is copied into its place when that one is whole. With no whole
 * backup the save is left absent, and the game starts as it does the first time: it reads an
 * eeprom.bin when there is one, and a new save otherwise.
 *
 * Whole means: no NUL byte, and at least one [folder1] to [folder4] heading, which is all the
 * reader needs to take a folder. The check is no proof that every line is right; a line the
 * reader does not know is skipped by it, as upstream means.
 *
 * Owner decision 3 of UPS-002 (scripts/port/upstream_1_1_0_ups_002.md). The one hook is
 * portSaveLoad's fopen in port_save.c. Covered by scripts/port/test_save_guard.sh. */
#include <stdio.h>
#include <string.h>
#include "port_save_guard.h"

extern void portConLogf(const char *fmt, ...);   /* port_console.c */

#define GUARD_PATH 1280
#define GUARD_ASIDE_MAX 9

static int guardFolderHeading(const char *line)
{
    int n = 0;
    while (*line == ' ' || *line == '\t') line++;
    return sscanf(line, "[folder%d]", &n) == 1 && n >= 1 && n <= 4;
}

int portSaveGuardWhole(const char *path)
{
    char line[320];
    int folders = 0;
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) return 0;
    for (;;) {
        const size_t got = fread(line, 1, sizeof(line) - 1, fp);
        if (got == 0) break;
        if (memchr(line, '\0', got) != NULL) {
            fclose(fp);
            return 0;
        }
    }
    rewind(fp);
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (guardFolderHeading(line)) folders++;
    }
    fclose(fp);
    return folders > 0;
}

static int guardExists(const char *path)
{
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) return 0;
    fclose(fp);
    return 1;
}

/* The name the damaged file is kept under: the first one free, or the last when none is. */
static void guardAsideName(const char *sav, char *out, size_t size)
{
    int n;
    snprintf(out, size, "%s.damaged", sav);
    for (n = 2; n <= GUARD_ASIDE_MAX && guardExists(out); n++) {
        snprintf(out, size, "%s.damaged-%d", sav, n);
    }
}

static int guardCopy(const char *from, const char *to)
{
    char block[4096];
    size_t got;
    int ok = 1;
    FILE *in = fopen(from, "rb");
    FILE *out = in != NULL ? fopen(to, "wb") : NULL;
    if (out == NULL) {
        if (in != NULL) fclose(in);
        return 0;
    }
    while ((got = fread(block, 1, sizeof(block), in)) > 0) {
        if (fwrite(block, 1, got, out) != got) ok = 0;
    }
    if (ferror(in)) ok = 0;
    fclose(in);
    if (fclose(out) != 0) ok = 0;
    if (!ok) remove(to);
    return ok;
}

int portSaveGuardBeforeLoad(const char *savPath)
{
    char sav[GUARD_PATH], bak[GUARD_PATH + 8], aside[GUARD_PATH + 16];
    /* the caller's path is often a shared buffer (portRootPath): keep a copy */
    snprintf(sav, sizeof(sav), "%s", savPath);
    snprintf(bak, sizeof(bak), "%s.bak", sav);
    if (!guardExists(sav) || portSaveGuardWhole(sav)) return PORT_SAVE_GUARD_WHOLE;
    guardAsideName(sav, aside, sizeof(aside));
    remove(aside);   /* only when all nine names are taken; rename does not replace on Windows */
    if (rename(sav, aside) != 0) {
        /* it cannot be moved, so it cannot be kept: leave it for the reader, as upstream does */
        portConLogf("ge: save: %s is damaged and could not be set aside\n", sav);
        return PORT_SAVE_GUARD_WHOLE;
    }
    if (portSaveGuardWhole(bak) && guardCopy(bak, sav)) {
        portConLogf("ge: save: %s was damaged and is kept as %s; the backup %s was restored\n", sav, aside, bak);
        return PORT_SAVE_GUARD_RESTORED;
    }
    portConLogf("ge: save: %s was damaged and is kept as %s; there is no whole backup\n", sav, aside);
    return PORT_SAVE_GUARD_SET_ASIDE;
}

FILE *portSaveGuardOpen(const char *savPath)
{
    char sav[GUARD_PATH];
    snprintf(sav, sizeof(sav), "%s", savPath);
    portSaveGuardBeforeLoad(sav);
    return fopen(sav, "r");
}
