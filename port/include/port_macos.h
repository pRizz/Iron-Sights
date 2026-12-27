/* macOS host functions (MAC-001): what the 64-bit game needs from the system
 * that macOS spells differently from Linux. port/src/port_macos.c is compiled
 * only when CMake's APPLE is true; shared files call these from __APPLE__
 * branches. scripts/port/test_macos_host.sh tests them. */
#ifndef PORT_MACOS_H
#define PORT_MACOS_H

#include <stddef.h>
#include <stdint.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The main executable's loaded range: the span of its LC_SEGMENT_64 load
 * commands with dyld's slide applied, __PAGEZERO left out (it maps nothing
 * and starts at 0). Returns 1 and sets *lowest and *end (one past the last
 * byte), or 0, leaving both alone, when the image has no such segment. */
int portMacImageRange(uintptr_t *lowest, uintptr_t *end);

/* Sleeps until CLOCK_MONOTONIC reaches *target. Returns 0 when it has (at
 * once for a time already past) and EINTR when a signal ended the sleep
 * early: what clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, target, NULL)
 * returns on Linux, so a caller's retry loop is the same on both. */
int portMacSleepUntil(const struct timespec *target);

/* The running executable's real path (MAC-002): dyld's path for it with
 * symlinks resolved, NUL-terminated, in buffer. Returns its length, or 0,
 * leaving buffer unchanged, when it does not fit in size bytes or cannot be
 * read. macOS has no /proc/self/exe; the data root and the restart after a
 * save import start from this. */
size_t portMacExecutablePath(char *buffer, size_t size);

/* The player's folder (MAC-003, port/src/port_macos_data.c; no AppKit, so
 * the headless build has these too). A bundled game keeps its data there:
 * the bundle is signed and may be in a folder the player cannot write.
 *
 * portMacBundleResources: when exePath is <x>.app/Contents/MacOS/<name>,
 * writes <x>.app/Contents/Resources/ to out and returns its length;
 * otherwise, or when it does not fit in size bytes, returns 0 and leaves out
 * alone. It reads no file. Built for tvOS (GE_TVOS), it takes a flat
 * bundle, <x>.app/<name>, and writes <x>.app/.
 *
 * portMacPlayerFolder writes <home>/Library/Application Support/Iron Sights/
 * (on tvOS <home>/Library/Caches/Iron Sights/)
 * to out, the middle part as the system names the user's Application
 * Support folder, and returns its length; 0, leaving out alone, when it does
 * not fit, home is not absolute, or the system gives no path for that
 * folder.
 *
 * portMacMakeFolders makes path and every missing parent, mode 0755, and
 * returns 0 (also when they all exist) or the errno of the first that could
 * not be made: ENOTDIR when one is a file. */
size_t portMacBundleResources(const char *exePath, char *out, size_t size);
/* portMacSentryLibrary writes where the crash reporter's SDK is for the
 * game at exePath (MAC-005): <x>.app/Contents/Frameworks/libsentry.dylib for
 * a bundled game, <folder>/libsentry.dylib beside any other, and returns its
 * length; 0, leaving out alone, when exePath has no folder or the path does
 * not fit in size bytes. It reads no file. */
size_t portMacSentryLibrary(const char *exePath, char *out, size_t size);
size_t portMacPlayerFolder(const char *home, char *out, size_t size);
int portMacMakeFolders(const char *path);

/* Whether a game stops instead of playing with the root it found (MAC-004
 * Task 3): 1 for a bundled game (bundled) given no absolute GE_DATA_ROOT
 * (rootGiven 0) whose player's folder could not be named (named 0) or made
 * (made 0), which would otherwise keep its settings and saves inside its
 * signed bundle; 0, to play, for every other game, a bare executable and a
 * given root among them. */
int portMacRootRefused(int bundled, int rootGiven, int named, int made);

/* The first run's defaults (MAC-003 Task 2): copies the package's files from
 * resources into root, both ending in '/', by scripts/port/linux/AppRun's
 * rule: gamecontrollerdb.txt and gamecontrollerdefault.txt only when missing
 * (a player may edit them), midas_ini_help.txt and Data/shaders_base.txt
 * when missing or when their bytes differ (the package's own, so an update's
 * copy replaces the old one). Each is written under a temporary name and
 * renamed. Returns how many it copied; -1 with errno ENOENT, writing
 * nothing, when resources has none of them, and -1 with the errno of a copy
 * that failed (the files before it stay copied). A bundle's resources hold
 * them so: Contents/Resources/gamecontrollerdb.txt,
 * gamecontrollerdefault.txt, midas_ini_help.txt and Data/shaders_base.txt,
 * the layout MAC-004's packager follows. */
int portMacSeedDefaults(const char *resources, const char *root);

/* The weapon icon worker's end (MAC-003 Task 6): arranges, once, for this
 * process to exit with status 1 as soon as its parent does, through a
 * libdispatch process source on the parent's id, and exits at once when the
 * parent is already gone. What PR_SET_PDEATHSIG does for the Linux worker:
 * a game killed mid-preparation leaves no worker behind. main calls it when
 * GE_ICON_WORKER is set. */
void portMacDieWithParent(void);

/* Keeping a hidden run out of the Dock (MAC-003 Task 6, port_macos_data.c;
 * CoreFoundation only, so both trees have it). SDL_MAC_BACKGROUND_APP only
 * stops SDL from making the app a regular one; an executable in an app
 * bundle whose Info.plist lacks LSUIElement (the stand-in bundle has none,
 * a real one leaves it out because the game belongs in the Dock) is a
 * Foreground app all the same, with a Dock icon.
 *
 * portMacHintIsTrue reads a boolean hint's value as SDL does: 0 for NULL,
 * "", a value starting with '0' and "false" in any case; 1 otherwise.
 *
 * portMacStayOutOfDock sets LSUIElement to "1" in the main bundle's info
 * dictionary, the run-time way a program declares itself a UI-element app
 * (no Dock icon, never takes the keys unasked). It must run before AppKit
 * registers the app, which SDL_Init does: main calls it first thing when
 * SDL_MAC_BACKGROUND_APP is true, for the hidden automated game and for the
 * icon worker, whose environment sets it. A player's game is untouched. */
int portMacHintIsTrue(const char *maybeValue);
void portMacStayOutOfDock(void);

/* The wheel notches of one SDL wheel event (no AppKit, so both trees have
 * it). While a Shift key is held, AppKit gives a wheel turned up or down as
 * a sideways one: deltaY is 0 and deltaX holds the notch (measured on macOS
 * 27 with a line-unit scroll event), and SDL 2.32.10 passes that on as
 * wheel.x = -deltaX, wheel.y = 0. The game's Mouse Wheel Up and Down binds
 * read only up and down, so with the default Walk key (Left Shift) held the
 * wheel did nothing. portMacWheelNotches gives y as it is, and -x when y is
 * 0 and a Shift key is held: the notch the wheel made before AppKit turned
 * it. A wheel or trackpad moved sideways with Shift held reads as up or
 * down too; nothing in the game reads sideways scrolling. */
int portMacWheelNotches(int x, int y, int shiftHeld);

/* Whether the exit saves the Display Mode (MAC-003 Task 10; no AppKit, so
 * both trees have it). Upstream saves a mode changed by Option-Return or the
 * console with the next ordinary save, not at exit, and so does a Mac; only
 * the system's fullscreen (the green button, Control-Command-F), which the
 * player expects to come back to, is kept across a quit.
 * portMacFullscreenFollowed is the hook for the code that follows the
 * system's fullscreen (gfx_sdl2.cpp's, on MAC-003's strict-tier branch;
 * nothing calls it on main): it calls it just before it tells video.c of the
 * change. video.c calls portMacDisplayModeChanged on every change of the
 * mode: the change right after the hook arms the exit save, any other
 * disarms it. portMacExitSavesDisplayMode is 1 when the exit should write
 * the mode: armed, changed from what the ini holds, and never windowed over
 * a chosen exclusive. What the ini holds is what the exit save, or an
 * ordinary save, last wrote there: portMacIniDisplayModeWritten gives the
 * value an ordinary save of section writes for the mode (keys[i]
 * "fullscreen" in "[display]"), and NULL when it writes none, so that
 * video.c's portIniWriteStrs can keep its idea of the ini current. */
void portMacFullscreenFollowed(void);
void portMacDisplayModeChanged(void);
int portMacExitSavesDisplayMode(int changed, int savedIsExclusive, int nowIsWindowed);
const char *portMacIniDisplayModeWritten(const char *section, const char *const *keys,
                                         const char *const *vals, int n);

/* The in-game updater's questions of the system (UPD-006 Task 4, FORK-095,
 * port/src/port_macos_update.c; no AppKit). Only a macOS video build with
 * GE_MAC_UPDATER on compiles that file and links Security.
 *
 * portMacBundlePath: the length of "<x>.app", written to out, for an
 * executable at <x>.app/Contents/MacOS/<name>, else 0, leaving out alone, as
 * when it does not fit in size bytes. portMacBundlePathOf is its rule for the
 * executable at exePath; it reads no file.
 *
 * portMacCodeMeets: 1 when the code at app is sealed whole and meets the
 * designated requirement of the code at maybe_reference (NULL: this process);
 * else 0 and a short reason, "status N" with the Security framework's
 * number, after "no requirement for this app: " when it is the reference
 * that could not be read. app must be a real folder: a symbolic link to a
 * sound app, a path ending in '/' or "/." (which would follow one) or a
 * missing app is refused with "not a real folder". reason is written only for 0.
 *
 * portMacAppReplaceable: 1 when app's folder and app itself both take a
 * rename by this user, by their permissions. Writes nothing. A refusal the
 * system makes for another reason is only met by the rename itself.
 *
 * portMacSameDisk: 1 when the two paths are on one disk (st_dev), as a rename
 * between them needs, 0 when on two, -1 when either cannot be read; links are
 * followed. */
size_t portMacBundlePath(char *out, size_t size);
size_t portMacBundlePathOf(const char *exePath, char *out, size_t size);
int portMacCodeMeets(const char *app, const char *maybe_reference, char *reason, size_t reasonsize);
int portMacAppReplaceable(const char *app);
int portMacSameDisk(const char *a, const char *b);

/* A move's questions (UPD-007 Task 6), in the same file.
 *
 * portMacHomeFolder: the player's home as the data root finds it (main.c):
 * HOME when it is absolute, else the folder the system names, else NULL.
 *
 * portMacSystemHomeFolder: the home the system names for this user, whatever
 * HOME says, else NULL.
 *
 * portMacIsApplicationsFolder: 1 when folder is, or lies inside,
 * "/Applications" or home's "Applications" (home NULL or relative: only the
 * former), by any spelling or link, letter case aside, whether or not the two
 * folders are there yet; and 1 when that cannot be told (a relative folder, a
 * link to nowhere, a part that cannot be read). It only reads. A test build
 * refuses such a folder.
 *
 * portMacApplicationsFolder: folder INDEX of those a player keeps apps in,
 * ending in a separator, written to out: 0 "/Applications/", 1
 * "<home>/Applications/". 1 when written; 0, leaving out alone, past the last,
 * when it does not fit in size bytes, or for 1 without an absolute home. It
 * reads no file.
 *
 * portMacAppBuild: CFBundleVersion of the Info.plist of the app at app, as a
 * number; 0 when it cannot be read, is not a string of digits or does not fit
 * a long, and for a link at app. The app is not loaded as code. */
const char *portMacHomeFolder(void);
const char *portMacSystemHomeFolder(void);
int portMacIsApplicationsFolder(const char *folder, const char *home);
int portMacApplicationsFolder(int index, const char *home, char *out, size_t size);
long portMacAppBuild(const char *app);

#ifdef GE_VIDEO
/* The system pointer over the game's window (MAC-002). SDL hides it by
 * giving the window an invisible cursor image, and macOS 27 draws its arrow
 * all the same as soon as the mouse moves, in a window and in fullscreen.
 * Only the window server's hide count hides it, so a video build keeps that
 * count as well as SDL's state.
 *
 * portMacPointerShouldHide is the rule, 1 to hide: the mouse feature is on,
 * the game's window takes the keys, and the pointer is captured, or the
 * game fills the screen the pointer is on, or the pointer is over the
 * window. A fullscreen game hides it all over its screen (owner decision,
 * 2026-12-05): above the picture is the strip beside the camera housing,
 * and a free pointer nobody can see ends up pinned there. For a game in a
 * window it shows off the window (title bar, menu bar, Dock), and for
 * another app it always shows.
 *
 * portMacWindowIsFullScreen says whether nsWindow (an NSWindow, SDL's for
 * the game) is in the system's fullscreen, however it got there: SDL's own
 * flag misses the green button and Control-Command-F. 0 for NULL.
 *
 * portMacPointerOverWindow asks the window server whether nsWindow is the
 * topmost window under the pointer: 1 when it is, 0 over the Dock, another
 * app's window or the desktop, and 0 for NULL. SDL's own mouse focus
 * cannot say: macOS sends a window nothing when the pointer goes straight
 * from it onto something lying over it.
 *
 * portMacPointerSetHidden hides or shows the pointer, touching the count
 * only on a change, so it can be called every poll. Returns 1 when it
 * changed something and 0 when the pointer already was so, or when the
 * window server refused. All four on the main thread.
 *
 * portMacPointerIsHidden says what the game last had the count hold: 1
 * after a hide that took, 0 otherwise. It asks the window server nothing,
 * so a test run can log it (MAC-003 Task 7). */
int portMacPointerShouldHide(int mouseOn, int windowFocused, int captured, int fillsPointerScreen, int overWindow);
int portMacWindowIsFullScreen(void *nsWindow);
int portMacPointerOverWindow(void *nsWindow);
int portMacPointerSetHidden(int hidden);
int portMacPointerIsHidden(void);

/* The save backup's file panels (MAC-003 Task 7, port/src/port_macos_panel.c):
 * AppKit's own NSSavePanel and NSOpenPanel, sent their messages from C as
 * the pointer's are. The panel belongs to the game, so it opens over the
 * game's window, in the system's fullscreen too, and no helper process is
 * handed a path.
 *
 * portMacChooseFile runs an NSSavePanel (exporting) or an NSOpenPanel,
 * showing message, limited to .json files, starting in folder with name
 * suggested (each left out when NULL or empty), and returns when the player
 * has answered: the panel is modal, and the game's loop waits in it as it
 * does in a message box. Returns 1 with the chosen file's path in out, 0
 * when the player cancelled, and -1, opening nothing, when it is not called
 * on the main thread or portMacPanelMissing finds a message missing, and -1
 * when OK came without a file or the chosen path does not fit in size
 * bytes; the log names which, and a caller's message for -1 must be true
 * of all of them. out is written only for 1. The save panel adds .json to
 * a name without it and asks before replacing a file itself. The pointer
 * is shown for the panel (portMacPointerSetHidden) and the next poll hides
 * it again; nsWindow, the game's NSWindow or NULL, takes the keys back
 * afterwards if AppKit has not already given them to it. A panel is on the screen whatever hides the
 * game's window, so no automated run may reach this.
 *
 * portMacChooseRom (FORK-131) is the same NSOpenPanel listing every file,
 * for the ROM setup window, whose NSWindow nsWindow is: a ROM's .z64, .v64
 * or .n64 has no type the system knows. Its answers are portMacChooseFile's.
 *
 * portMacPanelResult is its rule for the answer, with no AppKit in it:
 * response is what runModal returned (1 is OK) and maybePath the chosen
 * file's path. portMacPanelResultText gives the log's words for that
 * rule's result and the same maybePath: -1 has two causes, an OK that came
 * without a file and a path too long for the buffer, and each is named.
 *
 * portMacPanelMissing counts the messages portMacChooseFile sends that this
 * process cannot answer as the C code calls them (the toggle below checks
 * its own message, so a system without it keeps its panels): the class is
 * not loaded, it has no such method, or the method's argument and return types are not
 * the ones the call was written for. No compiler checks a message sent
 * through objc_msgSend, and a wrong one ends the game; this does at run
 * time what an Objective-C compiler would have. 0 when every one is there;
 * otherwise *className and *selector (each may be NULL) name the first. It
 * sends no message itself.
 *
 * portMacSaveTransferProbeKind reads GE_SAVE_TRANSFER_PROBE's value for the
 * test run's hook in video.c: 1 for "export", 0 for "import", -1 for
 * anything else and for NULL. */
int portMacChooseFile(int exporting, const char *message, const char *folder, const char *name, void *nsWindow,
                      char *out, size_t size);
int portMacChooseRom(const char *message, const char *folder, void *nsWindow, char *out, size_t size);
int portMacPanelResult(long response, const char *maybePath, char *out, size_t size);
const char *portMacPanelResultText(int result, const char *maybePath);
int portMacPanelMissing(const char **className, const char **selector);
int portMacSaveTransferProbeKind(const char *maybeValue);

/* The system's own fullscreen (MAC-003 Task 10, port_macos_panel.c):
 * portMacWindowToggleFullScreen sends nsWindow, the game's NSWindow, the
 * message the window's green button and Control-Command-F send
 * (toggleFullScreen:), so the system, not SDL, takes the window into its
 * fullscreen or out of it, animated, a moment later. The window exercise
 * (GE_WINDOW_EXERCISE_SYSTEM=1, video.c) uses it: no script may click the
 * button. Nothing is sent, and a `ge: mac window:` line says why, off the
 * main thread, for NULL, when this system cannot answer the message as the
 * call is written, and for a window that is not shown (a hidden run's),
 * which the toggle would bring onto the screen. It returns 1 when the
 * message was sent and 0 when it was not. */
int portMacWindowToggleFullScreen(void *nsWindow);

/* portMacMessageIsThere is the panels' check of one message, for the other
 * files that send AppKit messages from C: 1 when className has selector (a
 * class method when onClass) with the type encoding types, as
 * port_macos_panel.c's table writes them. */
int portMacMessageIsThere(const char *className, const char *selector, int onClass, const char *types);

/* HDR Output on a Mac (MAC-007, FORK-082, port/src/port_macos_edr.c). The
 * game's picture goes out through its window's own OpenGL surface, a float
 * one; the system shows that surface's values above 1 as brighter than white
 * only while the layer behind the window's content view asks for it, and
 * only as far as the screen's headroom. White is the screen's own white at
 * its brightness, so
 * there are no nits to set: the headroom is how many times white the screen
 * can show now, 1 when it has none.
 *
 * portMacEdrMissing counts the messages these calls send that this system
 * lacks or types differently, and names the first; 0 on a system that has
 * them all.
 *
 * portMacEdrSetWanted switches the request on or off for the layer behind
 * nsWindow's content view, which is there once the view has its OpenGL
 * surface. portMacEdrHeadroom reads the headroom of the screen nsWindow is
 * on: current is what it shows now, which rises over a second or two after
 * the request and follows the brightness setting, and potential is the most
 * it could. Both return 1 when done and 0, changing nothing, off the main
 * thread, for NULL, on a system missing a message, and for a view without
 * its layer yet or a window on no screen (a hidden window has one all the
 * same, on the Mac this was measured on). portMacEdrSetWanted returns -1,
 * and will every time, when the layer has no such switch
 * (portMacEdrLayerHasSwitch, 1 when the class of that name takes it).
 * Switching the request off does not lower the screen's headroom while the
 * window stays open (measured: 4.00 held for 7 s); nothing above white is
 * drawn then, so nothing shows.
 *
 * portMacEdrDisplayReady is the rule for "this screen can show HDR Output":
 * the window's back buffer is a float one and the screen's potential
 * headroom is above 1. portMacEdrPeak is a headroom as the renderer uses
 * it, never below 1 (white).
 *
 * HDR Brightness (hdr_brightness, 0 to 100) is the share of the headroom
 * the whole picture takes: portMacEdrPictureScale is how many times
 * brighter than white the frame is shown, the headroom to the power of the
 * share, and portMacEdrGradePeak the room left above the picture for the
 * grade's highlights, the headroom over that scale. At 0 they are 1 and
 * the headroom, the picture from before the setting; at 100 the headroom
 * and 1. A share outside the range is held to its ends. None of these
 * asks AppKit anything: the three are in port_edr_math.c, which the tvOS
 * build compiles too (TV-006), giving them its fixed headroom. */
int portMacEdrMissing(const char **className, const char **selector);
int portMacEdrSetWanted(void *nsWindow, int wanted);
int portMacEdrLayerHasSwitch(const char *layerClassName);
int portMacEdrHeadroom(void *nsWindow, double *current, double *potential);
int portMacEdrDisplayReady(int floatBackBuffer, double potential);
double portMacEdrPeak(double current);
double portMacEdrPictureScale(double current, int percent);
double portMacEdrGradePeak(double current, int percent);
#endif

#ifdef __cplusplus
}
#endif

#endif
