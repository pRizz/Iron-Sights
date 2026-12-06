/* The player's folder on macOS (MAC-003): where a bundled game keeps its
 * settings, saves and logs. An app bundle is signed and may sit in a folder
 * the player cannot write, so its data goes in
 * ~/Library/Application Support/Iron Sights, which the game makes itself:
 * a bundle has no launcher script to make it, as the AppImage's AppRun does.
 * Plain C and libSystem only, so the headless build compiles it too.
 * scripts/port/test_macos_host.sh tests it. */
#include "port_macos.h"

#include <errno.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syslimits.h>
#include <sysdir.h>

#define BUNDLE_TAIL "/Contents/MacOS/"
#define RESOURCES "Contents/Resources/"
#define FOLDER_NAME "/Iron Sights/"

size_t portMacBundleResources(const char *exePath, char *out, size_t size)
{
    const char *name = strrchr(exePath, '/');
    const size_t tail = sizeof(BUNDLE_TAIL) - 1;
    size_t app;
    size_t length;

    if (name == NULL || (size_t) (name - exePath) + 1 < tail + 4 || name[1] == '\0')
    {
        return 0;
    }
    /* app: the length of "<x>.app", which must end where "/Contents/MacOS/" starts */
    app = (size_t) (name - exePath) + 1 - tail;
    if (memcmp(exePath + app, BUNDLE_TAIL, tail) != 0 || memcmp(exePath + app - 4, ".app", 4) != 0)
    {
        return 0;
    }
    length = app + 1 + sizeof(RESOURCES) - 1;
    if (length >= size)
    {
        return 0;
    }
    memcpy(out, exePath, app + 1);
    memcpy(out + app + 1, RESOURCES, sizeof(RESOURCES));
    return length;
}

size_t portMacPlayerFolder(const char *home, char *out, size_t size)
{
    char support[PATH_MAX];
    size_t homeLength;
    size_t middleLength;
    size_t length;
    sysdir_search_path_enumeration_state state;

    if (home == NULL || home[0] != '/')
    {
        return 0;
    }
    /* The system gives the user's folder as "~/Library/Application Support". */
    state = sysdir_start_search_path_enumeration(SYSDIR_DIRECTORY_APPLICATION_SUPPORT,
                                                 SYSDIR_DOMAIN_MASK_USER);
    if (sysdir_get_next_search_path_enumeration(state, support) == 0 || support[0] != '~' ||
        support[1] != '/')
    {
        return 0;
    }
    homeLength = strlen(home);
    while (homeLength > 1 && home[homeLength - 1] == '/')
    {
        homeLength--;
    }
    middleLength = strlen(support + 1);
    length = homeLength + middleLength + sizeof(FOLDER_NAME) - 1;
    if (length >= size)
    {
        return 0;
    }
    memcpy(out, home, homeLength);
    memcpy(out + homeLength, support + 1, middleLength);
    memcpy(out + homeLength + middleLength, FOLDER_NAME, sizeof(FOLDER_NAME));
    return length;
}

/* mkdir, taking a folder that is already there as done. */
static int makeOneFolder(const char *path)
{
    struct stat info;

    if (mkdir(path, 0755) == 0)
    {
        return 0;
    }
    if (errno != EEXIST)
    {
        return errno;
    }
    if (stat(path, &info) != 0)
    {
        return errno;
    }
    return S_ISDIR(info.st_mode) ? 0 : ENOTDIR;
}

int portMacMakeFolders(const char *path)
{
    char partial[PATH_MAX];
    size_t length = strlen(path);
    size_t i;
    int result;

    if (length == 0)
    {
        return ENOENT;
    }
    if (length >= sizeof(partial))
    {
        return ENAMETOOLONG;
    }
    memcpy(partial, path, length + 1);
    /* Each parent in turn, from the first that is not the root folder. */
    for (i = 1; i < length; i++)
    {
        if (partial[i] != '/')
        {
            continue;
        }
        partial[i] = '\0';
        result = makeOneFolder(partial);
        partial[i] = '/';
        if (result != 0)
        {
            return result;
        }
    }
    return makeOneFolder(partial);
}
