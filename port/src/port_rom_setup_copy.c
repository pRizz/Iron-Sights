/* FORK-131: the ROM setup window's copy of the player's ROM into the game's
 * Data folder; see port/include/port_rom_setup.h. */
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "port_rom_setup.h"

#define COPY_ATTEMPTS 99 /* "name (2)" to "name (99)" before giving up */

static int fileExists(const char *path)
{
    FILE *f = fopen(path, "rb");

    if (f == NULL) {
        return 0;
    }
    fclose(f);
    return 1;
}

/* SRC's bytes into DEST, which must not exist; 0 with errno set when it cannot */
static int copyBytes(const char *src, const char *dest)
{
    static char block[1 << 16];
    FILE *in = fopen(src, "rb");
    FILE *out;
    size_t got;
    int ok = 1;
    int failure = 0;

    if (in == NULL) {
        return 0;
    }
    out = fopen(dest, "wb");
    if (out == NULL) {
        failure = errno;
        fclose(in);
        errno = failure;
        return 0;
    }
    while (ok && (got = fread(block, 1, sizeof(block), in)) > 0) {
        if (fwrite(block, 1, got, out) != got) {
            failure = errno;
            ok = 0;
        }
    }
    if (ok && ferror(in)) {
        failure = errno;
        ok = 0;
    }
    fclose(in);
    if (fclose(out) != 0 && ok) {
        failure = errno;
        ok = 0;
    }
    errno = failure;
    return ok;
}

int portRomSetupKeepCopy(const char *src, const char *dataDir, char *kept, size_t keptSize, char *error,
    size_t errorSize)
{
    const char *name = portRomSetupBaseName(src);
    char dest[1500];
    char part[1520];
    int attempt;

    if (portRomSetupIsInside(src, dataDir)) {
        snprintf(kept, keptSize, "%s", src); /* already where the game looks */
        return 1;
    }
    for (attempt = 0; attempt < COPY_ATTEMPTS; attempt++) {
        if (!portRomSetupDestPath(dest, sizeof(dest), dataDir, name, attempt)) {
            snprintf(error, errorSize, "the folder's path is too long");
            return 0;
        }
        if (!fileExists(dest)) {
            break;
        }
    }
    if (attempt == COPY_ATTEMPTS) {
        snprintf(error, errorSize, "the folder already has %d files of that name", COPY_ATTEMPTS);
        return 0;
    }
    /* Under another name until it is whole: a copy cut short (a full disk, a
     * closed game) must not be left looking like a ROM. */
    snprintf(part, sizeof(part), "%s.part", dest);
    remove(part);
    if (!copyBytes(src, part)) {
        snprintf(error, errorSize, "%s", strerror(errno));
        remove(part);
        return 0;
    }
    if (rename(part, dest) != 0) {
        snprintf(error, errorSize, "%s", strerror(errno));
        remove(part);
        return 0;
    }
    snprintf(kept, keptSize, "%s", dest);
    return 1;
}
