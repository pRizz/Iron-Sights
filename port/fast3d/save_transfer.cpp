/* Native dialogs and restart adapter. Codec/storage never include engine SDK headers. */
#include "save_backup.h"
#include "port_save_transfer.h"
#include "port_modal.h"
#include <SDL3/SDL.h>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <cerrno>
#include <algorithm>
#include <ctime>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#else
#include <unistd.h>
#include <fstream>
#include <string>
#include <sys/wait.h>
#include <vector>
#include "posix_dialog.h"
#ifdef __APPLE__
#include "port_macos.h" /* MAC-002: portMacExecutablePath; MAC-003: portMacChooseFile */
#include <TargetConditionals.h>
#endif
/* FORK-092: the game window's X11 id, a dialog's parent. UPS-002: SDL3 has no
 * SDL_syswm.h and its headers no longer show SDL_VIDEO_DRIVER_X11; the id is
 * a window property, a number that is 0 when the window is not X11's, so
 * neither SDL's X11 driver nor Xlib's headers are needed for it. Never on
 * macOS, where the game's window is Cocoa's. */
#if !defined(__APPLE__)
#define SAVE_TRANSFER_X11_PARENT 1
#endif
#endif

extern "C" {
const char *portRootPath(const char *name);
SDL_Window *gfx_sdl_get_window(void);
void portRequestQuit(void);
void portStateResetInput(void);
void portVideoHoldOverKey(int key);
void portOptSaveHold(int on);
void portProfileAutoSave(int flush);
}

namespace fs = std::filesystem;
static std::vector<std::string> launchArgs;
#ifdef _WIN32
static std::wstring launchCommand;
#endif
static bool restarting;

static fs::path rootPath() { return fs::path(portRootPath("")); }

#ifndef _WIN32
/* FORK-092: Linux dialogs (zenity, else kdialog) over the game. */
static void pumpEvents(void) { SDL_PumpEvents(); }

/* overGame: the game window still exists (not after shutdown). XWayland turns a
 * warped hidden cursor into a pointer lock on the game's window, so a dialog took
 * typing but never a click: a visible cursor ends the lock once pumpEvents sends
 * it, and input_pc.c hides it again on the next poll. The game window is the
 * dialog's parent where the tool honours it (zenity 3, kdialog; zenity 4
 * ignores --attach). */
static posix_dialog::Result dialog(std::vector<std::string> zenity, std::vector<std::string> kdialog, bool overGame = true)
{
    if (overGame) {
        /* UPS-002: SDL3's relative mode is a window's, not the program's */
        SDL_Window *window = gfx_sdl_get_window();
        if (window) SDL_SetWindowRelativeMouseMode(window, false);
        SDL_ShowCursor();
#ifdef SAVE_TRANSFER_X11_PARENT
        const Sint64 x11Window = window
            ? SDL_GetNumberProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0) : 0;
        if (x11Window != 0) {
            const std::string parent = std::to_string((unsigned long) x11Window);
            zenity.push_back("--attach=" + parent);
            kdialog.insert(kdialog.begin(), {"--attach", parent});
        }
#endif
    }
    return posix_dialog::run(zenity, kdialog, overGame ? pumpEvents : nullptr);
}

/* The folder of the last export, kept beside the data (not a setting, and not
 * in backups: save_backup.cpp's allowedPath). */
static fs::path folderFile() { return rootPath() / ".save-transfer-folder"; }

/* Where the pickers start: the last export's folder if it still exists, else home. */
static fs::path startFolder()
{
    std::ifstream in(folderFile());
    std::string line;
    std::error_code error;
    if (in && std::getline(in, line) && !line.empty() && fs::is_directory(fs::path(line), error)) return fs::path(line);
    const char *home = std::getenv("HOME");
    return home && *home ? fs::path(home) : fs::current_path(error);
}

/* Called after the backup is written: the throwing fs::absolute (no working
 * folder, say) reported a written backup as a failed export. A folder that
 * cannot be named is not remembered. */
static void rememberFolder(const fs::path &file)
{
    std::error_code error;
    const fs::path absolute = fs::absolute(file, error);
    if (error) return;
    std::ofstream out(folderFile(), std::ios::trunc);
    if (out) out << absolute.parent_path().string() << '\n';
}

#ifndef __APPLE__
/* FORK-092: the Linux pickers asked before replacing the name as typed; the
 * .json the game then adds names another file, which needs its own question.
 * Asked as confirmImport asks: SDL's box, else the dialog tool; only a clean
 * Replace replaces. */
static bool confirmReplace(const fs::path &file)
{
    const std::string question = file.filename().string() + " already exists.\n\nReplace it?";
    const SDL_MessageBoxButtonData buttons[] = {
        {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Cancel"}, {0, 1, "Replace"}};
    SDL_MessageBoxData box = {SDL_MESSAGEBOX_WARNING, gfx_sdl_get_window(), "Export Save", question.c_str(),
        2, buttons, nullptr};
    int choice = 0;
    if (SDL_ShowMessageBox(&box, &choice)) return choice == 1;
    std::fprintf(stderr, "ge: save transfer: SDL message box unavailable (%s); using zenity or kdialog\n", SDL_GetError());
    return posix_dialog::accepted(dialog(
        {"--question", "--title=Export Save", "--no-markup", "--ok-label=Replace", "--cancel-label=Cancel",
            "--text=" + question},
        {"--title", "Export Save", "--yes-label", "Replace", "--no-label", "Cancel", "--warningyesno", question}));
}
#endif
#endif

static void message(const char *text, bool error = false, bool afterShutdown = false)
{
    std::fprintf(stderr, "ge: save transfer: %s\n", text);
    if (SDL_ShowSimpleMessageBox(error ? SDL_MESSAGEBOX_ERROR : SDL_MESSAGEBOX_INFORMATION,
            "Iron Sights - Save transfer", text, afterShutdown ? nullptr : gfx_sdl_get_window()))
        return;
#ifndef _WIN32
    /* FORK-092: under WSLg SDL could not open its message box ("No message
     * system available"), and the player saw nothing. */
    std::fprintf(stderr, "ge: save transfer: SDL message box unavailable (%s); using zenity or kdialog\n", SDL_GetError());
    dialog({error ? "--error" : "--info", "--title=Iron Sights - Save transfer", "--no-markup", std::string("--text=") + text},
        {"--title", "Iron Sights - Save transfer", error ? "--error" : "--msgbox", text}, !afterShutdown);
#endif
}

static void restartAfterShutdown()
{
    if (!restarting) return;
    std::vector<const char *> args;
    for (const auto &arg : launchArgs) args.push_back(arg.c_str());
    args.push_back(nullptr);
#ifdef _WIN32
    STARTUPINFOW startup = {};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process = {};
    if (CreateProcessW(nullptr, launchCommand.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process)) {
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        return;
    }
#elif defined(__APPLE__) && TARGET_OS_TV
    /* TV-002: tvOS starts no process; the player reopens the app. */
#else
    execv(args[0], const_cast<char *const *>(args.data()));
#endif
    message("The backup is ready. Please reopen Iron Sights to finish importing it.", true, true);
}

int portSaveTransferStartup(int argc, char **argv)
{
    try {
        launchArgs.assign(argv, argv + argc);
#ifdef _WIN32
        launchCommand = GetCommandLineW(); // Preserve quoted ROM paths and original arguments.
#else
        char exe[4096];
#ifdef __APPLE__
        // macOS has no /proc: dyld names the executable (port_macos.c).
        auto count = static_cast<ssize_t>(portMacExecutablePath(exe, sizeof(exe) - 1));
#else
        auto count = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
#endif
        if (count <= 0) throw std::runtime_error("Cannot locate Iron Sights for restart.");
        exe[count] = 0;
        launchArgs[0] = exe;
#endif
        // Registered before video/config savers: runs after their exit handlers.
        std::atexit(restartAfterShutdown);
        savebackup::applyPending(rootPath());
        return 1;
    } catch (const std::exception &error) {
        message(error.what(), true);
        return 0;
    }
}

static std::string exportFilename()
{
    const auto now = std::time(nullptr);
    const auto *maybeLocal = std::localtime(&now);
    char filename[80];
    if (!maybeLocal || !std::strftime(filename, sizeof(filename),
            "iron-sights-saves-%Y-%m-%dT%H-%M-%S.json", maybeLocal))
        throw std::runtime_error("Could not determine the local time for the backup filename.");
    return filename;
}

#if defined(__APPLE__) && !TARGET_OS_TV
/* MAC-003: macOS's own save and open panels (port/src/port_macos_panel.c),
 * not a helper's: the panel belongs to the game, so it opens over the game's
 * window, in fullscreen too, and no path is passed to another process. It
 * starts where the Linux pickers do, adds .json to a bare name and asks
 * before replacing a file itself. SDL's state is set as SDL_ShowMessageBox
 * sets it for a box, and put back: the mouse let go and its cursor shown.
 * A name is typed into a panel, though, and SDL's application object hands
 * every key AppKit dispatches, the panel's too, to SDL's keyboard and to
 * its own text field: text events are off while the panel is up, and the
 * key events it queued are dropped, or a typed grave would open the
 * console afterwards. */
static fs::path chooseFileMac(bool exporting, const std::string &filename)
{
    /* the game's NSWindow, which takes the keys back after a panel: a window
     * property in SDL3, null when the window is not Cocoa's */
    SDL_Window *maybeWindow = gfx_sdl_get_window();
    void *maybeNsWindow = maybeWindow
        ? SDL_GetPointerProperty(SDL_GetWindowProperties(maybeWindow), SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr) : nullptr;
    /* before SDL's state is changed: nothing between the change and its
     * undoing may throw */
    const std::string folder = startFolder().string();
    /* UPS-002: SDL3's relative mode is a window's, and its cursor and event
     * switches no longer return what they replaced: each is read first */
    const bool relative = maybeWindow && SDL_GetWindowRelativeMouseMode(maybeWindow);
    if (maybeWindow) SDL_SetWindowRelativeMouseMode(maybeWindow, false);
    const bool shown = SDL_CursorVisible();
    SDL_ShowCursor();
    const bool text = SDL_EventEnabled(SDL_EVENT_TEXT_INPUT);
    SDL_SetEventEnabled(SDL_EVENT_TEXT_INPUT, false);
    char chosen[4096];
    const int result = portMacChooseFile(exporting, exporting ? "Export Save" : "Import Save",
        folder.c_str(), filename.c_str(), maybeNsWindow, chosen, sizeof(chosen));
    SDL_SetEventEnabled(SDL_EVENT_TEXT_INPUT, text);
    SDL_FlushEvents(SDL_EVENT_KEY_DOWN, SDL_EVENT_TEXT_INPUT);
    if (!shown) SDL_HideCursor();
    if (maybeWindow) SDL_SetWindowRelativeMouseMode(maybeWindow, relative);
    /* -1 is a panel that did not open or an answer the game cannot use (no
     * file, or a path too long); the log says which. */
    if (result < 0) throw std::runtime_error("The macOS file panel did not open, or returned a file the game cannot use.");
    return result > 0 ? fs::path(chosen) : fs::path();
}

#endif
static fs::path chooseFile(bool exporting)
{
    const std::string filename = exporting ? exportFilename() : "";
#ifdef _WIN32
    wchar_t path[32768] = {};
    std::copy(filename.begin(), filename.end(), path);
    OPENFILENAMEW picker = {};
    picker.lStructSize = sizeof(picker);
    /* UPS-002: the HWND is a window property in SDL3; null, as before, without a window */
    picker.hwndOwner = (HWND) SDL_GetPointerProperty(SDL_GetWindowProperties(gfx_sdl_get_window()),
        SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
    picker.lpstrFilter = L"Iron Sights save backup (*.json)\0*.json\0All files\0*.*\0\0";
    picker.lpstrFile = path;
    picker.nMaxFile = sizeof(path) / sizeof(path[0]);
    picker.lpstrDefExt = L"json";
    picker.lpstrTitle = exporting ? L"Export Save" : L"Import Save";
    picker.Flags = OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | OFN_EXPLORER
        | (exporting ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    if (exporting ? GetSaveFileNameW(&picker) : GetOpenFileNameW(&picker)) return fs::path(path);
    if (CommDlgExtendedError()) throw std::runtime_error("Windows could not open the file picker.");
    return {};
#else
#if defined(__APPLE__) && TARGET_OS_TV
    /* TV-002: tvOS has no file panels, and starts no helper for one. */
    (void) filename;
    throw std::runtime_error("Save backup files cannot be chosen on Apple TV.");
#elif defined(__APPLE__)
    return chooseFileMac(exporting, filename);
#else
    /* FORK-092: the pickers start in the last export's folder, else home, with a
     * full path: zenity 4 ignores the suggested name (4.0.1 opens the folder but
     * leaves the name empty), and the launch folder (an AppImage's mount, say)
     * is no place for a backup. */
    const fs::path folder = startFolder();
    std::vector<std::string> zenity = {"--file-selection", "--file-filter=*.json"};
    std::vector<std::string> kdialog;
    if (exporting) {
        const std::string suggested = (folder / filename).string();
        zenity.insert(zenity.end(), {"--save", "--confirm-overwrite", "--title=Export Save", "--filename=" + suggested});
        kdialog = {"--getsavefilename", suggested, "*.json"};
    } else {
        /* A file in the folder, not the folder: zenity 4 opened a folder's
         * parent with the folder selected. */
        zenity.insert(zenity.end(), {"--title=Import Save", "--filename=" + (folder / "iron-sights-saves.json").string()});
        kdialog = {"--getopenfilename", folder.string(), "*.json"};
    }
    const auto run = dialog(zenity, kdialog);
    if (!run.started) throw std::runtime_error("Install zenity or kdialog to choose save backup files.");
    const std::string line = posix_dialog::chosenLine(run);
    if (line.empty()) return {};
    if (!posix_dialog::accepted(run))
        std::fprintf(stderr, "ge: save transfer: the file picker %s %d after a choice; using it\n",
            WIFSIGNALED(run.status) ? "died of signal" : "exited",
            WIFSIGNALED(run.status) ? WTERMSIG(run.status) : WEXITSTATUS(run.status));
    fs::path chosen(line);
    /* As the Windows picker's default extension: Import lists only *.json, so a
     * backup saved as a bare name could not be found. */
    if (exporting && chosen.extension().empty()) {
        chosen += ".json";
        std::error_code error;
        /* On purpose, a name whose presence cannot be read counts as absent: the question would say a file exists that
         * may not, and an export that then cannot write there says so. */
        if (posix_dialog::addedExtensionNeedsQuestion(line, ".json", fs::exists(chosen, error)) && !confirmReplace(chosen))
            return {};
    }
    return chosen;
#endif
#endif
}

static bool confirmImport()
{
    static const char question[] =
        "Replace all local campaign saves, profiles, settings and controller mappings with this backup?\n\n"
        "Iron Sights will restart to load the imported data. Export first to keep a copy of your current saves.";
    const SDL_MessageBoxButtonData buttons[] = {
        {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Cancel"}, {0, 1, "Import and restart"}};
    SDL_MessageBoxData box = {SDL_MESSAGEBOX_WARNING, gfx_sdl_get_window(), "Import Save", question,
        2, buttons, nullptr};
    int choice = 0;
    if (SDL_ShowMessageBox(&box, &choice)) return choice == 1;
#ifndef _WIN32
    /* FORK-092: without SDL's box (WSLg) Import could never be confirmed. Only a
     * clean Yes imports; a failed or crashed dialog is Cancel. */
    std::fprintf(stderr, "ge: save transfer: SDL message box unavailable (%s); using zenity or kdialog\n", SDL_GetError());
    return posix_dialog::accepted(dialog(
        {"--question", "--title=Import Save", "--no-markup", "--ok-label=Import and restart", "--cancel-label=Cancel",
            std::string("--text=") + question},
        {"--title", "Import Save", "--yes-label", "Import and restart", "--no-label", "Cancel", "--warningyesno", question}));
#else
    return false;
#endif
}

void portSaveTransferRequest(int exporting)
{
    PortModalScope modal;
    try {
        const auto path = chooseFile(exporting != 0);
        if (!path.empty()) {
            if (exporting) {
                portOptSaveHold(0);
                portProfileAutoSave(1);
                savebackup::write(path, savebackup::encode(savebackup::collect(rootPath())));
#ifndef _WIN32
                rememberFolder(path); /* FORK-092: the pickers start there next time */
#endif
                message("Save backup exported. Import this JSON file in desktop or web Iron Sights.");
            } else {
                const auto text = savebackup::read(path);
                savebackup::decode(text);
                if (confirmImport()) {
                    savebackup::stage(rootPath(), text);
                    restarting = true;
                    portRequestQuit();
                }
            }
        }
    } catch (const std::exception &error) { message(error.what(), true); }
    portStateResetInput();
    for (int key : {SDL_SCANCODE_RETURN, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_SPACE}) portVideoHoldOverKey(key);
}
