/* The updater's bundle kind, the Mac's whole app (FORK-095 UPD-006), against
 * update_fixture.py's Mac installs: the app and its data root are apart, and
 * both have a space in their paths, as the real ones do. Run by
 * test_update.sh. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <dirent.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "port_update_bundle.h"
#include "test_update.h"

static int sVerifyCalls, sVerifyRefuses, sVerifySawStray, sVerifyHolds;
static char sVerifyPath[TEST_PATH];

static int existsUnder(const char *folder, const char *name)
{
    char path[TEST_PATH];

    return portUpdateJoin(path, sizeof(path), folder, name) && portUpdateExists(path);
}

static int fakeVerify(const char *app, char *reason, size_t reasonsize)
{
    sVerifyCalls++;
    snprintf(sVerifyPath, sizeof(sVerifyPath), "%s", app);
    sVerifySawStray = existsUnder(app, "/Contents/stray.txt");
#ifndef _WIN32
    if (sVerifyHolds) {
        char held[TEST_PATH];

        CHECK(portUpdateJoin(held, sizeof(held), app, "/Contents/MacOS") && chmod(held, 0555) == 0);
    }
#endif
    if (sVerifyRefuses) {
        snprintf(reason, reasonsize, "test");
        return 0;
    }
    return 1;
}

void setUpMac(struct Case *c, const char *name, const char *release)
{
    char install[64];

    snprintf(install, sizeof(install), "mac %s", name);
    setUp(c, install, release);
    /* Each from sFixture: GCC warns of truncation when one buffer is printed
     * into another no larger. */
    snprintf(c->dir, sizeof(c->dir), "%s/%s/Application Support/Iron Sights/", sFixture, install);
    snprintf(c->bundle, sizeof(c->bundle), "%s/%s/Apps/Iron Sights.app", sFixture, install);
    snprintf(c->exeDir, sizeof(c->exeDir), "%s/%s/Apps/Iron Sights.app/Contents/MacOS/", sFixture, install);
    snprintf(c->exe, sizeof(c->exe), "%s/%s/Apps/Iron Sights.app/Contents/MacOS/IronSights", sFixture, install);
    c->env.exe_dir = c->exeDir;
    c->env.bundle = c->bundle;
    c->env.verify = fakeVerify;
    sVerifyCalls = sVerifyRefuses = sVerifySawStray = sVerifyHolds = 0;
}

#ifndef _WIN32

/* 1 when the app at APP holds each file of the fixture's mac_app(VERSION). */
static int appHolds(const char *app, const char *version)
{
    static const char *const files[][2] = {
        { "Info.plist", "plist" }, { "MacOS/IronSights", "game" },
        { "Frameworks/libSDL2-2.0.0.dylib", "library" }, { "Resources/Data/shaders_base.txt", "shaders" },
        { "_CodeSignature/CodeResources", "seal" }, { "Resources/package.txt", NULL },
    };
    size_t i;
    int same = 1;

    for (i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
        char path[TEST_PATH], text[32];
        size_t size;
        char *data;
        int ok;

        snprintf(path, sizeof(path), "%s/Contents/%s", app, files[i][0]);
        data = portUpdateReadFile(path, 4096, &size);
        if (files[i][1] == NULL) {
            ok = portUpdateFlavorFromPackage(data) == portUpdateFlavorNamed("macos-arm64-app");
        } else {
            snprintf(text, sizeof(text), "%s %s", version, files[i][1]);
            ok = data != NULL && size == strlen(text) && memcmp(data, text, size) == 0;
        }
        if (!ok) {
            fprintf(stderr, "test_update: %s is not the %s one\n", path, version);
            same = 0;
        }
        free(data);
    }
    return same;
}

int countBelow(const char *dir)
{
    DIR *open = opendir(dir);
    struct dirent *entry;
    int count = 0;

    while (open != NULL && (entry = readdir(open)) != NULL) {
        char path[TEST_PATH];
        struct stat st;

        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        count++;
        if (snprintf(path, sizeof(path), "%s/%s", dir, entry->d_name) < (int) sizeof(path) &&
            lstat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
            count += countBelow(path);
        }
    }
    if (open != NULL) {
        closedir(open);
    }
    return count;
}
int appIs(const char *app, const char *version)
{
    return countBelow(app) == 12 && appHolds(app, version);  /* six files, six folders */
}

/* The installed app as the fixture wrote it, with nothing added. */
static int appIsOld(const struct Case *c)
{
    return appIs(c->bundle, "old");
}

#endif

static void testMacFlavorIsKnown(void)
{
    const struct PortUpdateFlavor *flavor = portUpdateFlavorNamed("macos-arm64-app");

    CHECK(flavor != NULL);
    if (flavor != NULL) {
        CHECK(flavor->kind == PORT_UPDATE_KIND_BUNDLE);
        CHECK(strcmp(flavor->folder, "Iron Sights.app") == 0);
    }
}

static void testMacInstallIsFoundByItsBundle(void)
{
    struct Case c;

    // Arrange
    setUpMac(&c, "found", "good");
    c.env.check_only = 1;

    // Act, Assert
    CHECK(run(&c, 0) == PORT_UPDATE_AVAILABLE && strstr(c.msg, "200") != NULL);
    CHECK(sVerifyCalls == 0);
}

static void testNoBundleIsNotEligible(void)
{
    struct Case c;
    char resources[TEST_PATH + 32];

    // Arrange
    setUpMac(&c, "nobundle", "good");
    c.env.bundle = NULL;
    c.env.check_only = 1;

    // Act, Assert
    CHECK(run(&c, 0) == PORT_UPDATE_NOT_ELIGIBLE && strcmp(c.msg, "this copy has no package.txt") == 0);

    // A Mac package.txt beside the executable does not make it a bundle.
    snprintf(resources, sizeof(resources), "%s/Contents/Resources/", c.bundle);
    c.env.exe_dir = resources;
    CHECK(run(&c, 0) == PORT_UPDATE_NOT_ELIGIBLE && strcmp(c.msg, "this copy has no package.txt") == 0);
}

static void testNoVerifyIsNotEligible(void)
{
    struct Case c;

    // Arrange
    setUpMac(&c, "noverify", "good");
    c.env.verify = NULL;
    c.env.check_only = 1;

    // Act, Assert
    CHECK(run(&c, 0) == PORT_UPDATE_NOT_ELIGIBLE && strcmp(c.msg, "no signature check") == 0);
}

/* A package.txt inside the app must name the bundle kind. */
static void testBundleWithAnotherFlavorIsNotEligible(void)
{
    struct Case c;

    // Arrange
    setUpMac(&c, "otherflavor", "good");
    c.env.check_only = 1;

    // Act, Assert
    CHECK(run(&c, 0) == PORT_UPDATE_NOT_ELIGIBLE && strcmp(c.msg, "this copy has no package.txt") == 0);
}

#ifndef _WIN32

void put(const struct Case *c, const char *name, const char *text)
{
    char path[TEST_PATH];

    CHECK(portUpdateJoin(path, sizeof(path), c->dir, name) && portUpdateMakeParents(path) &&
          portUpdateWriteFile(path, text, strlen(text)));
}

/* A link at the case's NAME to its folder or file TARGET. */
static void putLink(const struct Case *c, const char *name, const char *target)
{
    char path[TEST_PATH], to[TEST_PATH];

    CHECK(portUpdateJoin(path, sizeof(path), c->dir, name) && portUpdateJoin(to, sizeof(to), c->dir, target) &&
          symlink(to, path) == 0);
}

int hasEntry(const struct Case *c, const char *name)
{
    char path[TEST_PATH];
    struct stat st;

    return portUpdateJoin(path, sizeof(path), c->dir, name) && lstat(path, &st) == 0;
}

static int sInstalls;

void freshMac(struct Case *c)
{
    char name[32];

    snprintf(name, sizeof(name), "swap %d", ++sInstalls);
    setUpMac(c, name, "good");
    if (!portUpdateExists(c->bundle)) {
        fprintf(stderr, "test_update: the fixture has no \"%s\": raise its MAC_SWAPS\n", name);
        exit(1);
    }
}

int recover(struct Case *c)
{
    const int restart = portUpdateRecover(&c->env, c->msg, sizeof(c->msg));

    printf("test_update:   recover -> %d (%s)\n", restart, c->msg);
    return restart;
}

int installHolds(const struct Case *c, const char *version)
{
    char folder[TEST_PATH];

    snprintf(folder, sizeof(folder), "%s", c->bundle);
    *strrchr(folder, '/') = '\0';
    return appIs(c->bundle, version) && countBelow(folder) == 13;
}

int playerUntouched(const struct Case *c)
{
    return holds(c, "midas.ini", "[updates]\nmode=automatic\n") && holds(c, "Data/Saves/eeprom.bin", "player save");
}

int holdLock(const struct Case *c)
{
    char path[TEST_PATH];
    int fd;

    CHECK(portUpdateJoin(path, sizeof(path), c->dir, "Data/Updates/lock"));
    fd = open(path, O_RDWR | O_CREAT, 0644);
    CHECK(fd >= 0 && flock(fd, LOCK_EX | LOCK_NB) == 0);
    return fd;
}

static int removeTree(const struct Case *c, const char *name)
{
    char updates[TEST_PATH], path[TEST_PATH];

    return portUpdateJoin(updates, sizeof(updates), c->dir, "Data/Updates/") &&
           portUpdateJoin(path, sizeof(path), c->dir, name) && portUpdateRemoveTree(updates, path);
}

static void testRemoveTreeStaysInside(void)
{
    static const char *const refused[] = {
        "Data/Saves", "Data/Updates", "Data/Updates/", "Data/Updates//", "Data/Updates/.", "Data/Updates/..",
        "Data/Updates/../Saves", "Data/Updates/tag/../../Saves", "Data/Updates//tag", "Data/Updates-old",
        "Data/Updates-old/keep.txt",
    };
    struct Case c;
    size_t i;

    // Arrange
    setUpMac(&c, "removetree", "good");
    put(&c, "Data/Updates/tag/keep.txt", "kept");
    put(&c, "Data/Updates-old/keep.txt", "kept");

    for (i = 0; i < sizeof(refused) / sizeof(refused[0]); i++) {
        // Act
        const int removed = removeTree(&c, refused[i]);

        // Assert
        if (removed) {
            fprintf(stderr, "test_update: removed %s\n", refused[i]);
        }
        CHECK(!removed);
    }
    CHECK(!portUpdateRemoveTree("", c.dir) && !portUpdateRemoveTree(c.bundle, c.exe));
    CHECK(holds(&c, "Data/Updates/tag/keep.txt", "kept") && holds(&c, "Data/Updates-old/keep.txt", "kept"));
    CHECK(holds(&c, "Data/Saves/eeprom.bin", "player save") && appIsOld(&c));
}

static void testRemoveTreeRemovesLinksUnfollowed(void)
{
    struct Case c;

    // Arrange: links to a file and to a folder, at the top and deeper
    setUpMac(&c, "removetree", "good");
    put(&c, "Data/Updates/tree/a/b/c.txt", "c");
    put(&c, "Data/Updates/tree/d.txt", "d");
    putLink(&c, "Data/Updates/tree/file-link", "Data/Saves/eeprom.bin");
    putLink(&c, "Data/Updates/tree/folder-link", "Data/Saves");
    putLink(&c, "Data/Updates/tree/a/b/deep-link", "Data/Saves");
    putLink(&c, "Data/Updates/tree/a/dangling", "Data/nowhere");

    // Act, Assert
    CHECK(removeTree(&c, "Data/Updates/tree/") && !hasEntry(&c, "Data/Updates/tree"));
    CHECK(holds(&c, "Data/Saves/eeprom.bin", "player save"));
    CHECK(removeTree(&c, "Data/Updates/tree"));  /* already gone */
}

static void testRemoveTreeOfALink(void)
{
    struct Case c;

    // Arrange
    setUpMac(&c, "removetree", "good");
    put(&c, "Data/Updates/tag/keep.txt", "kept");
    putLink(&c, "Data/Updates/link", "Data/Saves");

    // Act, Assert: nothing is reached through a link, and the link itself goes
    CHECK(!removeTree(&c, "Data/Updates/link/eeprom.bin"));
    CHECK(removeTree(&c, "Data/Updates/link/") && !hasEntry(&c, "Data/Updates/link"));
    CHECK(holds(&c, "Data/Saves/eeprom.bin", "player save"));
}

/* A folder long enough that a readdir running over its own deletes could skip
 * entries. */
static void testRemoveTreeOfManyFiles(void)
{
    struct Case c;
    int i;

    // Arrange
    setUpMac(&c, "removetree", "good");
    for (i = 0; i < 1000; i++) {
        char name[96];
        snprintf(name, sizeof(name), "Data/Updates/many/a-file-of-a-large-folder-%04d.txt", i);
        put(&c, name, "x");
    }

    // Act, Assert
    CHECK(removeTree(&c, "Data/Updates/many") && !hasEntry(&c, "Data/Updates/many"));
}

/* Stages RELEASE's archive as an install does; STAGED takes the app's path. */
static int stage(struct Case *c, const char *release, char *staged, size_t stagedsize)
{
    const struct PortUpdateFlavor *flavor = portUpdateFlavorNamed("macos-arm64-app");
    struct PortUpdatePaths paths;
    char archive[TEST_PATH], tagdir[TEST_PATH];
    unsigned char *gz, *tar = NULL;
    size_t size, tarSize;
    int ok;

    snprintf(archive, sizeof(archive), "%s/%s/%s", sFixture, release, flavor->asset);
    gz = portUpdateReadFile(archive, 1u << 20, &size);
    ok = gz != NULL && portUpdateGunzip(gz, size, &tar, &tarSize, c->msg, sizeof(c->msg)) &&
         portUpdatePaths(&c->env, &paths) && portUpdateJoin(tagdir, sizeof(tagdir), c->dir, TAG_DIR);
    CHECK(ok);
    ok = ok && portUpdateBundleStage(&c->env, &paths, flavor, tar, tarSize, tagdir, staged, stagedsize, c->msg,
                                     sizeof(c->msg));
    free(tar);
    free(gz);
    return ok;
}

static void testBundleIsStagedWhole(void)
{
    struct Case c;
    char staged[TEST_PATH] = "", expected[TEST_PATH], path[TEST_PATH];

    // Arrange
    setUpMac(&c, "staged", "good");
    CHECK(portUpdateJoin(expected, sizeof(expected), c.dir, STAGED_APP));

    // Act
    CHECK(stage(&c, "good", staged, sizeof(staged)));

    // Assert
    CHECK(strcmp(staged, expected) == 0);
    CHECK(appIs(expected, "new"));
    CHECK(portUpdateJoin(path, sizeof(path), expected, "/Contents/MacOS/IronSights") && portUpdateIsExecutable(path));
    CHECK(portUpdateJoin(path, sizeof(path), expected, "/Contents/Frameworks/libSDL2-2.0.0.dylib") &&
          portUpdateIsExecutable(path));
    CHECK(portUpdateJoin(path, sizeof(path), expected, "/Contents/Info.plist") && !portUpdateIsExecutable(path));
    CHECK(sVerifyCalls == 1 && strcmp(sVerifyPath, expected) == 0);
    CHECK(appIsOld(&c));
}

static void testRefusedSignatureLeavesTheInstall(void)
{
    struct Case c;

    // Arrange
    setUpMac(&c, "refusedsign", "good");
    sVerifyRefuses = 1;

    // Act, Assert
    CHECK(run(&c, 1) == PORT_UPDATE_FAILED);
    CHECK(strcmp(c.msg, "the new app's signature was refused: test") == 0);
    CHECK(sVerifyCalls == 1 && appIsOld(&c) && !hasEntry(&c, TAG_DIR "staged"));
    CHECK(holds(&c, "Data/Saves/eeprom.bin", "player save"));
}

static void testStrayStagedFileIsCleared(void)
{
    struct Case c;

    // Arrange
    setUpMac(&c, "stray", "good");
    put(&c, STAGED_APP "/Contents/stray.txt", "left by a dead run");

    // Act
    run(&c, 1);

    // Assert
    CHECK(sVerifyCalls == 1 && !sVerifySawStray);
}

static void testBundleRefusals(void)
{
    static const char *const refused[][2] = {
        { "mac-outside", "unsafe path Iron Sights.app/beside.txt" },
        { "mac-saves", "unsafe path Iron Sights.app/Contents/Resources/Data/Saves/x" },
        { "mac-ini", "unsafe path Iron Sights.app/Contents/Resources/midas.ini" },
        { "mac-case", "unsafe path Iron Sights.app/Contents/resources/DATA/Saves/x" },
        { "mac-parent", "unsafe path Iron Sights.app/Contents/../../../../evil.txt" },
        { "mac-unicode", "unsafe path Iron Sights.app/Contents/Re\xc5\xbfources/Data/Saves/x" },
        { "mac-otherapp", "unsafe path Iron Sights.appX/Contents/x" },
        { "mac-twice", "repeated entry Iron Sights.app/Contents/MacOS/IronSights" },
        { "wrongflavor", "the package is not a macos-arm64-app" },
    };
    size_t i;

    for (i = 0; i < sizeof(refused) / sizeof(refused[0]); i++) {
        struct Case c;

        // Arrange
        setUpMac(&c, "refusals", refused[i][0]);

        // Act, Assert
        CHECK(run(&c, 1) == PORT_UPDATE_FAILED && strcmp(c.msg, refused[i][1]) == 0);
        CHECK(sVerifyCalls == 0 && appIsOld(&c) && !hasEntry(&c, TAG_DIR "staged"));
        CHECK(holds(&c, "Data/Saves/eeprom.bin", "player save") && !has(&c, "Data/Updates/evil.txt"));
    }
}

/* On a disk that ignores case, a name that differs only in case is the same
 * file again; elsewhere it is another file, and no Mac app is installed. */
static void testEntryRepeatedInAnotherCase(void)
{
    struct Case c;
    char staged[TEST_PATH] = "", probe[TEST_PATH];

    // Arrange
    setUpMac(&c, "refusals", "mac-twicecase");
    CHECK(portUpdateJoin(probe, sizeof(probe), c.bundle, "/contents/info.plist"));
    if (!portUpdateExists(probe)) {
        printf("test_update: note: this disk minds case: an entry repeated in another case is not tested\n");
        return;
    }

    // Act, Assert
    CHECK(!stage(&c, "mac-twicecase", staged, sizeof(staged)));
    CHECK(strcmp(c.msg, "repeated entry Iron Sights.app/Contents/info.plist") == 0);
    CHECK(sVerifyCalls == 0 && !hasEntry(&c, TAG_DIR "staged"));
}

/* A staged/ that a refusal cannot remove is named, not passed over. */
static void testStagedThatCannotBeClearedIsNamed(void)
{
    struct Case c;
    char staged[TEST_PATH] = "", held[TEST_PATH];

    // Arrange: the check makes a folder of the staged app read-only
    if (geteuid() == 0) {
        printf("test_update: note: run as root: a staged/ that cannot be cleared is not tested\n");
        return;
    }
    setUpMac(&c, "refusals", "good");
    sVerifyRefuses = sVerifyHolds = 1;

    // Act
    CHECK(!stage(&c, "good", staged, sizeof(staged)));

    // Assert
    CHECK(strstr(c.msg, "the new app's signature was refused: test; cannot clear ") == c.msg);
    CHECK(portUpdateJoin(held, sizeof(held), staged, "/Contents/MacOS") && chmod(held, 0755) == 0);
}

/* An AppImage's variable, inherited from whatever started the game, names a
 * file that is not this install. */
static void testAppImageVariableIsLeftAlone(void)
{
    struct Case c;
    int before;

    // Arrange
    freshMac(&c);
    put(&c, "Other/Other.AppImage", "someone else's");
    snprintf(c.appimage, sizeof(c.appimage), "%sOther/Other.AppImage", c.dir);
    c.env.appimage = c.appimage;
    before = countBelow(c.dir);

    // Act
    CHECK(run(&c, 0) == PORT_UPDATE_INSTALLED && recover(&c) == 0 && portUpdateConfirm(&c.env) == 200);

    // Assert: only Data/Updates, its state and its lock are new
    CHECK(holds(&c, "Other/Other.AppImage", "someone else's") && countBelow(c.dir) == before + 3);
    CHECK(installHolds(&c, "new"));
}

static void testEarlierTagIsSwept(void)
{
    struct Case c;

    // Arrange: what dead runs left, and what is not a release's folder
    freshMac(&c);
    put(&c, "Data/Updates/build-150.1-0123456789ab/staged/Iron Sights.app/Contents/Info.plist", "dead");
    put(&c, "Data/Updates/discard-3/Contents/Info.plist", "dead");
    put(&c, "Data/Updates/notes/mine.txt", "kept");

    // Act
    CHECK(run(&c, 0) == PORT_UPDATE_INSTALLED && portUpdateConfirm(&c.env) == 200);

    // Assert
    CHECK(!hasEntry(&c, "Data/Updates/build-150.1-0123456789ab") && !hasEntry(&c, "Data/Updates/discard-3"));
    CHECK(!hasEntry(&c, "Data/Updates/build-200.1-0123456789ab") && holds(&c, "Data/Updates/notes/mine.txt", "kept"));
}

/* A copy's own install, never confirmed, gives way to a newer build. */
static void testNewerBuildReplacesAnUnconfirmedOne(void)
{
    struct Case c;
    char text[TEST_PATH * 2];

    // Arrange
    freshMac(&c);
    put(&c, "Data/Updates/build-150.1-0123456789ab/previous/Contents/Info.plist", "kept");
    snprintf(text, sizeof(text), "tag=build-150.1-0123456789ab\nbuild=150\napp=%s\nstaged=/x/Iron Sights.app\n"
             "old_id=1\nnew_id=2\nplanned\ninstalled\n", c.bundle);
    put(&c, "Data/Updates/journal.txt", text);

    // Act, Assert
    CHECK(run(&c, 1) == PORT_UPDATE_INSTALLED && installHolds(&c, "new"));
    CHECK(!hasEntry(&c, "Data/Updates/build-150.1-0123456789ab") && portUpdateConfirm(&c.env) == 200);
}

/* A line of cleanup.txt is a folder to finish, below Data/Updates/ and nowhere else. */
static void testCleanupStaysInside(void)
{
    struct Case c;
    char lines[TEST_PATH * 4];

    // Arrange
    freshMac(&c);
    put(&c, "Data/Updates/discard-1/Contents/Info.plist", "left");
    put(&c, "beside.txt", "kept");
    snprintf(lines, sizeof(lines), "%sData/Updates/discard-1\n%s\n%sbeside.txt\n%sData/Updates/../Saves\n", c.dir,
             c.bundle, c.dir, c.dir);
    put(&c, "Data/Updates/cleanup.txt", lines);

    // Act
    CHECK(recover(&c) == 0);

    // Assert
    CHECK(!hasEntry(&c, "Data/Updates/discard-1") && installHolds(&c, "old") && playerUntouched(&c));
    CHECK(holds(&c, "beside.txt", "kept"));
}

#endif

void runBundleTests(const char *fixture)
{
    sFixture = fixture;
    testMacFlavorIsKnown();
    testMacInstallIsFoundByItsBundle();
    testNoBundleIsNotEligible();
    testBundleWithAnotherFlavorIsNotEligible();
    testNoVerifyIsNotEligible();
#ifndef _WIN32
    testRemoveTreeStaysInside();
    testRemoveTreeRemovesLinksUnfollowed();
    testRemoveTreeOfALink();
    testRemoveTreeOfManyFiles();
    testBundleIsStagedWhole();
    testRefusedSignatureLeavesTheInstall();
    testStrayStagedFileIsCleared();
    testBundleRefusals();
    testEntryRepeatedInAnotherCase();
    testStagedThatCannotBeClearedIsNamed();
    testAppImageVariableIsLeftAlone();
    testEarlierTagIsSwept();
    testNewerBuildReplacesAnUnconfirmedOne();
    testCleanupStaysInside();
#endif
}
