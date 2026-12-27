/* What the in-game updater asks macOS (UPD-006 Task 4, FORK-095): which app
 * this process runs from, whether the app that would replace it is sealed and
 * signed by the same signer, and whether the player may replace it. Plain C
 * on the Security and CoreFoundation frameworks. CMake compiles this file
 * only for a macOS video build with GE_MAC_UPDATER on.
 * scripts/port/test_macos_host.sh tests it (test_macos_update.c), and
 * scripts/port/macos/update_probe.c is where the check was first measured. */
#include "port_macos.h"

#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>
#include <stdio.h>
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
