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
 * alone. It reads no file.
 *
 * portMacPlayerFolder writes <home>/Library/Application Support/Iron Sights/
 * to out, the middle part as the system names the user's Application
 * Support folder, and returns its length; 0, leaving out alone, when it does
 * not fit or home is not absolute.
 *
 * portMacMakeFolders makes path and every missing parent, mode 0755, and
 * returns 0 (also when they all exist) or the errno of the first that could
 * not be made: ENOTDIR when one is a file. */
size_t portMacBundleResources(const char *exePath, char *out, size_t size);
size_t portMacPlayerFolder(const char *home, char *out, size_t size);
int portMacMakeFolders(const char *path);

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
 * window server refused. All four on the main thread. */
int portMacPointerShouldHide(int mouseOn, int windowFocused, int captured, int fillsPointerScreen, int overWindow);
int portMacWindowIsFullScreen(void *nsWindow);
int portMacPointerOverWindow(void *nsWindow);
int portMacPointerSetHidden(int hidden);
#endif

#ifdef __cplusplus
}
#endif

#endif
