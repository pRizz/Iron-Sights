/* The updater's bundle kind, the Mac's whole app (FORK-095 UPD-006), against
 * update_fixture.py's Mac installs: the app and its data root are apart, and
 * both have a space in their paths, as the real ones do. Run by
 * test_update.sh. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test_update.h"

static int sVerifyCalls, sVerifyRefuses;
static char sVerifyPath[TEST_PATH];

static int fakeVerify(const char *app, char *reason, size_t reasonsize)
{
    sVerifyCalls++;
    snprintf(sVerifyPath, sizeof(sVerifyPath), "%s", app);
    if (sVerifyRefuses) {
        snprintf(reason, reasonsize, "test");
        return 0;
    }
    return 1;
}

/* The install "mac NAME": the data root is the case's dir, and the app is
 * beside its Application Support. */
static void setUpMac(struct Case *c, const char *name, const char *release)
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
    sVerifyCalls = 0;
}

/* The installed app's executable and package file, as the fixture wrote them. */
static int appIsOld(const struct Case *c)
{
    char path[TEST_PATH + 8];
    size_t size;
    char *data;
    int old;

    data = portUpdateReadFile(c->exe, 4096, &size);
    old = data != NULL && size == strlen("old game") && memcmp(data, "old game", size) == 0;
    free(data);
    snprintf(path, sizeof(path), "%s.old", c->exe);
    return old && !portUpdateExists(path);
}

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

static void testAppImageVariableIsIgnoredForABundle(void)
{
    struct Case c;

    // Arrange
    setUpMac(&c, "appimage", "good");
    snprintf(c.appimage, sizeof(c.appimage), "%sIron-Sights.AppImage", c.dir);
    c.env.appimage = c.appimage;
    c.env.check_only = 1;

    // Act, Assert
    CHECK(run(&c, 0) == PORT_UPDATE_AVAILABLE && strstr(c.msg, "200") != NULL);
    CHECK(!portUpdateExists(c.appimage));
}

/* Until the swap is built, an install stops before it downloads or writes
 * anything in the app. */
static void testMacInstallIsNotBuiltYet(void)
{
    struct Case c;

    // Arrange
    setUpMac(&c, "notbuilt", "good");
    sHttpCalls = 0;

    // Act, Assert
    CHECK(run(&c, 0) == PORT_UPDATE_FAILED && strcmp(c.msg, "not built yet") == 0);
    CHECK(sHttpCalls == 2);  /* the build info and the sums, not the package */
    CHECK(appIsOld(&c) && !has(&c, "Data/Updates/build-200.1-0123456789ab"));
    CHECK(holds(&c, "Data/Saves/eeprom.bin", "player save"));
}

void runBundleTests(const char *fixture)
{
    sFixture = fixture;
    testMacFlavorIsKnown();
    testMacInstallIsFoundByItsBundle();
    testNoBundleIsNotEligible();
    testNoVerifyIsNotEligible();
    testAppImageVariableIsIgnoredForABundle();
    testMacInstallIsNotBuiltYet();
}
