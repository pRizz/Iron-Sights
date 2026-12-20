/* The save backup's file panels on macOS (MAC-003 Task 7): NSSavePanel and
 * NSOpenPanel; and the system's own fullscreen toggle for the window
 * exercise (Task 10). port/include/port_macos.h has the contracts and
 * scripts/port/test_macos_host.sh (test_macos_panel.c) the tests. CMake
 * compiles this file only for a macOS video build, with -Wall -Wextra
 * -Werror.
 *
 * AppKit is called from C through objc_msgSend, as port_macos.c calls it for
 * the pointer: the build has no Objective-C compiler. Nothing then checks a
 * message's name or its types, and a wrong one is an exception that ends
 * the game, so every message sent here is a row of s_Messages with the type
 * encoding its call was written for, and portMacPanelMissing compares the
 * panels' rows with the running system before a panel is made (the toggle
 * checks its own row before it is sent). AppKit comes with
 * SDL2; the link names libobjc only. */
#include "port_macos.h"

#include <objc/message.h>
#include <objc/runtime.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>

/* NSModalResponseOK: AppKit's headers are Objective-C. */
#define MAC_MODAL_RESPONSE_OK 1L

/* libobjc's, what the compiler makes of @autoreleasepool { }. The game's
 * loop has no pool of its own (SDL makes one around each of its calls). */
extern void *objc_autoreleasePoolPush(void);
extern void objc_autoreleasePoolPop(void *pool);

enum PanelMessage
{
    MSG_SAVE_PANEL,
    MSG_OPEN_PANEL,
    MSG_STRING,
    MSG_FILE_URL,
    MSG_JSON_TYPE,
    MSG_ARRAY,
    MSG_SET_TYPES,
    MSG_SET_FOLDER,
    MSG_SET_NAME,
    MSG_SET_MESSAGE,
    MSG_SET_EXTENSION_HIDDEN,
    MSG_SET_CHOOSE_FILES,
    MSG_SET_CHOOSE_FOLDERS,
    MSG_SET_CHOOSE_MANY,
    MSG_RUN,
    MSG_CHOSEN_URL,
    MSG_URL_PATH,
    MSG_WINDOW_VISIBLE,
    MSG_WINDOW_IS_KEY,
    MSG_WINDOW_MAKE_KEY,
    MSG_PANEL_COUNT, /* the panels' messages end here: portMacPanelMissing */
    MSG_WINDOW_TOGGLE_FULL_SCREEN = MSG_PANEL_COUNT,
    MSG_COUNT
};

/* types is the method's type encoding without its stack offsets: the return
 * type, the receiver (@), the selector (:), then the arguments. B is BOOL
 * on arm64, the only Mac the game builds for. */
struct PanelMessageRow
{
    const char *className;
    const char *selector;
    int onClass;
    const char *types;
};

static const struct PanelMessageRow s_Messages[MSG_COUNT] = {
    [MSG_SAVE_PANEL] = {"NSSavePanel", "savePanel", 1, "@@:"},
    [MSG_OPEN_PANEL] = {"NSOpenPanel", "openPanel", 1, "@@:"},
    [MSG_STRING] = {"NSString", "stringWithUTF8String:", 1, "@@:r*"},
    [MSG_FILE_URL] = {"NSURL", "fileURLWithFileSystemRepresentation:isDirectory:relativeToURL:", 1, "@@:r*B@"},
    [MSG_JSON_TYPE] = {"UTType", "typeWithFilenameExtension:", 1, "@@:@"},
    [MSG_ARRAY] = {"NSArray", "arrayWithObject:", 1, "@@:@"},
    [MSG_SET_TYPES] = {"NSSavePanel", "setAllowedContentTypes:", 0, "v@:@"},
    [MSG_SET_FOLDER] = {"NSSavePanel", "setDirectoryURL:", 0, "v@:@"},
    [MSG_SET_NAME] = {"NSSavePanel", "setNameFieldStringValue:", 0, "v@:@"},
    [MSG_SET_MESSAGE] = {"NSSavePanel", "setMessage:", 0, "v@:@"},
    [MSG_SET_EXTENSION_HIDDEN] = {"NSSavePanel", "setExtensionHidden:", 0, "v@:B"},
    [MSG_SET_CHOOSE_FILES] = {"NSOpenPanel", "setCanChooseFiles:", 0, "v@:B"},
    [MSG_SET_CHOOSE_FOLDERS] = {"NSOpenPanel", "setCanChooseDirectories:", 0, "v@:B"},
    [MSG_SET_CHOOSE_MANY] = {"NSOpenPanel", "setAllowsMultipleSelection:", 0, "v@:B"},
    [MSG_RUN] = {"NSSavePanel", "runModal", 0, "q@:"},
    [MSG_CHOSEN_URL] = {"NSSavePanel", "URL", 0, "@@:"},
    [MSG_URL_PATH] = {"NSURL", "fileSystemRepresentation", 0, "r*@:"},
    [MSG_WINDOW_VISIBLE] = {"NSWindow", "isVisible", 0, "B@:"},
    [MSG_WINDOW_IS_KEY] = {"NSWindow", "isKeyWindow", 0, "B@:"},
    [MSG_WINDOW_MAKE_KEY] = {"NSWindow", "makeKeyWindow", 0, "v@:"},
    [MSG_WINDOW_TOGGLE_FULL_SCREEN] = {"NSWindow", "toggleFullScreen:", 0, "v@:@"},
};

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

static int messageIsThere(const struct PanelMessageRow *row)
{
    Class owner = objc_getClass(row->className);
    SEL selector = sel_registerName(row->selector);
    Method method;
    const char *encoding;

    if (owner == Nil)
    {
        return 0;
    }
    method = row->onClass ? class_getClassMethod(owner, selector) : class_getInstanceMethod(owner, selector);
    encoding = (method != NULL) ? method_getTypeEncoding(method) : NULL;
    return encoding != NULL && encodingIs(encoding, row->types);
}

int portMacMessageIsThere(const char *className, const char *selector, int onClass, const char *types)
{
    const struct PanelMessageRow row = {className, selector, onClass, types};

    return messageIsThere(&row);
}

int portMacPanelMissing(const char **className, const char **selector)
{
    int missing = 0;
    int i;

    /* the toggle's row is checked where it is sent, so a system without it
     * keeps its panels */
    for (i = 0; i < MSG_PANEL_COUNT; i++)
    {
        if (messageIsThere(&s_Messages[i]))
        {
            continue;
        }
        if (missing++ == 0)
        {
            if (className != NULL)
            {
                *className = s_Messages[i].className;
            }
            if (selector != NULL)
            {
                *selector = s_Messages[i].selector;
            }
        }
    }
    return missing;
}

int portMacPanelResult(long response, const char *maybePath, char *out, size_t size)
{
    size_t length = 0;

    if (response != MAC_MODAL_RESPONSE_OK)
    {
        return 0;
    }
    if (maybePath == NULL)
    {
        return -1;
    }
    /* Counted here, not with strlen: in the game's build <string.h> is the
     * game's own short header, whose strlen takes unsigned chars. */
    while (maybePath[length] != '\0')
    {
        length++;
    }
    if (length == 0 || length + 1 > size)
    {
        return -1;
    }
    memcpy(out, maybePath, length + 1);
    return 1;
}

const char *portMacPanelResultText(int result, const char *maybePath)
{
    if (result > 0)
    {
        return "a file chosen";
    }
    if (result == 0)
    {
        return "cancelled";
    }
    /* portMacPanelResult's two refusals: no path at all, or one with no room */
    if (maybePath == NULL || maybePath[0] == '\0')
    {
        return "OK without a file";
    }
    return "the chosen file's path is too long for the game";
}

int portMacSaveTransferProbeKind(const char *maybeValue)
{
    if (maybeValue == NULL)
    {
        return -1;
    }
    if (strcmp(maybeValue, "export") == 0)
    {
        return 1;
    }
    return (strcmp(maybeValue, "import") == 0) ? 0 : -1;
}

/* One sender for each shape of call in s_Messages. On arm64 objc_msgSend
 * must be called through a pointer of the method's exact type. */
static SEL selectorOf(enum PanelMessage message)
{
    return sel_registerName(s_Messages[message].selector);
}

static id classOf(enum PanelMessage message)
{
    return (id) objc_getClass(s_Messages[message].className);
}

static id getObject(id receiver, enum PanelMessage message)
{
    return ((id (*)(id, SEL)) objc_msgSend)(receiver, selectorOf(message));
}

static id objectFor(enum PanelMessage message, id value)
{
    return ((id (*)(id, SEL, id)) objc_msgSend)(classOf(message), selectorOf(message), value);
}

static void setObject(id receiver, enum PanelMessage message, id value)
{
    ((void (*)(id, SEL, id)) objc_msgSend)(receiver, selectorOf(message), value);
}

static void setFlag(id receiver, enum PanelMessage message, BOOL value)
{
    ((void (*)(id, SEL, BOOL)) objc_msgSend)(receiver, selectorOf(message), value);
}

static BOOL getFlag(id receiver, enum PanelMessage message)
{
    return ((BOOL (*)(id, SEL)) objc_msgSend)(receiver, selectorOf(message));
}

/* nil for NULL, an empty string and bytes that are not UTF-8. */
static id stringOf(const char *maybeText)
{
    if (maybeText == NULL || maybeText[0] == '\0')
    {
        return nil;
    }
    return ((id (*)(id, SEL, const char *)) objc_msgSend)(classOf(MSG_STRING), selectorOf(MSG_STRING), maybeText);
}

/* maybeExtension limits the panel to files of that kind ("json"); NULL lists
 * every file. */
static void panelSetUp(id panel, int exporting, const char *maybeExtension, const char *message, const char *folder,
                       const char *name)
{
    id text = stringOf(message);
    id suggested = stringOf(name);
    id type = (maybeExtension != NULL) ? objectFor(MSG_JSON_TYPE, stringOf(maybeExtension)) : nil;

    /* Each setter is passed over when its value could not be made: a panel
     * without its message is still a panel, and nil is not every setter's
     * to take. */
    if (type != nil)
    {
        setObject(panel, MSG_SET_TYPES, objectFor(MSG_ARRAY, type));
    }
    if (text != nil)
    {
        setObject(panel, MSG_SET_MESSAGE, text);
    }
    if (folder != NULL && folder[0] != '\0')
    {
        id url = ((id (*)(id, SEL, const char *, BOOL, id)) objc_msgSend)(
            classOf(MSG_FILE_URL), selectorOf(MSG_FILE_URL), folder, YES, nil);

        if (url != nil)
        {
            setObject(panel, MSG_SET_FOLDER, url);
        }
    }
    if (exporting)
    {
        if (suggested != nil)
        {
            setObject(panel, MSG_SET_NAME, suggested);
        }
        /* the name is shown with its .json, the part the Import panel lists by */
        setFlag(panel, MSG_SET_EXTENSION_HIDDEN, NO);
    }
    else
    {
        setFlag(panel, MSG_SET_CHOOSE_FILES, YES);
        setFlag(panel, MSG_SET_CHOOSE_FOLDERS, NO);
        setFlag(panel, MSG_SET_CHOOSE_MANY, NO);
    }
}

/* AppKit gives the keys back to the app's main window when a modal panel
 * closes, and the game's window is that. Should it not have, the pointer
 * would stay shown over the game (the poll hides it only for the window
 * that takes the keys), so the window is asked to take them. A window that
 * was never shown (a hidden run's) is left alone. */
static void windowTakeKeysBack(id maybeWindow)
{
    if (maybeWindow == nil || !getFlag(maybeWindow, MSG_WINDOW_VISIBLE) || getFlag(maybeWindow, MSG_WINDOW_IS_KEY))
    {
        return;
    }
    ((void (*)(id, SEL)) objc_msgSend)(maybeWindow, selectorOf(MSG_WINDOW_MAKE_KEY));
}

/* The panel itself, for portMacChooseFile and portMacChooseRom: kind is the
 * log's name for it. */
static int choose(const char *kind, int exporting, const char *maybeExtension, const char *message, const char *folder,
                  const char *name, void *nsWindow, char *out, size_t size)
{
    const char *maybeClass = NULL;
    const char *maybeSelector = NULL;
    void *pool;
    id panel;
    int result = -1;

    /* A panel is AppKit's and so the main thread's, which is the game's own:
     * the render thread only draws. Refused elsewhere, never handed over. */
    if (pthread_main_np() == 0)
    {
        fprintf(stderr, "ge: mac panel: %s panel not opened: not on the main thread\n", kind);
        return -1;
    }
    if (portMacPanelMissing(&maybeClass, &maybeSelector) != 0)
    {
        fprintf(stderr, "ge: mac panel: %s panel not opened: this system has no [%s %s] as the game calls it\n", kind,
                maybeClass, maybeSelector);
        return -1;
    }
    pool = objc_autoreleasePoolPush();
    panel = getObject(classOf(exporting ? MSG_SAVE_PANEL : MSG_OPEN_PANEL),
                      exporting ? MSG_SAVE_PANEL : MSG_OPEN_PANEL);
    if (panel != nil)
    {
        long response;
        id url;
        const char *maybePath;
        int wasHidden;

        panelSetUp(panel, exporting, maybeExtension, message, folder, name);
        /* The game's loop, which sets the pointer's hide count each poll,
         * waits in the panel: show the pointer now, as the window's loss of
         * the keys will (input_pc.c's watch), whichever comes first. The
         * first poll after the panel hides it again. */
        wasHidden = portMacPointerSetHidden(0);
        fprintf(stderr, "ge: mac panel: %s panel opening (pointer was %s)\n", kind, wasHidden ? "hidden" : "shown");
        fflush(stderr);
        response = ((long (*)(id, SEL)) objc_msgSend)(panel, selectorOf(MSG_RUN));
        url = (response == MAC_MODAL_RESPONSE_OK) ? getObject(panel, MSG_CHOSEN_URL) : nil;
        maybePath = (url != nil) ? ((const char *(*) (id, SEL)) objc_msgSend)(url, selectorOf(MSG_URL_PATH)) : NULL;
        result = portMacPanelResult(response, maybePath, out, size);
        windowTakeKeysBack((id) nsWindow);
        fprintf(stderr, "ge: mac panel: %s panel closed: %s\n", kind, portMacPanelResultText(result, maybePath));
        fflush(stderr);
    }
    else
    {
        fprintf(stderr, "ge: mac panel: %s panel not opened: AppKit made none\n", kind);
    }
    objc_autoreleasePoolPop(pool);
    return result;
}

int portMacChooseFile(int exporting, const char *message, const char *folder, const char *name, void *nsWindow,
                      char *out, size_t size)
{
    return choose(exporting ? "export" : "import", exporting, "json", message, folder, name, nsWindow, out, size);
}

int portMacChooseRom(const char *message, const char *folder, void *nsWindow, char *out, size_t size)
{
    /* every file: a ROM's .z64, .v64 or .n64 has no type the system knows,
     * and the window says why it refuses a file that is not one */
    return choose("rom", 0, NULL, message, folder, NULL, nsWindow, out, size);
}

int portMacWindowToggleFullScreen(void *nsWindow)
{
    id window = (id) nsWindow;

    /* AppKit's, so the main thread's; and a window that is not shown is
     * left alone, since the toggle would bring a hidden run's onto the
     * screen. Each refusal is a log line, so a test run says why nothing
     * changed. The messages are checked before the window, so a test's
     * NULL, refused as "no window", shows that they passed. */
    if (pthread_main_np() == 0)
    {
        fprintf(stderr, "ge: mac window: the system's fullscreen toggle not sent: not on the main thread\n");
        return 0;
    }
    if (!messageIsThere(&s_Messages[MSG_WINDOW_TOGGLE_FULL_SCREEN]) || !messageIsThere(&s_Messages[MSG_WINDOW_VISIBLE]))
    {
        fprintf(stderr, "ge: mac window: the system's fullscreen toggle not sent: this system has no [NSWindow "
                        "toggleFullScreen:] as the game calls it\n");
        return 0;
    }
    if (window == nil)
    {
        fprintf(stderr, "ge: mac window: the system's fullscreen toggle not sent: no window\n");
        return 0;
    }
    if (!getFlag(window, MSG_WINDOW_VISIBLE))
    {
        fprintf(stderr, "ge: mac window: the system's fullscreen toggle not sent: the window is not shown\n");
        return 0;
    }
    /* nil for the sender: the green button sends itself, and NSWindow does
     * not read it */
    setObject(window, MSG_WINDOW_TOGGLE_FULL_SCREEN, nil);
    fprintf(stderr, "ge: mac window: the system's fullscreen toggle sent\n");
    fflush(stderr);
    return 1;
}
