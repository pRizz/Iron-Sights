/* The update probe (UPD-005): a tiny app, never the game, that does to its
 * own bundle what the Mac's in-game updater would have to, and reports what
 * macOS answered. scripts/port/update_probe.py builds, starts and reads it;
 * scripts/port/self_update_upd_005.md is the plan.
 *
 * Its folder is ~/Library/Application Support/Iron Sights Update Probe. It
 * reads command.txt there, one command a line with its fields separated by
 * tabs, and appends a line for each to report.txt:
 *
 *   version=N pid=P self=<bundle path> verb=<verb> result=<result> ms=<ms>
 *
 * The result is ok, errno:<number>:<name>, or status:<number> (an OSStatus,
 * or open's exit status). The commands:
 *
 *   swap-bundle <staged app> <kept path>    its own bundle to the kept path,
 *                                           the staged app into its place
 *   swap-contents <staged app> <kept path>  the same for Contents alone
 *   place <staged app> <destination app>    move the staged app there
 *   verify <app> [any]   the signature, against the probe's own designated
 *                        requirement, or with "any" the seal alone
 *   start exec|open <app>  become that app's executable, or have
 *                        /usr/bin/open start it, and end
 *   dock <seconds>       show in the Dock for that long
 *
 * When a swap's second rename fails, the first is undone, which is a line
 * of its own (verb=restore) before the swap's. command.txt is removed before
 * its commands run, so a swapped-in copy does not repeat them; the lines
 * after a start are left in a new one for the copy it starts. With no
 * command.txt the probe reports verb=launched and exits. */
#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>
#include <errno.h>
#include <limits.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#ifndef PROBE_VERSION
#error "compile with -DPROBE_VERSION=1 or 2"
#endif

#define FOLDER "Library/Application Support/Iron Sights Update Probe"
#define EXECUTABLE "Contents/MacOS/UpdateProbe"
#define MAX_FIELDS 3
#define OPEN_SECONDS 30
#define MAX_DOCK_SECONDS 60

extern char **environ;
/* libobjc's, what the compiler makes of @autoreleasepool { }. */
extern void *objc_autoreleasePoolPush(void);
extern void objc_autoreleasePoolPop(void *pool);

typedef struct
{
    enum { RESULT_OK, RESULT_ERRNO, RESULT_STATUS } kind;
    int code;
} Result;

static char s_Self[PATH_MAX];
static char s_Command[PATH_MAX];
static char s_Report[PATH_MAX];

static const Result s_Ok = {RESULT_OK, 0};

static Result errnoResult(int code)
{
    return (Result){RESULT_ERRNO, code};
}

static Result statusResult(OSStatus status)
{
    return (status == errSecSuccess) ? s_Ok : (Result){RESULT_STATUS, (int) status};
}

#define NAMED(code) {code, #code}
static const char *errnoName(int code)
{
    static const struct
    {
        int code;
        const char *name;
    } names[] = {
        NAMED(EPERM),   NAMED(ENOENT), NAMED(EIO),    NAMED(ENOEXEC),      NAMED(EACCES),    NAMED(EBUSY),
        NAMED(EEXIST),  NAMED(EXDEV),  NAMED(ENOTDIR), NAMED(EISDIR),      NAMED(EINVAL),    NAMED(ENOSPC),
        NAMED(EROFS),   NAMED(ENOSYS), NAMED(ETIMEDOUT), NAMED(ENAMETOOLONG), NAMED(ENOTEMPTY),
    };
    size_t i;

    for (i = 0; i < sizeof(names) / sizeof(names[0]); i++)
    {
        if (names[i].code == code)
        {
            return names[i].name;
        }
    }
    return "unnamed";
}

/* The report is the probe's only voice: when it cannot be written there is
 * nothing to go on for. */
static void fail(const char *what)
{
    fprintf(stderr, "update probe: %s: %s\n", what, strerror(errno));
    exit(1);
}

static unsigned long long nowMs(void)
{
    return clock_gettime_nsec_np(CLOCK_UPTIME_RAW) / 1000000ULL;
}

static void report(const char *verb, Result result, unsigned long long ms)
{
    FILE *file = fopen(s_Report, "a");
    char text[64] = "ok";

    if (file == NULL)
    {
        fail(s_Report);
    }
    if (result.kind == RESULT_ERRNO)
    {
        snprintf(text, sizeof(text), "errno:%d:%s", result.code, errnoName(result.code));
    }
    else if (result.kind == RESULT_STATUS)
    {
        snprintf(text, sizeof(text), "status:%d", result.code);
    }
    if (fprintf(file, "version=%d pid=%d self=%s verb=%s result=%s ms=%llu\n", PROBE_VERSION, (int) getpid(), s_Self,
                verb, text, ms) < 0 ||
        fclose(file) != 0)
    {
        fail(s_Report);
    }
}

/* 0 when "folder/name" does not fit. */
static int joinPath(char *out, const char *folder, const char *name)
{
    int length = snprintf(out, PATH_MAX, "%s/%s", folder, name);

    return length > 0 && length < PATH_MAX;
}

static Result moveTo(const char *from, const char *to)
{
    return (rename(from, to) == 0) ? s_Ok : errnoResult(errno);
}

static Result swap(const char *own, const char *staged, const char *kept)
{
    Result result = moveTo(own, kept);

    if (result.kind != RESULT_OK)
    {
        return result;
    }
    result = moveTo(staged, own);
    if (result.kind != RESULT_OK)
    {
        report("restore", moveTo(kept, own), 0);
    }
    return result;
}

static Result swapContents(const char *stagedApp, const char *kept)
{
    char own[PATH_MAX];
    char staged[PATH_MAX];

    if (!joinPath(own, s_Self, "Contents") || !joinPath(staged, stagedApp, "Contents"))
    {
        return errnoResult(ENAMETOOLONG);
    }
    return swap(own, staged, kept);
}

static OSStatus ownRequirement(SecRequirementRef *requirement)
{
    SecCodeRef self = NULL;
    SecStaticCodeRef onDisk = NULL;
    OSStatus status = SecCodeCopySelf(kSecCSDefaultFlags, &self);

    if (status != errSecSuccess)
    {
        return status;
    }
    status = SecCodeCopyStaticCode(self, kSecCSDefaultFlags, &onDisk);
    CFRelease(self);
    if (status != errSecSuccess)
    {
        return status;
    }
    status = SecCodeCopyDesignatedRequirement(onDisk, kSecCSDefaultFlags, requirement);
    CFRelease(onDisk);
    return status;
}

static Result verify(const char *app, int anySigner)
{
    const SecCSFlags flags = kSecCSCheckAllArchitectures | kSecCSCheckNestedCode | kSecCSStrictValidate;
    SecRequirementRef maybeRequirement = NULL;
    SecStaticCodeRef code = NULL;
    CFURLRef url;
    OSStatus status = anySigner ? errSecSuccess : ownRequirement(&maybeRequirement);

    if (status != errSecSuccess)
    {
        return statusResult(status);
    }
    url = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *) app, (CFIndex) strlen(app), true);
    status = (url != NULL) ? SecStaticCodeCreateWithPath(url, kSecCSDefaultFlags, &code) : errSecParam;
    if (status == errSecSuccess)
    {
        status = SecStaticCodeCheckValidityWithErrors(code, flags, maybeRequirement, NULL);
        CFRelease(code);
    }
    if (url != NULL)
    {
        CFRelease(url);
    }
    if (maybeRequirement != NULL)
    {
        CFRelease(maybeRequirement);
    }
    return statusResult(status);
}

/* The process does not come back from an execv that works, so its line is
 * written first and taken out again when it fails. */
static Result startExec(const char *app)
{
    char executable[PATH_MAX];
    char *arguments[] = {executable, NULL};
    struct stat before;
    int code;

    if (!joinPath(executable, app, EXECUTABLE))
    {
        return errnoResult(ENAMETOOLONG);
    }
    if (stat(s_Report, &before) != 0)
    {
        if (errno != ENOENT)
        {
            fail(s_Report);
        }
        before.st_size = 0;
    }
    report("start", s_Ok, 0);
    execv(executable, arguments);
    code = errno;
    if (truncate(s_Report, before.st_size) != 0)
    {
        fail(s_Report);
    }
    return errnoResult(code);
}

/* -g, as the runner's own open: no copy takes the front from the player. */
static Result startOpen(const char *app)
{
    char *arguments[] = {"/usr/bin/open", "-g", "-n", (char *) app, NULL};
    const unsigned long long deadline = nowMs() + OPEN_SECONDS * 1000ULL;
    pid_t child;
    pid_t ended;
    int status = 0;
    int code = posix_spawn(&child, arguments[0], NULL, NULL, arguments, environ);

    if (code != 0)
    {
        return errnoResult(code);
    }
    while ((ended = waitpid(child, &status, WNOHANG)) != child)
    {
        if (ended < 0 && errno != EINTR)
        {
            return errnoResult(errno);
        }
        if (nowMs() > deadline)
        {
            return errnoResult(ETIMEDOUT);
        }
        usleep(10000);
    }
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0)
    {
        return s_Ok;
    }
    return (Result){RESULT_STATUS, WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status)};
}

/* AppKit from C, as port/src/port_macos_panel.c calls it: nothing checks a
 * message's name or types when it is compiled, so each one's encoding is
 * compared with the running system's before any is sent. */
enum DockMessage
{
    MSG_APPLICATION,
    MSG_SET_POLICY,
    MSG_FINISH_LAUNCHING,
    MSG_COUNT
};

static const struct
{
    const char *selector;
    int onClass;
    const char *types;
} s_Messages[MSG_COUNT] = {
    [MSG_APPLICATION] = {"sharedApplication", 1, "@@:"},
    [MSG_SET_POLICY] = {"setActivationPolicy:", 0, "B@:q"},
    [MSG_FINISH_LAUNCHING] = {"finishLaunching", 0, "v@:"},
};

/* The encoding without its stack offsets is the row's types. */
static int encodingIs(const char *encoding, const char *types)
{
    for (; *encoding != '\0'; encoding++)
    {
        if (*encoding >= '0' && *encoding <= '9')
        {
            continue;
        }
        if (*encoding != *types)
        {
            return 0;
        }
        types++;
    }
    return *types == '\0';
}

static int dockMessagesAreThere(void)
{
    Class owner = objc_getClass("NSApplication");
    int i;

    for (i = 0; owner != Nil && i < MSG_COUNT; i++)
    {
        SEL selector = sel_registerName(s_Messages[i].selector);
        Method method = s_Messages[i].onClass ? class_getClassMethod(owner, selector)
                                              : class_getInstanceMethod(owner, selector);
        const char *encoding = (method != NULL) ? method_getTypeEncoding(method) : NULL;

        if (encoding == NULL || !encodingIs(encoding, s_Messages[i].types))
        {
            return 0;
        }
    }
    return owner != Nil;
}

static SEL selectorOf(enum DockMessage message)
{
    return sel_registerName(s_Messages[message].selector);
}

static Result dock(const char *text)
{
    const long regularPolicy = 0; /* NSApplicationActivationPolicyRegular */
    char *end = NULL;
    long seconds = strtol(text, &end, 10);
    Result result = errnoResult(EPERM);
    void *pool;
    id application;

    if (end == text || *end != '\0' || seconds < 1 || seconds > MAX_DOCK_SECONDS)
    {
        return errnoResult(EINVAL);
    }
    if (!dockMessagesAreThere())
    {
        return errnoResult(ENOSYS);
    }
    pool = objc_autoreleasePoolPush();
    application = ((id (*)(id, SEL)) objc_msgSend)((id) objc_getClass("NSApplication"), selectorOf(MSG_APPLICATION));
    if (((BOOL (*)(id, SEL, long)) objc_msgSend)(application, selectorOf(MSG_SET_POLICY), regularPolicy))
    {
        const unsigned long long deadline = nowMs() + (unsigned long long) seconds * 1000ULL;

        ((void (*)(id, SEL)) objc_msgSend)(application, selectorOf(MSG_FINISH_LAUNCHING));
        while (nowMs() < deadline)
        {
            /* it returns at once while the loop has nothing to watch */
            CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.1, false);
            usleep(10000);
        }
        result = s_Ok;
    }
    objc_autoreleasePoolPop(pool);
    return result;
}

/* The commands after a start, for the copy it starts. */
static void leaveCommands(const char *rest)
{
    FILE *file;

    if (*rest == '\0')
    {
        return;
    }
    file = fopen(s_Command, "w");
    if (file == NULL || fputs(rest, file) < 0 || fclose(file) != 0)
    {
        fail(s_Command);
    }
}

static Result startApp(const char *how, const char *app, const char *rest)
{
    const int byExec = strcmp(how, "exec") == 0;
    Result result;

    if (!byExec && strcmp(how, "open") != 0)
    {
        return errnoResult(EINVAL);
    }
    leaveCommands(rest);
    result = byExec ? startExec(app) : startOpen(app);
    /* no copy started, so none will take its commands */
    if (result.kind != RESULT_OK && unlink(s_Command) != 0 && errno != ENOENT)
    {
        fail(s_Command);
    }
    return result;
}

/* One command; count is the verb and its fields. */
static Result perform(char *const *fields, int count, const char *rest)
{
    const char *verb = fields[0];

    if (count == 3 && strcmp(verb, "swap-bundle") == 0)
    {
        return swap(s_Self, fields[1], fields[2]);
    }
    if (count == 3 && strcmp(verb, "swap-contents") == 0)
    {
        return swapContents(fields[1], fields[2]);
    }
    if (count == 3 && strcmp(verb, "place") == 0)
    {
        return moveTo(fields[1], fields[2]);
    }
    if (count == 2 && strcmp(verb, "verify") == 0)
    {
        return verify(fields[1], 0);
    }
    if (count == 3 && strcmp(verb, "verify") == 0 && strcmp(fields[2], "any") == 0)
    {
        return verify(fields[1], 1);
    }
    if (count == 3 && strcmp(verb, "start") == 0)
    {
        return startApp(fields[1], fields[2], rest);
    }
    if (count == 2 && strcmp(verb, "dock") == 0)
    {
        return dock(fields[1]);
    }
    return errnoResult(EINVAL);
}

static void performAll(char *text)
{
    char *rest = text;
    char *line;

    while ((line = strsep(&rest, "\n")) != NULL)
    {
        char *fields[MAX_FIELDS + 1];
        const unsigned long long began = nowMs();
        Result result;
        int count = 0;
        char *field;

        if (*line == '\0')
        {
            continue;
        }
        while (count <= MAX_FIELDS && (field = strsep(&line, "\t")) != NULL)
        {
            fields[count++] = field;
        }
        result = perform(fields, count, (rest != NULL) ? rest : "");
        report(fields[0], result, nowMs() - began);
        if (strcmp(fields[0], "start") == 0)
        {
            return;
        }
    }
}

/* command.txt's text, which the caller frees, or NULL when there is none. */
static char *takeCommands(void)
{
    FILE *file = fopen(s_Command, "r");
    char *text = NULL;
    size_t size = 0;

    if (file == NULL)
    {
        if (errno != ENOENT)
        {
            fail(s_Command);
        }
        return NULL;
    }
    /* no NUL is in a text file, so this reads all of it */
    if (getdelim(&text, &size, '\0', file) < 0 && ferror(file))
    {
        fail(s_Command);
    }
    fclose(file);
    if (unlink(s_Command) != 0)
    {
        fail(s_Command);
    }
    return text;
}

static void findPaths(void)
{
    const char *maybeHome = getenv("HOME");
    char folder[PATH_MAX];
    CFURLRef url = CFBundleCopyBundleURL(CFBundleGetMainBundle());

    if (url == NULL || !CFURLGetFileSystemRepresentation(url, true, (UInt8 *) s_Self, sizeof(s_Self)))
    {
        errno = ENOENT;
        fail("its own bundle");
    }
    CFRelease(url);
    if (maybeHome == NULL || !joinPath(folder, maybeHome, FOLDER) || !joinPath(s_Command, folder, "command.txt") ||
        !joinPath(s_Report, folder, "report.txt"))
    {
        errno = ENOENT;
        fail("its folder's path");
    }
    if (mkdir(folder, 0755) != 0 && errno != EEXIST)
    {
        fail(folder);
    }
}

int main(void)
{
    char *maybeText;

    findPaths();
    maybeText = takeCommands();
    if (maybeText == NULL)
    {
        report("launched", s_Ok, 0);
        return 0;
    }
    performAll(maybeText);
    free(maybeText);
    return 0;
}
