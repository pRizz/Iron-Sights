/* Host tests for port/src/port_macos_update.c (UPD-006 Task 4): the app the
 * game runs from, the signature check a new app must pass, and whether an app
 * can be replaced. No game header. Its two arguments are a folder to work
 * under, whose name has a space, and a folder holding what its apps are made
 * of: two small programs, "one" and "two", built from different sources, and
 * "nested.dylib" and the arm64 and x86_64 "universal", which hold the text
 * NESTED_TEXT and, in the x86_64 half only, X86_TEXT. It makes its apps from
 * those and signs them ad hoc, which needs no identity and no keychain; an ad
 * hoc app's designated requirement is the hash of its code, so only a copy of the
 * app meets it. Each case prints its name; a failed check prints its line, and
 * the exit is then 1.
 * scripts/port/test_macos_host.sh builds and runs this. */
#include <Security/CSCommon.h>
#include <dirent.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "port_macos.h"

#define RESOURCE "Contents/Resources/data.txt"
#define UNTOUCHED "untouched"
#define NESTED_TEXT "text in the nested library"
#define X86_TEXT "text in the x86_64 half"

static int s_Failures;

#define CHECK(cond) \
    do \
    { \
        if (!(cond)) \
        { \
            fprintf(stderr, "test_macos_update: FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            s_Failures++; \
        } \
    } while (0)

/* Setup that fails leaves nothing to test: stop there. */
#define SETUP(cond) \
    do \
    { \
        if (!(cond)) \
        { \
            fprintf(stderr, "test_macos_update: SETUP FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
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

static void writeText(const char *app, const char *name, const char *text)
{
    char path[PATH_MAX];
    FILE *f;

    makePath(path, "%s/%s", app, name);
    f = fopen(path, "wb");
    SETUP(f != NULL);
    SETUP(fputs(text, f) >= 0);
    SETUP(fclose(f) == 0);
}

/* Makes the app FOLDER/NAME.app around PROGRAM, without a signature of the
 * bundle, and writes its path to app. */
static void makeApp(char *app, const char *folder, const char *name, const char *program)
{
    char plist[1024];
    int length;

    makePath(app, "%s/%s.app", folder, name);
    SETUP(runs("mkdir -p \"%s/Contents/MacOS\" \"%s/Contents/Resources\"", app, app));
    SETUP(runs("cp \"%s\" \"%s/Contents/MacOS/game\"", program, app));
    length = snprintf(plist, sizeof(plist),
                      "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                      "<plist version=\"1.0\"><dict>\n"
                      "<key>CFBundleExecutable</key><string>game</string>\n"
                      "<key>CFBundleIdentifier</key><string>test.macos-update.%s</string>\n"
                      "<key>CFBundlePackageType</key><string>APPL</string>\n"
                      "</dict></plist>\n",
                      name);
    SETUP(length > 0 && (size_t) length < sizeof(plist));
    writeText(app, "Contents/Info.plist", plist);
    writeText(app, RESOURCE, "the resource as signed");
}

/* Signs the app or library at PATH ad hoc. codesign's own words go to a log in
 * FOLDER, outside the app, and are shown only when it fails. */
static void signCode(const char *path, const char *folder)
{
    SETUP(runs("codesign --force --sign - \"%s\" >\"%s/codesign.log\" 2>&1 || "
               "{ cat \"%s/codesign.log\" >&2; exit 1; }",
               path, folder, folder));
}

/* Changes one byte of TEXT where the file APP/NAME holds it, which must be in
 * one place; the file keeps its length. */
static void alterText(const char *app, const char *name, const char *text)
{
    static char bytes[1 << 20];
    const size_t length = strlen(text);
    char path[PATH_MAX];
    size_t size;
    size_t at = 0;
    size_t i;
    int found = 0;
    FILE *f;

    makePath(path, "%s/%s", app, name);
    f = fopen(path, "r+b");
    SETUP(f != NULL);
    size = fread(bytes, 1, sizeof(bytes), f);
    SETUP(size < sizeof(bytes));
    for (i = 0; i + length <= size; i++)
    {
        if (memcmp(bytes + i, text, length) == 0)
        {
            at = i;
            found++;
        }
    }
    SETUP(found == 1);
    SETUP(fseek(f, (long) at, SEEK_SET) == 0 && fputc('T', f) == 'T' && fclose(f) == 0);
}

/* A signed app and a copy of it, both under WORK/NAME. */
static void makeAppAndCopy(char *app, char *copy, const char *work, const char *name, const char *programs)
{
    char folder[PATH_MAX];
    char program[PATH_MAX];

    makePath(folder, "%s/%s", work, name);
    makePath(program, "%s/one", programs);
    makeApp(app, folder, "installed", program);
    signCode(app, folder);
    makePath(copy, "%s/new copy.app", folder);
    SETUP(runs("cp -R \"%s\" \"%s\"", app, copy));
}

/* Whether APP is refused with a reason that starts as expected; prints it. */
static int refusedWith(const char *app, const char *maybeReference, const char *start)
{
    char reason[128] = UNTOUCHED;
    const int met = portMacCodeMeets(app, maybeReference, reason, sizeof(reason));

    printf("    %d, %s\n", met, reason);
    return met == 0 && strncmp(reason, start, strlen(start)) == 0;
}

static void aCopyMeetsTheAppsRequirement(const char *work, const char *programs)
{
    char app[PATH_MAX];
    char copy[PATH_MAX];
    char reason[128] = UNTOUCHED;

    puts("a copy of an app meets its requirement");
    /* Arrange */
    makeAppAndCopy(app, copy, work, "copy", programs);
    /* Act and assert */
    CHECK(portMacCodeMeets(copy, app, reason, sizeof(reason)) == 1);
    CHECK(strcmp(reason, UNTOUCHED) == 0);
}

static void aChangedResourceIsRefused(const char *work, const char *programs)
{
    char app[PATH_MAX];
    char copy[PATH_MAX];

    puts("a changed resource is refused");
    /* Arrange */
    makeAppAndCopy(app, copy, work, "changed", programs);
    writeText(copy, RESOURCE, "another resource");
    /* Act and assert */
    CHECK(refusedWith(copy, app, "status -67"));
}

static void aFileAddedInsideContentsIsRefused(const char *work, const char *programs)
{
    char app[PATH_MAX];
    char copy[PATH_MAX];

    puts("a file added inside Contents is refused");
    /* Arrange */
    makeAppAndCopy(app, copy, work, "added inside", programs);
    writeText(copy, "Contents/added.txt", "added");
    /* Act and assert */
    CHECK(refusedWith(copy, app, "status -67"));
}

static void aFileAddedBesideContentsIsRefused(const char *work, const char *programs)
{
    char app[PATH_MAX];
    char copy[PATH_MAX];

    puts("a file added beside Contents is refused");
    /* Arrange */
    makeAppAndCopy(app, copy, work, "added beside", programs);
    writeText(copy, "added.txt", "added");
    /* Act and assert */
    CHECK(refusedWith(copy, app, "status -67"));
}

static void aDifferentAppIsRefused(const char *work, const char *programs)
{
    char app[PATH_MAX];
    char copy[PATH_MAX];
    char other[PATH_MAX];
    char program[PATH_MAX];
    char expected[64];

    puts("a different app, sound in itself, is refused");
    /* Arrange */
    makeAppAndCopy(app, copy, work, "different", programs);
    makePath(program, "%s/two", programs);
    makeApp(other, work, "other", program);
    signCode(other, work);
    snprintf(expected, sizeof(expected), "status %d", (int) errSecCSReqFailed);
    /* Act and assert */
    CHECK(refusedWith(other, app, expected));
}

/* The two cases below first check that the copy is accepted as signed, so
 * that the changed byte is what refuses it. */
static void anAlteredNestedLibraryIsRefused(const char *work, const char *programs)
{
    char folder[PATH_MAX];
    char program[PATH_MAX];
    char app[PATH_MAX];
    char copy[PATH_MAX];
    char reason[128] = UNTOUCHED;

    puts("an altered library nested in the app is refused");
    /* Arrange */
    makePath(folder, "%s/nested", work);
    makePath(program, "%s/one", programs);
    makeApp(app, folder, "installed", program);
    SETUP(runs("mkdir \"%s/Contents/Frameworks\"", app));
    SETUP(runs("cp \"%s/nested.dylib\" \"%s/Contents/Frameworks/\"", programs, app));
    makePath(copy, "%s/Contents/Frameworks/nested.dylib", app);
    signCode(copy, folder);
    signCode(app, folder);
    makePath(copy, "%s/new copy.app", folder);
    SETUP(runs("cp -R \"%s\" \"%s\"", app, copy));
    CHECK(portMacCodeMeets(copy, app, reason, sizeof(reason)) == 1 && strcmp(reason, UNTOUCHED) == 0);
    alterText(copy, "Contents/Frameworks/nested.dylib", NESTED_TEXT);
    /* Act and assert */
    CHECK(refusedWith(copy, app, "status -67"));
}

static void anAlteredHalfForAnotherProcessorIsRefused(const char *work, const char *programs)
{
    char folder[PATH_MAX];
    char program[PATH_MAX];
    char app[PATH_MAX];
    char copy[PATH_MAX];
    char reason[128] = UNTOUCHED;

    puts("an app altered in its half for another processor is refused");
    /* Arrange */
    makePath(folder, "%s/universal", work);
    makePath(program, "%s/universal", programs);
    makeApp(app, folder, "installed", program);
    signCode(app, folder);
    makePath(copy, "%s/new copy.app", folder);
    SETUP(runs("cp -R \"%s\" \"%s\"", app, copy));
    CHECK(portMacCodeMeets(copy, app, reason, sizeof(reason)) == 1 && strcmp(reason, UNTOUCHED) == 0);
    alterText(copy, "Contents/MacOS/game", X86_TEXT);
    /* Act and assert */
    CHECK(refusedWith(copy, app, "status -67"));
}

static void aLinkToASoundAppIsRefused(const char *work, const char *programs)
{
    char app[PATH_MAX];
    char copy[PATH_MAX];
    char link[PATH_MAX];

    puts("a symbolic link to a sound app is refused, with a slash or \"/.\" after it too");
    /* Arrange */
    makeAppAndCopy(app, copy, work, "linked", programs);
    makePath(link, "%s/linked/link.app", work);
    SETUP(symlink(copy, link) == 0);
    /* Act and assert */
    CHECK(refusedWith(link, app, "not a real folder"));
    makePath(link, "%s/linked/link.app/", work);
    CHECK(refusedWith(link, app, "not a real folder"));
    makePath(link, "%s/linked/link.app/.", work);
    CHECK(refusedWith(link, app, "not a real folder"));
}

static void anUnsignedReferenceAndAMissingAppAreNamed(const char *work, const char *programs)
{
    char app[PATH_MAX];
    char copy[PATH_MAX];
    char missing[PATH_MAX];

    puts("a reference with no signature, and an app that is not there, are named");
    /* Arrange */
    makeAppAndCopy(app, copy, work, "unsigned", programs);
    makePath(missing, "%s/unsigned/missing.app", work);
    SETUP(runs("cp -R \"%s\" \"%s/unsigned/bare.app\"", app, work));
    SETUP(runs("codesign --remove-signature \"%s/unsigned/bare.app\"", work));
    makePath(app, "%s/unsigned/bare.app", work);
    /* Act and assert */
    CHECK(refusedWith(copy, app, "no requirement for this app: status -67"));
    CHECK(refusedWith(copy, missing, "no requirement for this app: status "));
    CHECK(refusedWith(missing, copy, "not a real folder"));
}

/* What the game does: this program, run from inside an app, asks about its
 * own app and about another. */
static int asAnApp(const char *app, const char *copy, const char *other)
{
    char path[PATH_MAX] = UNTOUCHED;
    char expected[64];
    char reason[128] = UNTOUCHED;

    snprintf(expected, sizeof(expected), "status %d", (int) errSecCSReqFailed);
    CHECK(portMacBundlePath(path, sizeof(path)) == strlen(app));
    CHECK(strcmp(path, app) == 0);
    CHECK(portMacBundlePath(path, strlen(app)) == 0);
    CHECK(portMacCodeMeets(copy, NULL, reason, sizeof(reason)) == 1);
    CHECK(strcmp(reason, UNTOUCHED) == 0);
    CHECK(refusedWith(other, NULL, expected));
    return s_Failures != 0;
}

static void aRunningAppKnowsItsPathAndRequirement(const char *work, const char *programs, const char *self)
{
    char app[PATH_MAX];
    char copy[PATH_MAX];
    char other[PATH_MAX];
    char folder[PATH_MAX];
    char real[PATH_MAX];

    puts("a running app knows its own path and checks against its own requirement");
    /* Arrange: the executable's path is a real one, so the expected one is too */
    makeAppAndCopy(other, copy, work, "running", programs);
    makePath(folder, "%s/running", work);
    makeApp(app, folder, "Running Game", self);
    signCode(app, folder);
    makePath(copy, "%s/running copy.app", folder);
    SETUP(runs("cp -R \"%s\" \"%s\"", app, copy));
    SETUP(realpath(app, real) != NULL);
    fflush(stdout);
    /* Act and assert */
    CHECK(runs("\"%s/Contents/MacOS/game\" --as-app \"%s\" \"%s\" \"%s\"", app, real, copy, other));
}

static void theBundlePathFollowsTheExecutables(void)
{
    static const struct
    {
        const char *executable;
        const char *app;
    } cases[] = {
        { "/Applications/Iron Sights.app/Contents/MacOS/IronSights", "/Applications/Iron Sights.app" },
        { "/a folder/x.app/Contents/MacOS/a name", "/a folder/x.app" },
        { "/a folder/IronSights", "" },
        { "/a folder/x.app/Contents/Resources/IronSights", "" },
        { "/a folder/x.app/Contents/MacOS/deeper/IronSights", "" },
        { "/a folder/x/Contents/MacOS/IronSights", "" },
        { "/a folder/x.app/Contents/MacOS/", "" },
        { "IronSights", "" },
    };
    size_t i;

    puts("the bundle's path follows from the executable's");
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
    {
        const size_t length = strlen(cases[i].app);
        char out[PATH_MAX] = UNTOUCHED;

        CHECK(portMacBundlePathOf(cases[i].executable, out, sizeof(out)) == length);
        CHECK(strcmp(out, length != 0 ? cases[i].app : UNTOUCHED) == 0);
    }
}

static void aBundlePathThatDoesNotFitIsNone(void)
{
    static const char executable[] = "/a b/x.app/Contents/MacOS/game";
    char out[sizeof("/a b/x.app")] = UNTOUCHED;

    puts("a bundle path that does not fit is none");
    CHECK(portMacBundlePathOf(executable, out, sizeof(out) - 1) == 0);
    CHECK(strcmp(out, UNTOUCHED) == 0);
    CHECK(portMacBundlePathOf(executable, out, sizeof(out)) == sizeof(out) - 1);
}

static int countEntries(const char *folder)
{
    DIR *dir = opendir(folder);
    int count = 0;

    SETUP(dir != NULL);
    while (readdir(dir) != NULL)
    {
        count++;
    }
    closedir(dir);
    return count;
}

/* portMacAppReplaceable's answer for FOLDER/NAME.app with the two folders'
 * modes as given. The modes are put back before anything is checked, so that
 * the work folder can be removed. A file made and removed again would leave
 * the count alone but not the folder's modification time. */
static int replaceableWithModes(const char *work, const char *name, mode_t folderMode, mode_t appMode)
{
    char folder[PATH_MAX];
    char app[PATH_MAX];
    struct stat before[2];
    struct stat after[2];
    int entries[2];
    int result;

    makePath(folder, "%s/%s", work, name);
    makePath(app, "%s/x.app", folder);
    SETUP(runs("mkdir -p \"%s/Contents\"", app));
    entries[0] = countEntries(folder);
    entries[1] = countEntries(app);
    SETUP(chmod(app, appMode) == 0 && chmod(folder, folderMode) == 0);
    SETUP(stat(folder, &before[0]) == 0);
    before[1] = before[0];
    if ((folderMode & S_IXUSR) != 0)
    {
        SETUP(stat(app, &before[1]) == 0);
    }

    result = portMacAppReplaceable(app);

    SETUP(chmod(folder, 0755) == 0 && chmod(app, 0755) == 0);
    SETUP(stat(folder, &after[0]) == 0 && stat(app, &after[1]) == 0);
    CHECK(countEntries(folder) == entries[0] && countEntries(app) == entries[1]);
    CHECK(memcmp(&before[0].st_mtimespec, &after[0].st_mtimespec, sizeof(struct timespec)) == 0);
    if ((folderMode & S_IXUSR) != 0)
    {
        CHECK(memcmp(&before[1].st_mtimespec, &after[1].st_mtimespec, sizeof(struct timespec)) == 0);
    }
    return result;
}

static void anAppInAWritableFolderIsReplaceable(const char *work)
{
    puts("an app in a writable folder is replaceable, and nothing is written");
    CHECK(replaceableWithModes(work, "writable", 0755, 0755) == 1);
}

static void anAppInAReadOnlyFolderIsNot(const char *work)
{
    puts("an app in a folder that is read-only, or cannot be searched, is not");
    CHECK(replaceableWithModes(work, "read-only folder", 0555, 0755) == 0);
    CHECK(replaceableWithModes(work, "unsearchable folder", 0655, 0755) == 0);
}

static void aReadOnlyAppIsNot(const char *work)
{
    puts("a read-only app is not");
    CHECK(replaceableWithModes(work, "read-only app", 0755, 0555) == 0);
}

static void aPathWithoutAParentOrAnAppIsNot(const char *work)
{
    char missing[PATH_MAX];

    puts("a path with no parent part, or with no app at it, is not");
    /* Arrange: "." is there and writable, but names no parent */
    makePath(missing, "%s/missing.app", work);
    /* Act and assert */
    CHECK(portMacAppReplaceable(".") == 0);
    CHECK(portMacAppReplaceable("") == 0);
    CHECK(portMacAppReplaceable(missing) == 0);
}

static void onlyPathsOnOneDiskAreOnTheSameDisk(const char *work)
{
    static const char system[] = "/usr/bin";
    char folder[PATH_MAX];
    char missing[PATH_MAX];
    struct stat here;
    struct stat there;

    puts("two paths on one disk are on the same one; another disk's, or a missing one, is not");
    /* Arrange */
    makePath(folder, "%s/same disk", work);
    makePath(missing, "%s/same disk/missing", work);
    SETUP(mkdir(folder, 0755) == 0);
    SETUP(stat(work, &here) == 0 && stat(system, &there) == 0);
    /* Act and assert */
    CHECK(portMacSameDisk(work, folder) == 1);
    CHECK(portMacSameDisk(missing, folder) == 0);
    CHECK(portMacSameDisk(folder, missing) == 0);
    CHECK(portMacSameDisk(work, "/dev") == 0);  /* a file system of its own on every Mac */
    if (here.st_dev == there.st_dev)
    {
        printf("note: %s is on the test's own disk here: that case is skipped\n", system);
        return;
    }
    CHECK(portMacSameDisk(work, system) == 0);
}

int main(int argc, char **argv)
{
    if (argc == 5 && strcmp(argv[1], "--as-app") == 0)
    {
        return asAnApp(argv[2], argv[3], argv[4]);
    }
    if (argc != 3)
    {
        fprintf(stderr, "usage: %s FOLDER PROGRAMS\n", argv[0]);
        return 2;
    }
    aCopyMeetsTheAppsRequirement(argv[1], argv[2]);
    aChangedResourceIsRefused(argv[1], argv[2]);
    aFileAddedInsideContentsIsRefused(argv[1], argv[2]);
    aFileAddedBesideContentsIsRefused(argv[1], argv[2]);
    aDifferentAppIsRefused(argv[1], argv[2]);
    anAlteredNestedLibraryIsRefused(argv[1], argv[2]);
    anAlteredHalfForAnotherProcessorIsRefused(argv[1], argv[2]);
    aLinkToASoundAppIsRefused(argv[1], argv[2]);
    anUnsignedReferenceAndAMissingAppAreNamed(argv[1], argv[2]);
    aRunningAppKnowsItsPathAndRequirement(argv[1], argv[2], argv[0]);
    theBundlePathFollowsTheExecutables();
    aBundlePathThatDoesNotFitIsNone();
    anAppInAWritableFolderIsReplaceable(argv[1]);
    anAppInAReadOnlyFolderIsNot(argv[1]);
    aReadOnlyAppIsNot(argv[1]);
    aPathWithoutAParentOrAnAppIsNot(argv[1]);
    onlyPathsOnOneDiskAreOnTheSameDisk(argv[1]);
    return s_Failures != 0;
}
