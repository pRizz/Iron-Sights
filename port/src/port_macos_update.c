/* What the in-game updater asks macOS (UPD-006 Task 4, FORK-095): which app
 * this process runs from, whether the app that would replace it is sealed and
 * signed by the same signer, and whether the player may replace it; and, for a
 * move (UPD-007 Task 6), the folders apps are kept in and an app's build. Plain C
 * on the Security and CoreFoundation frameworks. CMake compiles this file
 * only for a macOS video build with GE_MAC_UPDATER on.
 * scripts/port/test_macos_host.sh tests it (test_macos_update.c and
 * test_macos_update_move.c), and scripts/port/macos/update_probe.c is where the
 * check was first measured. */
#include "port_macos.h"

#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>
#include <errno.h>
#include <limits.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syslimits.h>
#include <unistd.h>

size_t portMacBundlePathOf(const char *exePath, char *out, size_t size)
{
    static const char tail[] = "/Contents/Resources/";
    char resources[PATH_MAX];
    size_t length = portMacBundleResources(exePath, resources, sizeof(resources));

    if (length == 0)
    {
        return 0;
    }
    length -= sizeof(tail) - 1;
    if (length >= size)
    {
        return 0;
    }
    memcpy(out, resources, length);
    out[length] = '\0';
    return length;
}

size_t portMacBundlePath(char *out, size_t size)
{
    char executable[PATH_MAX];

    if (portMacExecutablePath(executable, sizeof(executable)) == 0)
    {
        return 0;
    }
    return portMacBundlePathOf(executable, out, size);
}

/* The code at path, for the caller to release; *code is left NULL on failure. */
static OSStatus codeAtPath(const char *path, SecStaticCodeRef *code)
{
    CFURLRef maybeUrl = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *) path, (CFIndex) strlen(path), true);
    OSStatus status;

    if (maybeUrl == NULL)
    {
        return errSecParam;
    }
    status = SecStaticCodeCreateWithPath(maybeUrl, kSecCSDefaultFlags, code);
    CFRelease(maybeUrl);
    return status;
}

/* This process's code as it is on disk, for the caller to release. */
static OSStatus codeOfThisProcess(SecStaticCodeRef *code)
{
    SecCodeRef self = NULL;
    OSStatus status = SecCodeCopySelf(kSecCSDefaultFlags, &self);

    if (status != errSecSuccess)
    {
        return status;
    }
    status = SecCodeCopyStaticCode(self, kSecCSDefaultFlags, code);
    CFRelease(self);
    return status;
}

/* The reference's designated requirement, for the caller to release. */
static OSStatus requirementOf(const char *maybeReference, SecRequirementRef *requirement)
{
    SecStaticCodeRef code = NULL;
    OSStatus status = maybeReference != NULL ? codeAtPath(maybeReference, &code) : codeOfThisProcess(&code);

    if (status != errSecSuccess)
    {
        return status;
    }
    status = SecCodeCopyDesignatedRequirement(code, kSecCSDefaultFlags, requirement);
    CFRelease(code);
    return status;
}

/* 1 when path itself, not what a link there names, is a folder. lstat follows
 * a link whose path ends in '/' or "/.", so such a path is none. */
static int isRealFolder(const char *path)
{
    const size_t length = strlen(path);
    struct stat info;

    if (length == 0 || path[length - 1] == '/' ||
        (path[length - 1] == '.' && (length == 1 || path[length - 2] == '/')))
    {
        return 0;
    }
    return lstat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

int portMacCodeMeets(const char *app, const char *maybe_reference, char *reason, size_t reasonsize)
{
    const SecCSFlags flags = kSecCSCheckAllArchitectures | kSecCSCheckNestedCode | kSecCSStrictValidate;
    SecRequirementRef requirement = NULL;
    SecStaticCodeRef code = NULL;
    OSStatus status;

    /* The framework follows a link, and what is moved into place is the path
     * given here: a link's target could be changed after the check. */
    if (!isRealFolder(app))
    {
        snprintf(reason, reasonsize, "not a real folder");
        return 0;
    }
    status = requirementOf(maybe_reference, &requirement);
    /* Without a requirement the check below would accept any signer. */
    if (status != errSecSuccess || requirement == NULL)
    {
        snprintf(reason, reasonsize, "no requirement for this app: status %d", (int) status);
        return 0;
    }
    status = codeAtPath(app, &code);
    if (status == errSecSuccess)
    {
        status = SecStaticCodeCheckValidityWithErrors(code, flags, requirement, NULL);
        CFRelease(code);
    }
    CFRelease(requirement);
    if (status != errSecSuccess)
    {
        snprintf(reason, reasonsize, "status %d", (int) status);
        return 0;
    }
    return 1;
}

int portMacAppReplaceable(const char *app)
{
    char parent[PATH_MAX];
    size_t length = strlen(app);

    /* "<folder>/x.app/" names the same app */
    while (length > 1 && app[length - 1] == '/')
    {
        length--;
    }
    while (length > 0 && app[length - 1] != '/')
    {
        length--;
    }
    if (length == 0 || length >= sizeof(parent))
    {
        return 0;
    }
    memcpy(parent, app, length);
    parent[length] = '\0';
    /* Moving a folder to another parent rewrites its "..", so the app itself
     * must be writable too. */
    return access(parent, W_OK | X_OK) == 0 && access(app, W_OK) == 0;
}

int portMacSameDisk(const char *a, const char *b)
{
    struct stat first;
    struct stat second;

    if (stat(a, &first) != 0 || stat(b, &second) != 0)
    {
        return -1;
    }
    return first.st_dev == second.st_dev;
}

const char *portMacSystemHomeFolder(void)
{
    /* Copied at once: a later getpwuid may reuse or free what this one gave,
     * and a caller holds the home across portMacHomeFolder, which may ask. */
    static char home[PATH_MAX];
    const struct passwd *maybe_user = getpwuid(getuid());

    if (maybe_user == NULL || maybe_user->pw_dir == NULL || strlen(maybe_user->pw_dir) >= sizeof(home))
    {
        return NULL;
    }
    memcpy(home, maybe_user->pw_dir, strlen(maybe_user->pw_dir) + 1);
    return home;
}

const char *portMacHomeFolder(void)
{
    const char *home = getenv("HOME");

    return home != NULL && home[0] == '/' ? home : portMacSystemHomeFolder();
}

int portMacApplicationsFolder(int index, const char *home, char *out, size_t size)
{
    static const char folder[] = "/Applications/";
    size_t length = 0;

    if (index == 1)
    {
        if (home == NULL || home[0] != '/')
        {
            return 0;
        }
        length = strlen(home);
        while (length > 0 && home[length - 1] == '/')
        {
            length--;
        }
    }
    else if (index != 0)
    {
        return 0;
    }
    if (size < sizeof(folder) || length > size - sizeof(folder))
    {
        return 0;
    }
    if (length != 0)
    {
        memcpy(out, home, length);
    }
    memcpy(out + length, folder, sizeof(folder));
    return 1;
}

/* Where the system would reach path, written to out: the real path of the
 * longest part of it that is there, then the rest as written, without "." and
 * empty parts. 0 when that cannot be told: a relative or too long path, a link
 * to nowhere, ".." after a part that is not there, or a part that cannot be
 * read. */
static int reachedPath(const char *path, char out[PATH_MAX])
{
    char head[PATH_MAX];
    char rest[PATH_MAX] = "";
    char longer[PATH_MAX];
    char real[PATH_MAX];
    struct stat info;
    size_t length = strlen(path);

    if (path[0] != '/' || length >= sizeof(head))
    {
        return 0;
    }
    memcpy(head, path, length + 1);
    for (;;)
    {
        char *name;

        while (length > 1 && head[length - 1] == '/')
        {
            head[--length] = '\0';  /* lstat would follow a link through it */
        }
        if (realpath(head, real) != NULL)
        {
            break;
        }
        if (errno != ENOENT || lstat(head, &info) == 0 || length <= 1)
        {
            return 0;
        }
        name = strrchr(head, '/') + 1;
        if (strcmp(name, "..") == 0)
        {
            return 0;
        }
        if (strcmp(name, ".") != 0)
        {
            if ((size_t) snprintf(longer, sizeof(longer), "/%s%s", name, rest) >= sizeof(longer))
            {
                return 0;
            }
            memcpy(rest, longer, strlen(longer) + 1);
        }
        *name = '\0';
        length = (size_t) (name - head);
    }
    /* "/" already ends in the separator the rest starts with */
    return (size_t) snprintf(out, PATH_MAX, "%s%s", strcmp(real, "/") == 0 && rest[0] != '\0' ? "" : real, rest) <
           PATH_MAX;
}

static char lowered(char c)
{
    return c >= 'A' && c <= 'Z' ? (char) (c - 'A' + 'a') : c;
}

/* 1 when path is prefix or starts with it up to a separator. Letter case is
 * not told apart, as on the usual Mac disk. */
static int startsAsFolder(const char *path, const char *prefix)
{
    size_t i;

    for (i = 0; prefix[i] != '\0'; i++)
    {
        if (lowered(path[i]) != lowered(prefix[i]))
        {
            return 0;
        }
    }
    return path[i] == '\0' || path[i] == '/';
}

/* 1 when folder, as reachedPath gives it, is, or lies inside, the folder at
 * applications, or when that cannot be told. */
static int liesIn(const char *folder, const char *applications)
{
    char reached[PATH_MAX];
    char base[PATH_MAX];
    char above[PATH_MAX];
    struct stat wanted;
    struct stat there;
    const char *missing;
    size_t baseLength;
    size_t length = strlen(folder);

    if (!reachedPath(applications, reached) || startsAsFolder(folder, reached))
    {
        return 1;
    }
    /* By identity too: one folder has more spellings than one (a firmlink, as
     * "/System/Volumes/Data/..."), and realpath keeps them. What is asked is
     * the longest part of applications that is there, and then, under it, the
     * names that are not. */
    baseLength = strlen(reached);
    memcpy(base, reached, baseLength + 1);
    while (stat(baseLength != 0 ? base : "/", &wanted) != 0)
    {
        if (errno != ENOENT || baseLength == 0)
        {
            return 1;
        }
        while (baseLength > 0 && base[--baseLength] != '/')
        {
        }
        base[baseLength] = '\0';
    }
    missing = reached + baseLength;
    memcpy(above, folder, length + 1);
    for (;;)
    {
        if (stat(length != 0 ? above : "/", &there) == 0 && there.st_dev == wanted.st_dev &&
            there.st_ino == wanted.st_ino && startsAsFolder(folder + length, missing))
        {
            return 1;
        }
        if (length == 0)
        {
            return 0;
        }
        while (length > 0 && above[--length] != '/')
        {
        }
        above[length] = '\0';
    }
}

int portMacIsApplicationsFolder(const char *folder, const char *home)
{
    char reached[PATH_MAX];
    char homes[PATH_MAX];

    if (!reachedPath(folder, reached) || liesIn(reached, "/Applications"))
    {
        return 1;
    }
    if (home == NULL || home[0] != '/')
    {
        return 0;
    }
    return !portMacApplicationsFolder(1, home, homes, sizeof(homes)) || liesIn(reached, homes);
}

/* The property list in the regular file at path, for the caller to release;
 * NULL when there is none to read. */
static CFPropertyListRef propertyListAt(const char *path)
{
    const off_t limit = 1 << 16;  /* the game's own plist is under 2 KB */
    CFPropertyListRef maybeList = NULL;
    CFDataRef maybeData = NULL;
    unsigned char *bytes;
    struct stat info;
    FILE *f;

    /* Asked first: opening a pipe would wait for its writer. */
    if (stat(path, &info) != 0 || !S_ISREG(info.st_mode) || info.st_size <= 0 || info.st_size > limit)
    {
        return NULL;
    }
    f = fopen(path, "rb");
    if (f == NULL)
    {
        return NULL;
    }
    bytes = malloc((size_t) info.st_size);
    if (bytes != NULL)
    {
        maybeData = CFDataCreate(NULL, bytes, (CFIndex) fread(bytes, 1, (size_t) info.st_size, f));
        free(bytes);
    }
    fclose(f);
    if (maybeData != NULL)
    {
        maybeList = CFPropertyListCreateWithData(NULL, maybeData, kCFPropertyListImmutable, NULL, NULL);
        CFRelease(maybeData);
    }
    return maybeList;
}

/* text as a number, when it is all digits and fits; else 0. */
static long numberOf(CFStringRef text)
{
    char digits[32];
    long number = 0;
    size_t i;

    if (!CFStringGetCString(text, digits, sizeof(digits), kCFStringEncodingUTF8) ||
        strlen(digits) != (size_t) CFStringGetLength(text))
    {
        return 0;
    }
    for (i = 0; digits[i] != '\0'; i++)
    {
        const int digit = digits[i] - '0';

        if (digit < 0 || digit > 9 || number > (LONG_MAX - digit) / 10)
        {
            return 0;
        }
        number = number * 10 + digit;
    }
    return number;
}

long portMacAppBuild(const char *app)
{
    char path[PATH_MAX];
    CFPropertyListRef maybeList;
    long build = 0;

    /* A link's own build is none: what is started is the path given here. The
     * file is read as data, so nothing of the app is loaded. */
    if (!isRealFolder(app) ||
        (size_t) snprintf(path, sizeof(path), "%s/Contents/Info.plist", app) >= sizeof(path))
    {
        return 0;
    }
    maybeList = propertyListAt(path);
    if (maybeList == NULL)
    {
        return 0;
    }
    if (CFGetTypeID(maybeList) == CFDictionaryGetTypeID())
    {
        const void *maybeVersion = CFDictionaryGetValue((CFDictionaryRef) maybeList, CFSTR("CFBundleVersion"));

        if (maybeVersion != NULL && CFGetTypeID(maybeVersion) == CFStringGetTypeID())
        {
            build = numberOf((CFStringRef) maybeVersion);
        }
    }
    CFRelease(maybeList);
    return build;
}
