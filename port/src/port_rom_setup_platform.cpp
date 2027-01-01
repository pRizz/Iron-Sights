/* FORK-131: the ROM setup window's dealings with the system: the file picker
 * (Windows' own; zenity or kdialog on Linux, through the save transfer's
 * runner; AppKit's NSOpenPanel on a Mac, through port_macos_panel.c) and the
 * path the game's file functions take for a file the system named. See
 * port/include/port_rom_setup_platform.h. */
#include "port_rom_setup_platform.h"

#include <cstdlib>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#elif defined(__APPLE__)
#include "port_macos.h" /* portMacChooseRom */
#else
#include "../fast3d/posix_dialog.h"
#endif

namespace {

#ifdef _WIN32
std::wstring widen(const std::string &utf8)
{
    const int count = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
    if (count <= 0) return {};
    std::wstring wide(size_t(count), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, wide.data(), count);
    wide.resize(size_t(count) - 1);
    return wide;
}

/* WIDE in a code page; *MAYBELOST when a character had no place in it */
std::string narrow(const std::wstring &wide, UINT codePage, bool *maybeLost)
{
    BOOL lost = FALSE;
    const DWORD flags = codePage == CP_ACP ? WC_NO_BEST_FIT_CHARS : 0;
    const int count = WideCharToMultiByte(codePage, flags, wide.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (count <= 0) {
        if (maybeLost) *maybeLost = true;
        return {};
    }
    std::string bytes(size_t(count), '\0');
    WideCharToMultiByte(codePage, flags, wide.c_str(), -1, bytes.data(), count, nullptr, codePage == CP_ACP ? &lost : nullptr);
    bytes.resize(size_t(count) - 1);
    if (maybeLost) *maybeLost = lost != FALSE;
    return bytes;
}
#elif !defined(__APPLE__)
void pumpEvents(void) { SDL_PumpEvents(); }
#endif

} // namespace

bool rom_setup::openablePath(const std::string &utf8, std::string &out)
{
#ifdef _WIN32
    const std::wstring wide = widen(utf8);
    bool lost = false;
    out = narrow(wide, CP_ACP, &lost);
    if (!wide.empty() && !lost) return true;
    std::vector<wchar_t> shortName(32768, L'\0');
    const DWORD count = GetShortPathNameW(wide.c_str(), shortName.data(), DWORD(shortName.size()));
    if (count == 0 || count >= shortName.size()) return false;
    out = narrow(shortName.data(), CP_ACP, &lost);
    return !lost;
#else
    out = utf8;
    return !out.empty();
#endif
}

int rom_setup::chooseFile(SDL_Window *window, std::string &utf8)
{
#ifdef _WIN32
    std::vector<wchar_t> file(32768, L'\0');
    OPENFILENAMEW picker = {};
    picker.lStructSize = sizeof(picker);
    /* UPS-002: the HWND is a window property in SDL3 (no SDL_syswm.h); null when it has none */
    picker.hwndOwner = (HWND) SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
    picker.lpstrFilter = L"Nintendo 64 ROM (*.z64;*.v64;*.n64)\0*.z64;*.v64;*.n64\0All files\0*.*\0\0";
    picker.lpstrFile = file.data();
    picker.nMaxFile = DWORD(file.size());
    picker.lpstrTitle = L"Choose your GoldenEye 007 ROM";
    picker.Flags = OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_EXPLORER;
    if (GetOpenFileNameW(&picker)) {
        utf8 = narrow(file.data(), CP_UTF8, nullptr);
        return 1;
    }
    return CommDlgExtendedError() ? -1 : 0;
#elif defined(__APPLE__)
    /* UPS-002: the NSWindow is a window property in SDL3; null when the window is not Cocoa's */
    void *maybeNsWindow = SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
    char chosen[4096];
    /* no folder to start in: the panel opens where the player last chose a file */
    const int result = portMacChooseRom("Choose your GoldenEye 007 ROM", nullptr, maybeNsWindow, chosen, sizeof(chosen));
    /* A key pressed in the panel is not the window's: the Return that chose
     * the file would press Choose File... again. */
    SDL_PumpEvents();
    SDL_FlushEvents(SDL_EVENT_KEY_DOWN, SDL_EVENT_TEXT_INPUT);
    if (result > 0) utf8 = chosen;
    return result;
#else
    (void) window;
    const char *maybeHome = std::getenv("HOME");
    const std::string folder = (maybeHome && *maybeHome) ? maybeHome : "/";
    /* a folder to start in ends with a slash for zenity */
    const posix_dialog::Result run = posix_dialog::run(
        {"--file-selection", "--title=Choose your GoldenEye 007 ROM", "--filename=" + folder + "/",
            "--file-filter=Nintendo 64 ROM | *.z64 *.v64 *.n64 *.Z64 *.V64 *.N64", "--file-filter=All files | *"},
        {"--title", "Choose your GoldenEye 007 ROM", "--getopenfilename", folder,
            "*.z64 *.v64 *.n64 *.Z64 *.V64 *.N64|Nintendo 64 ROM"},
        pumpEvents);
    if (!run.started) return -1;
    utf8 = posix_dialog::chosenLine(run);
    return utf8.empty() ? 0 : 1;
#endif
}
