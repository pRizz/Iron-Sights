/* Host tests of what a game process does about itself (MAC-003 Task 6),
 * kept apart from test_macos_host.c, which is near the line limit.
 * portMacDieWithParent (port/src/port_macos_data.c): the weapon icon worker
 * ends with its game, as PR_SET_PDEATHSIG makes the Linux worker do. Each of
 * those tests starts a stand-in parent, whose child runs this file again
 * with an argument naming its part, kills the parent, and aborts on a failed
 * check, killing a child left behind first so that no test leaves a process.
 * portMacHintIsTrue and portMacStayOutOfDock (the same file): a run
 * with SDL_MAC_BACKGROUND_APP marks itself a UI-element app, with no Dock
 * icon. */
#include <CoreFoundation/CoreFoundation.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "port_macos.h"

#define CHECK(cond) \
    do \
    { \
        if (!(cond)) \
        { \
            fprintf(stderr, "test_macos_host_process: FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            abort(); \
        } \
    } while (0)

#define CHILD_SLEEP_SECONDS 30
#define GONE_WITHIN_MS 1000
#define REPARENT_WITHIN_MS 2000

static void sleepMs(long ms)
{
    const struct timespec step = { ms / 1000, (ms % 1000) * 1000000L };

    nanosleep(&step, NULL);
}

/* 1 once no process has the id, within ms milliseconds; 0 when one still does. */
static int goneWithin(pid_t pid, long ms)
{
    long waited;

    for (waited = 0; waited <= ms; waited += 10)
    {
        if (kill(pid, 0) != 0 && errno == ESRCH)
        {
            return 1;
        }
        sleepMs(10);
    }
    return 0;
}

/* The child's part: says it is ready on fd once it is set to die with its
 * parent, then sleeps far longer than any test waits. */
static int childDiesWithParent(int ready)
{
    portMacDieWithParent();
    if (write(ready, "r", 1) != 1)
    {
        return 2;
    }
    sleep(CHILD_SLEEP_SECONDS);
    return 0;
}

/* The child's part when its parent is gone before it asks: it waits until
 * gate reads end of file (the parent has died) and it has a parent other
 * than parent, says so on ready, and only then asks. The parent's id comes
 * from before the fork: the parent may be dead before this runs. */
static int childAsksAfterParentIsGone(int gate, int ready, pid_t parent)
{
    char byte;
    long waited;

    while (read(gate, &byte, 1) > 0)
    {
    }
    for (waited = 0; getppid() == parent && waited < REPARENT_WITHIN_MS; waited += 10)
    {
        sleepMs(10);
    }
    if (getppid() == parent || write(ready, "r", 1) != 1)
    {
        return 2;
    }
    portMacDieWithParent();
    sleep(CHILD_SLEEP_SECONDS);
    return 0;
}

/* Starts a stand-in parent whose child runs program (this file) with part,
 * the pipes' ends and the stand-in's id, and returns the parent's id; the child's id is read from
 * childPipe. The stand-in parent holds gate's write end until it dies. */
static pid_t startParent(const char *program, const char *part, int gate[2], int ready[2], int childPipe[2])
{
    const pid_t parent = fork();

    CHECK(parent >= 0);
    if (parent == 0)
    {
        const pid_t self = getpid();
        const pid_t child = fork();
        char gateFd[16];
        char readyFd[16];
        char parentId[16];

        if (child < 0)
        {
            _exit(2);
        }
        if (child == 0)
        {
            close(gate[1]);
            snprintf(gateFd, sizeof(gateFd), "%d", gate[0]);
            snprintf(readyFd, sizeof(readyFd), "%d", ready[1]);
            snprintf(parentId, sizeof(parentId), "%d", (int) self);
            execl(program, program, part, gateFd, readyFd, parentId, (char *) NULL);
            _exit(127);
        }
        if (write(childPipe[1], &child, sizeof(child)) != (ssize_t) sizeof(child))
        {
            _exit(2);
        }
        pause();
        _exit(0);
    }
    return parent;
}

/* Runs one test: starts the stand-in parent, waits for the child to say it
 * is ready (after the parent's death when killFirst), and checks the child
 * is gone within a second of the parent. */
static void runParentTest(const char *self, const char *part, int killFirst)
{
    int gate[2];
    int ready[2];
    int childPipe[2];
    pid_t parent;
    pid_t child = -1;
    char byte = 0;
    int gone;

    CHECK(pipe(gate) == 0 && pipe(ready) == 0 && pipe(childPipe) == 0);
    parent = startParent(self, part, gate, ready, childPipe);
    close(gate[0]);
    close(gate[1]);
    close(ready[1]);
    close(childPipe[1]);
    CHECK(read(childPipe[0], &child, sizeof(child)) == (ssize_t) sizeof(child));
    if (killFirst)
    {
        kill(parent, SIGKILL);
        waitpid(parent, NULL, 0);
    }
    if (read(ready[0], &byte, 1) != 1)
    {
        kill(child, SIGKILL);
        kill(parent, SIGKILL);
        CHECK(!"the child said it was ready");
    }
    if (!killFirst)
    {
        kill(parent, SIGKILL);
        waitpid(parent, NULL, 0);
    }
    gone = goneWithin(child, GONE_WITHIN_MS);
    if (!gone)
    {
        kill(child, SIGKILL);
    }
    close(ready[0]);
    close(childPipe[0]);
    CHECK(gone);
}

static void aChildEndsWithItsParent(const char *self)
{
    puts("a child ends within a second of its parent");
    /* Arrange, act and assert: the parent is killed once the child is set */
    runParentTest(self, "--dies-with-parent", 0);
}

static void aChildWhoseParentIsGoneEndsAtOnce(const char *self)
{
    puts("a child whose parent is already gone ends at once");
    /* Arrange, act and assert: the parent is killed before the child asks */
    runParentTest(self, "--asks-after-parent", 1);
}

static void offValuesAreFalse(void)
{
    puts("unset, empty, 0 and false are off, as SDL reads a boolean hint");
    /* Act and assert */
    CHECK(portMacHintIsTrue(NULL) == 0);
    CHECK(portMacHintIsTrue("") == 0);
    CHECK(portMacHintIsTrue("0") == 0);
    CHECK(portMacHintIsTrue("false") == 0);
    CHECK(portMacHintIsTrue("FALSE") == 0);
}

static void otherValuesAreTrue(void)
{
    puts("1, true and any other value are on");
    /* Act and assert */
    CHECK(portMacHintIsTrue("1") == 1);
    CHECK(portMacHintIsTrue("true") == 1);
    CHECK(portMacHintIsTrue("yes") == 1);
}

static void stayingOutOfTheDockMarksAUiElement(void)
{
    CFTypeRef value;

    puts("staying out of the Dock marks the main bundle LSUIElement");
    /* Act */
    portMacStayOutOfDock();
    /* Assert */
    value = CFBundleGetValueForInfoDictionaryKey(CFBundleGetMainBundle(), CFSTR("LSUIElement"));
    CHECK(value != NULL && CFGetTypeID(value) == CFStringGetTypeID());
    CHECK(CFStringCompare((CFStringRef) value, CFSTR("1"), 0) == kCFCompareEqualTo);
}

int main(int argc, char **argv)
{
    if (argc == 5 && strcmp(argv[1], "--dies-with-parent") == 0)
    {
        return childDiesWithParent(atoi(argv[3]));
    }
    if (argc == 5 && strcmp(argv[1], "--asks-after-parent") == 0)
    {
        return childAsksAfterParentIsGone(atoi(argv[2]), atoi(argv[3]), (pid_t) atoi(argv[4]));
    }
    aChildEndsWithItsParent(argv[0]);
    aChildWhoseParentIsGoneEndsAtOnce(argv[0]);
    offValuesAreFalse();
    otherValuesAreTrue();
    stayingOutOfTheDockMarksAUiElement();
    return 0;
}
