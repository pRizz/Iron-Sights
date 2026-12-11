/* Host tests for port/src/port_macos_data.c's portMacSeedDefaults (MAC-003
 * Task 2): the default files a bundle carries, copied into the player's
 * folder by scripts/port/linux/AppRun's rule. Moved out of
 * test_macos_host.c, which would otherwise pass its length. No game header.
 * Each test prints its name and aborts on a failed check. Its one argument
 * is the folder it works under, whose name has a space.
 * scripts/port/test_macos_host.sh builds and runs this. */
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syslimits.h>

#include "port_macos.h"

#define CHECK(cond) \
    do \
    { \
        if (!(cond)) \
        { \
            fprintf(stderr, "test_macos_defaults: FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            abort(); \
        } \
    } while (0)

/* The four files a bundle carries; the tests write each holding its own name. */
static const char *const kDefaultNames[] = { "gamecontrollerdb.txt", "gamecontrollerdefault.txt",
                                             "midas_ini_help.txt", "Data/shaders_base.txt" };

static void writeText(const char *folder, const char *name, const char *text)
{
    char path[PATH_MAX];
    char parent[PATH_MAX];
    FILE *f;

    snprintf(path, sizeof(path), "%s%s", folder, name);
    snprintf(parent, sizeof(parent), "%s", path);
    *strrchr(parent, '/') = '\0';
    CHECK(portMacMakeFolders(parent) == 0);
    f = fopen(path, "wb");
    CHECK(f != NULL);
    CHECK(fputs(text, f) >= 0);
    CHECK(fclose(f) == 0);
}

static int holdsText(const char *folder, const char *name, const char *text)
{
    char path[PATH_MAX];
    char read[256];
    size_t length;
    FILE *f;

    snprintf(path, sizeof(path), "%s%s", folder, name);
    f = fopen(path, "rb");
    if (f == NULL)
    {
        return 0;
    }
    length = fread(read, 1, sizeof(read) - 1, f);
    fclose(f);
    read[length] = '\0';
    return strcmp(read, text) == 0;
}

static int countEntries(const char *folder)
{
    DIR *dir = opendir(folder);
    const struct dirent *entry;
    int count = 0;

    if (dir == NULL)
    {
        return -1;
    }
    while ((entry = readdir(dir)) != NULL)
    {
        count += entry->d_name[0] != '.';
    }
    closedir(dir);
    return count;
}

/* Makes WORK/NAME/resources/ with the four files and an empty WORK/NAME/root/. */
static void makeSeedFolders(const char *work, const char *name, char *resources, char *root)
{
    size_t i;

    snprintf(resources, PATH_MAX, "%s/%s/resources/", work, name);
    snprintf(root, PATH_MAX, "%s/%s/root/", work, name);
    for (i = 0; i < sizeof(kDefaultNames) / sizeof(kDefaultNames[0]); i++)
    {
        writeText(resources, kDefaultNames[i], kDefaultNames[i]);
    }
    CHECK(portMacMakeFolders(root) == 0);
}

static void anEmptyRootGetsTheFourFiles(const char *work)
{
    char resources[PATH_MAX];
    char root[PATH_MAX];
    char data[PATH_MAX];
    size_t i;

    puts("an empty root gets the four files");
    /* Arrange */
    makeSeedFolders(work, "seed empty", resources, root);
    /* Act */
    CHECK(portMacSeedDefaults(resources, root) == 4);
    /* Assert: each file, and nothing left under a temporary name */
    for (i = 0; i < sizeof(kDefaultNames) / sizeof(kDefaultNames[0]); i++)
    {
        CHECK(holdsText(root, kDefaultNames[i], kDefaultNames[i]));
    }
    snprintf(data, sizeof(data), "%sData", root);
    CHECK(countEntries(root) == 4);
    CHECK(countEntries(data) == 1);
}

static void aSecondCallCopiesNone(const char *work)
{
    char resources[PATH_MAX];
    char root[PATH_MAX];

    puts("a second call copies none");
    /* Arrange */
    makeSeedFolders(work, "seed twice", resources, root);
    CHECK(portMacSeedDefaults(resources, root) == 4);
    /* Act and assert */
    CHECK(portMacSeedDefaults(resources, root) == 0);
}

#ifdef GE_TVOS
/* TV-004 Task 7: on an Apple TV no player reaches the root, so an update's
 * controller files replace the old ones there */
static void anUpdatesControllerLayoutsReplaceTheRoots(const char *work)
{
    char resources[PATH_MAX];
    char root[PATH_MAX];

    puts("an update's controller layouts replace the root's (tvOS)");
    /* Arrange */
    makeSeedFolders(work, "seed tvos layouts", resources, root);
    CHECK(portMacSeedDefaults(resources, root) == 4);
    writeText(root, "gamecontrollerdefault.txt", "an earlier build's layouts");
    /* Act */
    CHECK(portMacSeedDefaults(resources, root) == 1);
    /* Assert */
    CHECK(holdsText(root, "gamecontrollerdefault.txt", "gamecontrollerdefault.txt"));
}
#else
static void anEditedControllerFileIsKept(const char *work)
{
    char resources[PATH_MAX];
    char root[PATH_MAX];

    puts("an edited controller file is kept");
    /* Arrange */
    makeSeedFolders(work, "seed edited", resources, root);
    CHECK(portMacSeedDefaults(resources, root) == 4);
    writeText(root, "gamecontrollerdb.txt", "the player's own mapping");
    /* Act */
    CHECK(portMacSeedDefaults(resources, root) == 0);
    /* Assert */
    CHECK(holdsText(root, "gamecontrollerdb.txt", "the player's own mapping"));
}
#endif

static void aChangedShaderListReplacesTheRoots(const char *work)
{
    char resources[PATH_MAX];
    char root[PATH_MAX];

    puts("a changed shader list replaces the root's");
    /* Arrange: an update brings another list */
    makeSeedFolders(work, "seed update", resources, root);
    CHECK(portMacSeedDefaults(resources, root) == 4);
    writeText(resources, "Data/shaders_base.txt", "the update's list");
    /* Act */
    CHECK(portMacSeedDefaults(resources, root) == 1);
    /* Assert */
    CHECK(holdsText(root, "Data/shaders_base.txt", "the update's list"));
}

static void anotherRunsTemporaryNameDoesNotStopACopy(const char *work)
{
    char resources[PATH_MAX];
    char root[PATH_MAX];
    char taken[PATH_MAX];

    puts("another run's temporary name does not stop a copy");
    /* Arrange: the name a fixed temporary would take is in use */
    makeSeedFolders(work, "seed taken", resources, root);
    snprintf(taken, sizeof(taken), "%sgamecontrollerdb.txt.copying", root);
    CHECK(portMacMakeFolders(taken) == 0);
    /* Act */
    CHECK(portMacSeedDefaults(resources, root) == 4);
    /* Assert */
    CHECK(holdsText(root, "gamecontrollerdb.txt", "gamecontrollerdb.txt"));
}

static void resourcesWithoutTheFilesWriteNothing(const char *work)
{
    char resources[PATH_MAX];
    char root[PATH_MAX];

    puts("resources without the files write nothing");
    /* Arrange */
    snprintf(resources, sizeof(resources), "%s/seed none/resources/", work);
    snprintf(root, sizeof(root), "%s/seed none/root/", work);
    CHECK(portMacMakeFolders(resources) == 0);
    CHECK(portMacMakeFolders(root) == 0);
    /* Act */
    CHECK(portMacSeedDefaults(resources, root) == -1);
    /* Assert */
    CHECK(countEntries(root) == 0);
}

static void aCopyThatFailsSaysSoAndKeepsTheEarlierFiles(const char *work)
{
    char resources[PATH_MAX];
    char root[PATH_MAX];
    int copied;
    int error;

    puts("a copy that fails returns -1 with its errno, and the files before it stay copied");
    /* Arrange: a file where the root's Data folder should be */
    makeSeedFolders(work, "seed blocked", resources, root);
    writeText(root, "Data", "a file, not a folder");
    /* Act */
    errno = 0;
    copied = portMacSeedDefaults(resources, root);
    error = errno;
    /* Assert */
    CHECK(copied == -1 && error == ENOTDIR);
    CHECK(holdsText(root, "gamecontrollerdb.txt", "gamecontrollerdb.txt"));
    CHECK(holdsText(root, "gamecontrollerdefault.txt", "gamecontrollerdefault.txt"));
    CHECK(holdsText(root, "midas_ini_help.txt", "midas_ini_help.txt"));
}

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        fprintf(stderr, "usage: %s FOLDER\n", argv[0]);
        return 2;
    }
    anEmptyRootGetsTheFourFiles(argv[1]);
    aSecondCallCopiesNone(argv[1]);
#ifdef GE_TVOS
    anUpdatesControllerLayoutsReplaceTheRoots(argv[1]);
#else
    anEditedControllerFileIsKept(argv[1]);
#endif
    aChangedShaderListReplacesTheRoots(argv[1]);
    anotherRunsTemporaryNameDoesNotStopACopy(argv[1]);
    resourcesWithoutTheFilesWriteNothing(argv[1]);
    aCopyThatFailsSaysSoAndKeepsTheEarlierFiles(argv[1]);
    return 0;
}
