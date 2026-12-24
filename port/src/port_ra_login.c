/* RetroAchievements: the login file (port_ra.h, FORK-136). It holds the
 * username and the token the server gave for it, in
 * Data/RetroAchievements/login.ini under the game's root. The password is
 * never written anywhere. Nothing here logs the file's contents. */
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <unistd.h>
#endif

#include "port_ra.h"
#ifdef GE_TVOS
#include "port_tvos_store.h"
#endif

extern const char *portRootPath(const char *name);

#define RA_LOGIN_DIR "Data/RetroAchievements"
#define RA_LOGIN_FILE RA_LOGIN_DIR "/login.ini"
#define RA_REPORT_FILE RA_LOGIN_DIR "/coverage.txt"

/* Each call fails harmlessly when the folder is there. */
static void raMakeDir(void)
{
#ifdef _WIN32
    _mkdir(portRootPath("Data"));
    _mkdir(portRootPath(RA_LOGIN_DIR));
#else
    mkdir(portRootPath("Data"), 0755);
    mkdir(portRootPath(RA_LOGIN_DIR), 0700);
#endif
}

const char *portRaReportPath(void)
{
    raMakeDir();
    return portRootPath(RA_REPORT_FILE);
}

int portRaLoginLoad(PortRaLogin *out)
{
    char text[1024];
    size_t n;
    FILE *f = fopen(portRootPath(RA_LOGIN_FILE), "rb");

    if (out != NULL) {
        memset(out, 0, sizeof(*out));
    }
    if (f == NULL || out == NULL) {
        if (f != NULL) {
            fclose(f);
        }
        return 0;
    }
    n = fread(text, 1, sizeof(text) - 1, f);
    fclose(f);
    text[n] = '\0';
    n = (size_t) portRaLoginParse(text, out);
    memset(text, 0, sizeof(text));
    return (int) n;
}

int portRaLoginSave(const PortRaLogin *login)
{
    char text[1024];
    const size_t n = portRaLoginFormat(login, text, sizeof(text));
    FILE *f;
    int ok;

    if (n == 0) {
        return 0;
    }
    raMakeDir();
    f = fopen(portRootPath(RA_LOGIN_FILE), "wb");
    if (f == NULL) {
        memset(text, 0, sizeof(text));
        return 0;
    }
    ok = fwrite(text, 1, n, f) == n;
    ok = (fclose(f) == 0) && ok;
    memset(text, 0, sizeof(text));
#ifndef _WIN32
    chmod(portRootPath(RA_LOGIN_FILE), 0600); /* the player's alone */
#endif
    if (!ok) {
        remove(portRootPath(RA_LOGIN_FILE));
    }
#ifdef GE_TVOS
    /* RA-TV: tvOS may empty the root, so the store keeps a copy
     * (port_tvos_store.m). Stored now, not at its next scan: a game ended
     * within those seconds would have lost the login to a purge. */
    portTvosStoreFlush();
#endif
    return ok;
}

void portRaLoginForget(void)
{
#ifdef GE_TVOS
    /* RA-TV: the store writes a missing file back at the next start, so the
     * stored copy goes now, or a game ended just after a logout would come
     * back logged in. The flush settles a purge the store has not seen
     * yet, writing the saves back; the store then forgets the login by
     * name, whatever its books say, with the file removed under its lock
     * so that no scan can put either copy back. */
    portTvosStoreFlush();
#endif
    remove(portRootPath(RA_LOGIN_FILE));
#ifdef GE_TVOS
    portTvosStoreForget(RA_LOGIN_FILE);
#endif
}
