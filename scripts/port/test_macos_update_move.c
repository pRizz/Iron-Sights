/* Host tests for what a move asks macOS in port/src/port_macos_update.c
 * (UPD-007 Task 6): the player's home, the two Applications folders for a
 * given home, whether a folder is one of them or inside one (what a test build
 * refuses), and an app's build number from its Info.plist. No game header.
 * Its two arguments are a folder to work under, whose name has a space, and a
 * small program to make apps around, which it signs ad hoc (no identity, no
 * keychain). Of the real Applications folders, "/Applications" is only asked
 * about and linked to from the work folder: nothing in either is written. Each case prints its name; a failed check
 * prints its line, and the exit is then 1.
 * scripts/port/test_macos_host.sh builds and runs this. */
#include <limits.h>
#include <pwd.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "port_macos.h"

#define UNTOUCHED "untouched"

static int s_Failures;

#define CHECK(cond) \
    do \
    { \
        if (!(cond)) \
        { \
            fprintf(stderr, "test_macos_update_move: FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            s_Failures++; \
        } \
    } while (0)

/* Setup that fails leaves nothing to test: stop there. */
#define SETUP(cond) \
    do \
    { \
        if (!(cond)) \
        { \
            fprintf(stderr, "test_macos_update_move: SETUP FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            exit(1); \
        } \
    } while (0)

__attribute__((format(printf, 2, 3))) static void makePath(char *out, const char *format, ...)
{
    va_list arguments;
    int length;

    va_start(arguments, format);
    length = vsnprintf(out, PATH_MAX, format, arguments);
    va_end(arguments);
    SETUP(length > 0 && length < PATH_MAX);
}

/* 1 when the shell command ends with status 0. */
__attribute__((format(printf, 1, 2))) static int runs(const char *format, ...)
{
    char command[3 * PATH_MAX];
    va_list arguments;
    int length;

    va_start(arguments, format);
    length = vsnprintf(command, sizeof(command), format, arguments);
    va_end(arguments);
    SETUP(length > 0 && (size_t) length < sizeof(command));
    return system(command) == 0;
}

/* Makes WORK/NAME.app around PROGRAM and signs it ad hoc. maybeValue is the
 * XML of CFBundleVersion's value, NULL for a plist without the key. */
static void makeApp(char *app, const char *work, const char *name, const char *program, const char *maybeValue)
{
    char path[PATH_MAX];
    FILE *f;

    makePath(app, "%s/%s.app", work, name);
    SETUP(runs("mkdir -p \"%s/Contents/MacOS\"", app));
    SETUP(runs("cp \"%s\" \"%s/Contents/MacOS/game\"", program, app));
    makePath(path, "%s/Contents/Info.plist", app);
    f = fopen(path, "wb");
    SETUP(f != NULL);
    SETUP(fprintf(f,
                  "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                  "<plist version=\"1.0\"><dict>\n"
                  "<key>CFBundleExecutable</key><string>game</string>\n"
                  "<key>CFBundleIdentifier</key><string>test.macos-update-move</string>\n"
                  "<key>CFBundlePackageType</key><string>APPL</string>\n"
                  "%s%s\n"
                  "</dict></plist>\n",
                  maybeValue != NULL ? "<key>CFBundleVersion</key>" : "",
                  maybeValue != NULL ? maybeValue : "") > 0);
    SETUP(fclose(f) == 0);
    SETUP(runs("codesign --force --sign - \"%s\" >\"%s/codesign.log\" 2>&1 || "
               "{ cat \"%s/codesign.log\" >&2; exit 1; }",
               app, work, work));
}

static void theFoldersFollowTheHome(void)
{
    char out[PATH_MAX] = UNTOUCHED;

    puts("the two Applications folders are the system's and the home's");
    CHECK(portMacApplicationsFolder(0, "/Users/a person", out, sizeof(out)) == 1);
    CHECK(strcmp(out, "/Applications/") == 0);
    CHECK(portMacApplicationsFolder(1, "/Users/a person", out, sizeof(out)) == 1);
    CHECK(strcmp(out, "/Users/a person/Applications/") == 0);
    CHECK(portMacApplicationsFolder(1, "/Users/a person//", out, sizeof(out)) == 1);
    CHECK(strcmp(out, "/Users/a person/Applications/") == 0);
}

static void thereIsNoThirdFolderAndNoneWithoutAHome(void)
{
    char out[PATH_MAX] = UNTOUCHED;

    puts("there is no folder past the second, before the first, or of no home");
    CHECK(portMacApplicationsFolder(2, "/Users/a person", out, sizeof(out)) == 0);
    CHECK(portMacApplicationsFolder(-1, "/Users/a person", out, sizeof(out)) == 0);
    CHECK(portMacApplicationsFolder(1, NULL, out, sizeof(out)) == 0);
    CHECK(portMacApplicationsFolder(1, "a relative home", out, sizeof(out)) == 0);
    CHECK(strcmp(out, UNTOUCHED) == 0);
}

static void aFolderThatDoesNotFitIsNone(void)
{
    char out[sizeof("/Users/a/Applications/")] = UNTOUCHED;

    puts("a folder that does not fit is none, and nothing is written");
    CHECK(portMacApplicationsFolder(0, "/Users/a", out, sizeof("/Applications/") - 1) == 0);
    CHECK(portMacApplicationsFolder(1, "/Users/a", out, sizeof(out) - 1) == 0);
    CHECK(strcmp(out, UNTOUCHED) == 0);
    CHECK(portMacApplicationsFolder(1, "/Users/a", out, sizeof(out)) == 1);
}

static void theHomeIsTheVariablesOrTheSystems(void)
{
    const struct passwd *user = getpwuid(getuid());

    puts("the home is HOME when it is absolute, else the one the system names");
    SETUP(user != NULL && user->pw_dir != NULL);
    SETUP(setenv("HOME", "/a folder/a home", 1) == 0);
    CHECK(strcmp(portMacHomeFolder(), "/a folder/a home") == 0);
    SETUP(setenv("HOME", "relative", 1) == 0);
    CHECK(strcmp(portMacHomeFolder(), user->pw_dir) == 0);
    SETUP(unsetenv("HOME") == 0);
    CHECK(strcmp(portMacHomeFolder(), user->pw_dir) == 0);
}

static void anAppsBuildIsItsBundleVersion(const char *work, const char *program)
{
    static const struct
    {
        const char *name;
        const char *value;
        long build;
    } cases[] = {
        { "plain", "<string>859</string>", 859 },
        { "dotted", "<string>1.2</string>", 0 },
        { "no version", NULL, 0 },
        { "empty", "<string></string>", 0 },
        { "negative", "<string>-859</string>", 0 },
        { "letters", "<string>859a</string>", 0 },
        { "too large", "<string>99999999999999999999</string>", 0 },
        { "not a string", "<integer>859</integer>", 0 },
    };
    char app[PATH_MAX];
    size_t i;

    puts("an app's build is its CFBundleVersion when that is a number");
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
    {
        long build;

        makeApp(app, work, cases[i].name, program, cases[i].value);
        build = portMacAppBuild(app);
        printf("    %s: %ld\n", cases[i].name, build);
        CHECK(build == cases[i].build);
    }
}

static void anAppWithoutAReadablePlistHasNoBuild(const char *work, const char *program)
{
    char app[PATH_MAX];
    char path[PATH_MAX];

    puts("an app with no plist, a broken one or one that is no file has no build");
    makeApp(app, work, "no plist", program, "<string>859</string>");
    makePath(path, "%s/Contents/Info.plist", app);
    SETUP(unlink(path) == 0);
    CHECK(portMacAppBuild(app) == 0);
    SETUP(runs("echo 'not a property list {' >\"%s\"", path));
    CHECK(portMacAppBuild(app) == 0);
    SETUP(unlink(path) == 0 && mkfifo(path, 0644) == 0);  /* opening it would wait for a writer */
    CHECK(portMacAppBuild(app) == 0);
    makePath(path, "%s/missing.app", work);
    CHECK(portMacAppBuild(path) == 0);
}

static void aLinkAtTheAppsPathHasNoBuild(const char *work, const char *program)
{
    char app[PATH_MAX];
    char link[PATH_MAX];

    puts("a link to an app has no build, with a slash after it too");
    makeApp(app, work, "linked to", program, "<string>859</string>");
    makePath(link, "%s/link.app", work);
    SETUP(symlink(app, link) == 0);
    CHECK(portMacAppBuild(app) == 859);
    CHECK(portMacAppBuild(link) == 0);
    makePath(link, "%s/link.app/", work);
    CHECK(portMacAppBuild(link) == 0);
}

/* Whether portMacIsApplicationsFolder says of WORK/NAME what is expected. */
static int saidOf(const char *work, const char *name, const char *home, int expected)
{
    char folder[PATH_MAX];
    int answer;

    makePath(folder, "%s/%s", work, name);
    answer = portMacIsApplicationsFolder(folder, home);
    printf("    %d, %s\n", answer, name);
    return answer == expected;
}

static void theApplicationsFoldersAreToldApart(const char *work)
{
    char home[PATH_MAX];
    char bare[PATH_MAX];

    puts("a folder that is, or lies inside, an Applications folder is told apart, by whatever path");
    /* Arrange: a home with the folder, and one that has yet to make it */
    makePath(home, "%s/a home", work);
    makePath(bare, "%s/bare home", work);
    SETUP(runs("mkdir -p \"%s/Applications/Sub\" \"%s/Applications other\" \"%s/Apps\" \"%s\"", home, home, home,
               bare));
    SETUP(runs("ln -s \"%s/Applications\" \"%s/to it\"", home, work));
    SETUP(runs("ln -s \"%s/Applications/Sub\" \"%s/to inside\"", home, work));
    SETUP(runs("ln -s \"%s/Applications\" \"%s/to nowhere\"", bare, work));
    SETUP(runs("ln -s /Applications \"%s/to the system's\"", work));
    /* Act and assert */
    CHECK(saidOf(work, "a home/Applications", home, 1));
    CHECK(saidOf(work, "a home/Applications/", home, 1));
    CHECK(saidOf(work, "a home/applications/", home, 1));
    CHECK(saidOf(work, "a home/Apps/../Applications", home, 1));
    CHECK(saidOf(work, "a home/Applications/Sub/", home, 1));
    CHECK(saidOf(work, "a home/Applications/not made/yet/", home, 1));
    CHECK(saidOf(work, "to it/", home, 1));
    CHECK(saidOf(work, "to inside", home, 1));
    CHECK(saidOf(work, "to it/not made", home, 1));
    CHECK(saidOf(work, "a home/Applications other/", home, 0));
    CHECK(saidOf(work, "a home/Apps", home, 0));
    CHECK(saidOf(work, "a home", home, 0));
    CHECK(saidOf(work, "not made/places", home, 0));
    CHECK(saidOf(work, "bare home/Applications/", bare, 1));
    CHECK(saidOf(work, "bare home/APPLICATIONS/Sub", bare, 1));
    CHECK(saidOf(work, "bare home//./Applications", bare, 1));
    CHECK(saidOf(work, "bare home/Apps", bare, 0));
    /* what cannot be told is not let through: a link to nowhere, ".." after a missing part */
    CHECK(saidOf(work, "to nowhere", bare, 1));
    CHECK(saidOf(work, "not made/../Apps", home, 1));
    CHECK(portMacIsApplicationsFolder("a relative folder", home) == 1);
    /* the system's own folder, for any home and for none; only asked about */
    CHECK(portMacIsApplicationsFolder("/Applications", home) == 1);
    CHECK(portMacIsApplicationsFolder("/Applications/Sub/", NULL) == 1);
    CHECK(saidOf(work, "to the system's/", home, 1));
    CHECK(saidOf(work, "a home/Apps", NULL, 0));
}

/* The Data volume's spelling of the folder at path, which realpath keeps: 1
 * with it in out when this Mac has one for that folder, else 0. */
static int dataSpelling(const char *path, char *out)
{
    char real[PATH_MAX];
    struct stat plain;
    struct stat data;

    SETUP(realpath(path, real) != NULL && stat(real, &plain) == 0);
    makePath(out, "/System/Volumes/Data%s", real);
    return stat(out, &data) == 0 && data.st_dev == plain.st_dev && data.st_ino == plain.st_ino;
}

static void aFolderNotMadeYetIsToldByAnySpelling(const char *work)
{
    char bare[PATH_MAX];
    char link[PATH_MAX];
    char other[PATH_MAX];
    char name[PATH_MAX];

    puts("a home's Applications folder that is not there yet is told by another spelling of the home");
    /* Arrange: "bare home" has no such folder, and none is made */
    makePath(bare, "%s/bare home", work);
    makePath(link, "%s/home link", work);
    SETUP(symlink(bare, link) == 0);
    if (!dataSpelling(bare, other))
    {
        puts("    note: no Data volume spelling of the work folder; a link to the home stands in");
        makePath(other, "%s", link);
    }
    makePath(name, "%s/data link", work);
    SETUP(symlink(other, name) == 0);
    /* Act and assert: the folder's spelling differs, then the home's */
    CHECK(saidOf(work, "home link/Applications", bare, 1));
    CHECK(saidOf(work, "home link/APPLICATIONS/sub", bare, 1));
    CHECK(saidOf(work, "home link/Apps", bare, 0));
    CHECK(saidOf(work, "data link/Applications", bare, 1));
    CHECK(saidOf(work, "data link/applications/sub", bare, 1));
    CHECK(saidOf(work, "data link/Apps", bare, 0));
    CHECK(saidOf(work, "data link/Applications other", bare, 0));
    makePath(name, "%s/Applications", other);
    CHECK(portMacIsApplicationsFolder(name, bare) == 1);
    makePath(name, "%s/Applications/sub", other);
    CHECK(portMacIsApplicationsFolder(name, bare) == 1);
    CHECK(saidOf(work, "bare home/Applications", other, 1));
    CHECK(saidOf(work, "bare home/Applications/sub", link, 1));
    CHECK(saidOf(work, "bare home/Apps", other, 0));
    /* nor is the home there yet */
    makePath(name, "%s/no home", other);
    CHECK(saidOf(work, "bare home/no home/Applications", name, 1));
    CHECK(saidOf(work, "bare home/no home/Apps", name, 0));
    makePath(name, "%s/Applications", bare);
    CHECK(access(name, F_OK) != 0);
}

static void theSystemsHomeIgnoresTheVariable(void)
{
    const struct passwd *user = getpwuid(getuid());

    puts("the system's home does not follow HOME");
    SETUP(user != NULL && user->pw_dir != NULL);
    SETUP(setenv("HOME", "/a folder/a home", 1) == 0);
    CHECK(strcmp(portMacSystemHomeFolder(), user->pw_dir) == 0);
}

int main(int argc, char **argv)
{
    if (argc != 3)
    {
        fprintf(stderr, "usage: %s FOLDER PROGRAM\n", argv[0]);
        return 2;
    }
    theFoldersFollowTheHome();
    thereIsNoThirdFolderAndNoneWithoutAHome();
    aFolderThatDoesNotFitIsNone();
    theHomeIsTheVariablesOrTheSystems();
    anAppsBuildIsItsBundleVersion(argv[1], argv[2]);
    anAppWithoutAReadablePlistHasNoBuild(argv[1], argv[2]);
    aLinkAtTheAppsPathHasNoBuild(argv[1], argv[2]);
    theApplicationsFoldersAreToldApart(argv[1]);
    aFolderNotMadeYetIsToldByAnySpelling(argv[1]);
    theSystemsHomeIgnoresTheVariable();
    return s_Failures != 0;
}
