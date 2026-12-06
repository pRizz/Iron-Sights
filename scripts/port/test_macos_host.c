/* Host tests for port/src/port_macos.c: the executable's loaded range and the
 * sleep to an absolute time (MAC-001 Task 1), and the executable's real path
 * (MAC-002 Task 2), and when the system pointer is hidden (MAC-002, the
 * owner's session); and from port/src/port_macos_data.c the bundle's
 * resources, the player's folder and the folders made for it (MAC-003 Task
 * 1), and the default files copied into it (MAC-003 Task 2). No game
 * header: the functions use only the system's. Each test prints its name
 * and aborts on a failed check. Run with one argument, a path, it checks
 * only that the executable's path is that file's real path: the harness
 * runs it so through a symlink. */
#include <dirent.h>
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syslimits.h>
#include <sys/time.h>
#include <time.h>

#include "port_macos.h"

#define CHECK(cond) \
    do \
    { \
        if (!(cond)) \
        { \
            fprintf(stderr, "test_macos_host: FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            abort(); \
        } \
    } while (0)

#define NS_PER_S 1000000000LL
#define NS_PER_MS 1000000LL

static int s_FileScopeVariable = 1;

static long long clockNs(void)
{
    struct timespec now;

    CHECK(clock_gettime(CLOCK_MONOTONIC, &now) == 0);
    return (long long) now.tv_sec * NS_PER_S + now.tv_nsec;
}

static struct timespec timeAt(long long ns)
{
    struct timespec t;

    t.tv_sec = (time_t) (ns / NS_PER_S);
    t.tv_nsec = (long) (ns % NS_PER_S);
    return t;
}

static void imageRangeHoldsMain(uintptr_t mainAddress)
{
    uintptr_t lowest = 0;
    uintptr_t end = 0;

    puts("image range holds main");
    /* Act */
    CHECK(portMacImageRange(&lowest, &end) == 1);
    /* Assert */
    CHECK(lowest <= mainAddress);
    CHECK(mainAddress < end);
    CHECK(lowest <= (uintptr_t) &s_FileScopeVariable);
    CHECK((uintptr_t) &s_FileScopeVariable < end);
}

static void imageRangeIsAbove4Gb(void)
{
    uintptr_t lowest = 0;
    uintptr_t end = 0;

    puts("image range is above 4 GB");
    /* Act */
    CHECK(portMacImageRange(&lowest, &end) == 1);
    /* Assert: __PAGEZERO, which starts at 0, is left out. */
    CHECK(lowest >= (uintptr_t) 1 << 32);
    CHECK(end > lowest);
}

static void sleepReachesAFutureTime(void)
{
    long long target = clockNs() + 20 * NS_PER_MS;
    struct timespec t = timeAt(target);
    long long after;

    puts("sleep reaches a future time");
    /* Act */
    CHECK(portMacSleepUntil(&t) == 0);
    /* Assert */
    after = clockNs();
    CHECK(after >= target);
    CHECK(after < target + 250 * NS_PER_MS);
}

static void sleepReturnsAtOnceForAPastTime(void)
{
    long long before = clockNs();
    struct timespec t = timeAt(before - NS_PER_S);

    puts("sleep returns at once for a past time");
    /* Act */
    CHECK(portMacSleepUntil(&t) == 0);
    /* Assert */
    CHECK(clockNs() - before < 50 * NS_PER_MS);
}

static void onAlarm(int sig)
{
    (void) sig;
}

static void anInterruptedSleepSaysEintr(void)
{
    struct sigaction action;
    struct sigaction previous;
    struct itimerval timer = { { 0, 0 }, { 0, 5000 } };
    long long target;
    struct timespec t;
    int result;

    puts("an interrupted sleep says EINTR");
    /* Arrange: an alarm in 5 ms whose handler does not restart the call. */
    action.sa_handler = onAlarm;
    action.sa_flags = 0;
    sigemptyset(&action.sa_mask);
    CHECK(sigaction(SIGALRM, &action, &previous) == 0);
    target = clockNs() + 200 * NS_PER_MS;
    t = timeAt(target);
    CHECK(setitimer(ITIMER_REAL, &timer, NULL) == 0);
    /* Act */
    result = portMacSleepUntil(&t);
    /* Assert */
    CHECK(result == EINTR);
    CHECK(clockNs() < target);
    /* Act: the callers' loop, retrying to the same absolute time. */
    while ((result = portMacSleepUntil(&t)) == EINTR)
    {
    }
    /* Assert */
    CHECK(result == 0);
    CHECK(clockNs() >= target);
    CHECK(sigaction(SIGALRM, &previous, NULL) == 0);
}

static void executablePathNamesThisFile(const char *argv0)
{
    char path[PATH_MAX];
    struct stat self;
    struct stat found;
    size_t length;

    puts("executable path names this file");
    /* Arrange */
    CHECK(stat(argv0, &self) == 0);
    /* Act */
    length = portMacExecutablePath(path, sizeof(path));
    /* Assert */
    CHECK(length > 0);
    CHECK(path[0] == '/');
    CHECK(strlen(path) == length);
    CHECK(stat(path, &found) == 0);
    CHECK(found.st_dev == self.st_dev);
    CHECK(found.st_ino == self.st_ino);
}

static void aBufferTooSmallIsLeftAlone(void)
{
    char path[4] = { 'a', 'b', 'c', 'd' };

    puts("a buffer too small is left alone");
    /* Act and assert */
    CHECK(portMacExecutablePath(path, sizeof(path)) == 0);
    CHECK(memcmp(path, "abcd", 4) == 0);
}

static void executablePathResolvesASymlink(const char *realFile)
{
    char expected[PATH_MAX];
    char path[PATH_MAX];

    puts("executable path resolves a symlink");
    /* Arrange: the harness started this program through a link to REALFILE. */
    CHECK(realpath(realFile, expected) != NULL);
    /* Act */
    CHECK(portMacExecutablePath(path, sizeof(path)) == strlen(expected));
    /* Assert */
    CHECK(strcmp(path, expected) == 0);
}

static void thePointerHidesOverTheFocusedWindow(void)
{
    puts("the pointer hides over the focused window");
    /* Act and assert: free over the window (menus), then captured (play),
     * when SDL's own place for the frozen pointer does not matter. */
    CHECK(portMacPointerShouldHide(1, 1, 0, 0, 1) == 1);
    CHECK(portMacPointerShouldHide(1, 1, 1, 0, 1) == 1);
    CHECK(portMacPointerShouldHide(1, 1, 1, 0, 0) == 1);
}

static void thePointerHidesAllOverAFullScreenGame(void)
{
    puts("the pointer hides all over a fullscreen game");
    /* Act and assert: on the game's screen but off its picture, which is
     * the strip beside the camera housing where the menu bar comes down. */
    CHECK(portMacPointerShouldHide(1, 1, 0, 1, 0) == 1);
}

static void thePointerShowsOffTheWindow(void)
{
    puts("the pointer shows off the window");
    /* Act and assert: the title bar, the menu bar, the Dock, another screen. */
    CHECK(portMacPointerShouldHide(1, 1, 0, 0, 0) == 0);
}

static void thePointerShowsForAnotherApp(void)
{
    puts("the pointer shows for another app");
    /* Act and assert: the window is not the one taking keys, though the
     * pointer crosses it, it fills the screen and the game still holds its
     * capture flag. */
    CHECK(portMacPointerShouldHide(1, 0, 0, 0, 1) == 0);
    CHECK(portMacPointerShouldHide(1, 0, 1, 1, 1) == 0);
}

static void thePointerShowsWithTheMouseOff(void)
{
    puts("the pointer shows with the mouse off");
    /* Act and assert */
    CHECK(portMacPointerShouldHide(0, 1, 0, 0, 1) == 0);
    CHECK(portMacPointerShouldHide(0, 1, 1, 1, 1) == 0);
}

static void noWindowIsNotFullScreen(void)
{
    puts("no window is not fullscreen");
    /* Act and assert */
    CHECK(portMacWindowIsFullScreen(NULL) == 0);
}

static void noWindowIsUnderThePointer(void)
{
    puts("no window is under the pointer");
    /* Act and assert: without a window there is nothing to ask about. */
    CHECK(portMacPointerOverWindow(NULL) == 0);
}

static void hidingThePointerIsCountedOnce(void)
{
    puts("hiding the pointer is counted once");
    /* Act and assert: only a change reaches the window server's count, so
     * a call every poll neither stacks hides nor shows more than it hid. */
    CHECK(portMacPointerSetHidden(0) == 0);
    CHECK(portMacPointerSetHidden(1) == 1);
    CHECK(portMacPointerSetHidden(1) == 0);
    CHECK(portMacPointerSetHidden(0) == 1);
    CHECK(portMacPointerSetHidden(0) == 0);
}

static void thePointersStateCanBeRead(void)
{
    puts("the pointer's state can be read");
    /* Arrange */
    CHECK(portMacPointerIsHidden() == 0);
    /* Act */
    CHECK(portMacPointerSetHidden(1) == 1);
    /* Assert: hidden after a hide that took, shown again after the show. */
    CHECK(portMacPointerIsHidden() == 1);
    CHECK(portMacPointerSetHidden(0) == 1);
    CHECK(portMacPointerIsHidden() == 0);
}

static void resourcesOfABundledExecutable(void)
{
    char out[PATH_MAX];
    size_t length;

    puts("resources of a bundled executable");
    /* Act */
    length = portMacBundleResources("/Applications/Iron Sights.app/Contents/MacOS/IronSights", out, sizeof(out));
    /* Assert */
    CHECK(strcmp(out, "/Applications/Iron Sights.app/Contents/Resources/") == 0);
    CHECK(length == strlen(out));
}

static void noResourcesWhenTheAppIsNotThirdFromTheEnd(void)
{
    char out[PATH_MAX] = "unchanged";

    puts("no resources when the .app is not third from the end");
    /* Act and assert */
    CHECK(portMacBundleResources("/Applications/Iron Sights.app/Contents/Tools/MacOS/IronSights", out,
                                 sizeof(out)) == 0);
    CHECK(portMacBundleResources("/Applications/Iron Sights.app/Contents/IronSights", out, sizeof(out)) == 0);
    CHECK(strcmp(out, "unchanged") == 0);
}

static void noResourcesInABuildTree(void)
{
    char out[PATH_MAX] = "unchanged";

    puts("no resources in a build tree");
    /* Act and assert */
    CHECK(portMacBundleResources("/Users/me/Iron Sights/build/mac/video/IronSights", out, sizeof(out)) == 0);
    CHECK(strcmp(out, "unchanged") == 0);
}

static void resourcesTooLongForTheBufferAreLeftOut(void)
{
    char out[4] = { 'a', 'b', 'c', 'd' };

    puts("resources too long for the buffer are left out");
    /* Act and assert */
    CHECK(portMacBundleResources("/Applications/Iron Sights.app/Contents/MacOS/IronSights", out, sizeof(out)) == 0);
    CHECK(memcmp(out, "abcd", 4) == 0);
}

static void thePlayersFolderIsUnderTheHome(void)
{
    static const char home[] = "/Users/Jos\xc3\xa9 \xc3\x9cn\xc3\xaf";
    static const char tail[] = "/Library/Application Support/Iron Sights/";
    char out[PATH_MAX];
    size_t length;

    puts("the player's folder is under the home");
    /* Act */
    length = portMacPlayerFolder(home, out, sizeof(out));
    /* Assert */
    CHECK(length == strlen(home) + strlen(tail));
    CHECK(strlen(out) == length);
    CHECK(strncmp(out, home, strlen(home)) == 0);
    CHECK(strcmp(out + strlen(home), tail) == 0);
}

static void noPlayersFolderForARelativeHome(void)
{
    char out[PATH_MAX] = "unchanged";

    puts("no player's folder for a relative home");
    /* Act and assert */
    CHECK(portMacPlayerFolder("Users/me", out, sizeof(out)) == 0);
    CHECK(strcmp(out, "unchanged") == 0);
}

static int isFolder(const char *path)
{
    struct stat info;

    return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

static void missingFoldersAreMade(const char *work)
{
    char deepest[PATH_MAX];
    struct stat info;
    mode_t mask = umask(0);

    puts("missing folders are made");
    /* Arrange: three levels missing under a folder whose name has a space. */
    umask(mask);
    snprintf(deepest, sizeof(deepest), "%s/a folder/one/two/three", work);
    /* Act */
    CHECK(portMacMakeFolders(deepest) == 0);
    /* Assert */
    CHECK(isFolder(deepest));
    CHECK(stat(deepest, &info) == 0);
    CHECK((info.st_mode & 0777) == (0755 & ~mask));
}

static void foldersThatExistAreFine(const char *work)
{
    char deepest[PATH_MAX];

    puts("folders that exist are fine");
    /* Arrange */
    snprintf(deepest, sizeof(deepest), "%s/a folder/one/two/three/", work);
    CHECK(portMacMakeFolders(deepest) == 0);
    /* Act and assert */
    CHECK(portMacMakeFolders(deepest) == 0);
}

static void noFolderUnderARegularFile(const char *work)
{
    char file[PATH_MAX];
    char under[PATH_MAX];
    FILE *f;

    puts("no folder under a regular file");
    /* Arrange */
    snprintf(file, sizeof(file), "%s/a file", work);
    snprintf(under, sizeof(under), "%s/a file/below", work);
    f = fopen(file, "w");
    CHECK(f != NULL);
    CHECK(fclose(f) == 0);
    /* Act and assert */
    CHECK(portMacMakeFolders(under) == ENOTDIR);
    CHECK(portMacMakeFolders(file) == ENOTDIR);
}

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

int main(int argc, char **argv)
{
    if (argc == 2)
    {
        executablePathResolvesASymlink(argv[1]);
        return 0;
    }
    if (argc == 3 && strcmp(argv[1], "--folders") == 0)
    {
        missingFoldersAreMade(argv[2]);
        foldersThatExistAreFine(argv[2]);
        noFolderUnderARegularFile(argv[2]);
        return 0;
    }
    if (argc == 3 && strcmp(argv[1], "--defaults") == 0)
    {
        anEmptyRootGetsTheFourFiles(argv[2]);
        aSecondCallCopiesNone(argv[2]);
        anEditedControllerFileIsKept(argv[2]);
        aChangedShaderListReplacesTheRoots(argv[2]);
        anotherRunsTemporaryNameDoesNotStopACopy(argv[2]);
        resourcesWithoutTheFilesWriteNothing(argv[2]);
        return 0;
    }
    executablePathNamesThisFile(argv[0]);
    aBufferTooSmallIsLeftAlone();
    imageRangeHoldsMain((uintptr_t) main);
    imageRangeIsAbove4Gb();
    sleepReachesAFutureTime();
    sleepReturnsAtOnceForAPastTime();
    anInterruptedSleepSaysEintr();
    thePointerHidesOverTheFocusedWindow();
    thePointerHidesAllOverAFullScreenGame();
    thePointerShowsOffTheWindow();
    thePointerShowsForAnotherApp();
    thePointerShowsWithTheMouseOff();
    noWindowIsUnderThePointer();
    noWindowIsNotFullScreen();
    hidingThePointerIsCountedOnce();
    thePointersStateCanBeRead();
    resourcesOfABundledExecutable();
    noResourcesWhenTheAppIsNotThirdFromTheEnd();
    noResourcesInABuildTree();
    resourcesTooLongForTheBufferAreLeftOut();
    thePlayersFolderIsUnderTheHome();
    noPlayersFolderForARelativeHome();
    return 0;
}
