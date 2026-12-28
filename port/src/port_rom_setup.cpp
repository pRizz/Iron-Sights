/* FORK-131: the ROM setup window: its drawing and its events; see
 * port/include/port_rom_setup.h.
 *
 * It runs from romdataInit, before the game has a window, its settings or
 * its controllers, so it starts SDL's video for itself and stops it again:
 * the game's own start (gfx_sdl2.cpp) then finds SDL as it always has. It
 * draws with SDL's software surfaces, needing no GL.
 *
 * Game controllers are deliberately not opened here. The game chooses SDL's
 * controller backends from its settings before it starts them (input_pc.c's
 * inputBackendHints), and starting them unprepared can hang under Steam's
 * overlay; a file picker cannot be worked with a pad either. Keyboard, mouse
 * and a touch screen's taps work the window.
 *
 * GE_ROMSETUP_SCRIPT runs the window without a player, for the audit
 * (scripts/port/rom_setup_audit.py): commands separated by ';', each
 * NAME or NAME=ARGUMENT:
 *   shot=FILE.bmp   save the window's picture
 *   offer=PATH      give it a file, as a drop does
 *   key=NAME        tab, backtab, left, right, enter, space or escape
 *   click=X,Y       press and release the mouse at a point (the window's
 *                   own 720 x 470 units)
 *   quit            close it
 * A script never opens the picker or the folder (it logs that it would have)
 * and quits when its commands run out, so it also runs under GE_FRAMES and
 * GE_NOMSGBOX, which otherwise leave the window out. */
#include "port_rom_setup.h"

#include <SDL3/SDL.h>
#include <sys/stat.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "port_about.h" /* portOpenFolder */
#include "port_modal.h"
#include "port_rom_setup_platform.h"

extern "C" void portConLogf(const char *fmt, ...);

namespace {

constexpr Uint32 kBackground = 0xFF14171C, kPanel = 0xFF1B2028, kBorder = 0xFF56606E;
constexpr Uint32 kText = 0xFFE6E8EB, kDim = 0xFF9AA3AE, kAccent = 0xFFE0A83A, kError = 0xFFFF8A6E;
constexpr Uint32 kButton = 0xFF262D38, kButtonHover = 0xFF343E4D;
constexpr float kCentre = PORT_ROM_SETUP_WIDTH / 2.0f;
constexpr float kTextRoom = PORT_ROM_SETUP_WIDTH - 60.0f;

enum class Act { None, Choose, Folder, Quit, Offer };

struct Ui {
    SDL_Window *window = nullptr;
    SDL_Surface *canvas = nullptr; /* 0xAARRGGBB, the window's pixels */
    float scale = 1;               /* canvas pixels a layout unit */
    PortRomSetupLayout layout{};
    PortRomSetupButton focus = PORT_ROM_BUTTON_CHOOSE; /* Enter opens the picker */
    PortRomSetupButton hover = PORT_ROM_BUTTON_NONE;
    PortRomSetupButton pressed = PORT_ROM_BUTTON_NONE;
    std::string line1 = "Iron Sights copies the file into its Data folder and starts the game.";
    std::string line2;
    bool refused = false;
    std::string dataDir;
    bool scripted = false;
    bool dirty = true;
    std::string scriptOffer; /* the path of a script's offer=, which its drop event points at */
};

/* ==== drawing ========================================================== */

int px(const Ui &ui, float units) { return int(std::lround(units * ui.scale)); }

void fill(const Ui &ui, float x, float y, float w, float h, Uint32 colour)
{
    SDL_Rect rect = {px(ui, x), px(ui, y), std::max(1, px(ui, x + w) - px(ui, x)), std::max(1, px(ui, y + h) - px(ui, y))};
    SDL_FillSurfaceRect(ui.canvas, &rect, colour);
}

void frame(const Ui &ui, const PortRomSetupRect &r, float thickness, Uint32 colour)
{
    fill(ui, float(r.x), float(r.y), float(r.w), thickness, colour);
    fill(ui, float(r.x), float(r.y + r.h) - thickness, float(r.w), thickness, colour);
    fill(ui, float(r.x), float(r.y), thickness, float(r.h), colour);
    fill(ui, float(r.x + r.w) - thickness, float(r.y), thickness, float(r.h), colour);
}

void dashedFrame(const Ui &ui, const PortRomSetupRect &r, Uint32 colour)
{
    const float dash = 9, gap = 6, thickness = 1.5f;
    for (float x = 0; x < float(r.w); x += dash + gap) {
        const float length = std::min(dash, float(r.w) - x);
        fill(ui, float(r.x) + x, float(r.y), length, thickness, colour);
        fill(ui, float(r.x) + x, float(r.y + r.h) - thickness, length, thickness, colour);
    }
    for (float y = 0; y < float(r.h); y += dash + gap) {
        const float length = std::min(dash, float(r.h) - y);
        fill(ui, float(r.x), float(r.y) + y, thickness, length, colour);
        fill(ui, float(r.x + r.w) - thickness, float(r.y) + y, thickness, length, colour);
    }
}

/* TEXT centred on CX with capitals CAP units tall, smaller when it would be
 * wider than ROOM. */
void centred(const Ui &ui, PortRomSetupFont font, float cap, Uint32 colour, float cx, float baseline, const std::string &text,
    float room = kTextRoom)
{
    if (text.empty()) return;
    float capPx = cap * ui.scale;
    float width = portRomSetupTextWidth(font, capPx, text.c_str());
    if (width > room * ui.scale && width > 0) {
        capPx *= room * ui.scale / width;
        width = room * ui.scale;
    }
    portRomSetupTextDraw(static_cast<unsigned int *>(ui.canvas->pixels), ui.canvas->pitch / 4, ui.canvas->w, ui.canvas->h,
        cx * ui.scale - width / 2, baseline * ui.scale, font, capPx, colour & 0xFFFFFF, text.c_str());
}

void drawButton(const Ui &ui, PortRomSetupButton button)
{
    const PortRomSetupRect &r = ui.layout.buttons[button];
    const bool lit = ui.hover == button || ui.pressed == button;
    fill(ui, float(r.x), float(r.y), float(r.w), float(r.h), lit ? kButtonHover : kButton);
    if (ui.focus == button) frame(ui, r, 2, kAccent);
    else frame(ui, r, 1, kBorder);
    centred(ui, PORT_ROM_FONT_BODY, 11, kText, float(r.x) + float(r.w) / 2, float(r.y) + float(r.h) / 2 + 5.5f,
        portRomSetupButtonLabel(button), float(r.w) - 20);
}

void draw(const Ui &ui)
{
    const PortRomSetupRect &drop = ui.layout.drop;
    char folder[96];

    SDL_FillSurfaceRect(ui.canvas, nullptr, kBackground);
    centred(ui, PORT_ROM_FONT_TITLE, 22, kAccent, kCentre, 56, "IRON SIGHTS");
    centred(ui, PORT_ROM_FONT_BODY, 12, kText, kCentre, 90, "Add your GoldenEye 007 ROM to play");

    fill(ui, float(drop.x), float(drop.y), float(drop.w), float(drop.h), kPanel);
    dashedFrame(ui, drop, kBorder);
    centred(ui, PORT_ROM_FONT_BODY, 15, kText, kCentre, float(drop.y) + 70, "Drop your ROM file here");
    centred(ui, PORT_ROM_FONT_BODY, 10, kDim, kCentre, float(drop.y) + 104,
        "A .z64, .v64 or .n64 file of your own GoldenEye 007 (U) cartridge");

    centred(ui, PORT_ROM_FONT_BODY, 10, ui.refused ? kError : kDim, kCentre, 292, ui.line1);
    centred(ui, PORT_ROM_FONT_BODY, 10, ui.refused ? kText : kDim, kCentre, 314, ui.line2);

    for (int i = 0; i < PORT_ROM_BUTTON_COUNT; i++) drawButton(ui, PortRomSetupButton(i));

    portRomSetupElide(folder, sizeof(folder), ui.dataDir.c_str(), 76);
    centred(ui, PORT_ROM_FONT_BODY, 9, kDim, kCentre, 424, "Data folder:");
    centred(ui, PORT_ROM_FONT_BODY, 9, kDim, kCentre, 444, folder);
}

void present(Ui &ui)
{
    draw(ui);
    ui.dirty = false;
    SDL_Surface *maybeScreen = SDL_GetWindowSurface(ui.window);
    if (maybeScreen == nullptr) return;
    if (maybeScreen->w == ui.canvas->w && maybeScreen->h == ui.canvas->h) SDL_BlitSurface(ui.canvas, nullptr, maybeScreen, nullptr);
    else SDL_BlitSurfaceScaled(ui.canvas, nullptr, maybeScreen, nullptr, SDL_SCALEMODE_NEAREST); /* as SDL2's SDL_BlitScaled */
    SDL_UpdateWindowSurface(ui.window);
}

void say(Ui &ui, const std::string &line1, const std::string &line2, bool refused)
{
    ui.line1 = line1;
    ui.line2 = line2;
    ui.refused = refused;
    ui.dirty = true;
}

/* ==== files ============================================================ */

/* The file's name as the window's fonts can show it: ASCII, and not too long */
std::string shownName(const std::string &path)
{
    char elided[48];
    std::string name = portRomSetupBaseName(path.c_str());
    for (char &c : name) {
        if (c < 0x20 || c > 0x7e) c = '?';
    }
    portRomSetupElide(elided, sizeof(elided), name.c_str(), 34);
    return elided;
}

PortRomSetupRefusal refusalOf(const std::string &path)
{
    struct stat info;
    unsigned char head[4];
    if (stat(path.c_str(), &info) == 0 && S_ISDIR(info.st_mode)) return PORT_ROM_REFUSAL_FOLDER;
    FILE *maybeFile = std::fopen(path.c_str(), "rb");
    if (maybeFile == nullptr) return PORT_ROM_REFUSAL_UNREADABLE;
    const size_t have = std::fread(head, 1, sizeof(head), maybeFile);
    std::fclose(maybeFile);
    return portRomSetupClassifyHead(head, have);
}

/* Offers the file to the loader; true when the ROM is loaded. */
bool offerFile(Ui &ui, const std::string &utf8, PortRomSetupOffer offer, std::string &loaded)
{
    const std::string name = shownName(utf8);
    std::string path;

    if (!rom_setup::openablePath(utf8, path)) {
        portConLogf("ge: rom setup: %s: its name cannot be given to the game's file functions\n", name.c_str());
        say(ui, name + " could not be opened", "Its name has characters the game cannot read: rename the file, then try again.", true);
        return false;
    }
    say(ui, "Checking " + name + "...", "", false);
    present(ui);
    if (offer(path.c_str())) {
        portConLogf("ge: rom setup: %s: loaded\n", path.c_str());
        loaded = path;
        return true;
    }
    const PortRomSetupRefusal refusal = refusalOf(path);
    portConLogf("ge: rom setup: %s: refused, it %s\n", path.c_str(), portRomSetupRefusalWhat(refusal));
    say(ui, name + " " + portRomSetupRefusalWhat(refusal), portRomSetupRefusalAdvice(refusal), true);
    return false;
}

/* ==== events =========================================================== */

Act buttonAct(PortRomSetupButton button)
{
    switch (button) {
    case PORT_ROM_BUTTON_CHOOSE: return Act::Choose;
    case PORT_ROM_BUTTON_FOLDER: return Act::Folder;
    case PORT_ROM_BUTTON_QUIT:   return Act::Quit;
    default:                     return Act::None;
    }
}

/* The button under a mouse position, which SDL gives in the window's own
 * units, not the canvas's pixels. */
PortRomSetupButton buttonUnderMouse(const Ui &ui, int x, int y)
{
    int w = 0, h = 0;
    SDL_GetWindowSize(ui.window, &w, &h);
    if (w <= 0 || h <= 0) return PORT_ROM_BUTTON_NONE;
    return portRomSetupButtonAt(&ui.layout, x * PORT_ROM_SETUP_WIDTH / w, y * PORT_ROM_SETUP_HEIGHT / h);
}

void setFocus(Ui &ui, PortRomSetupButton focus)
{
    ui.focus = focus;
    ui.dirty = true;
}

Act keyAct(Ui &ui, const SDL_KeyboardEvent &key)
{
    switch (key.key) {
    case SDLK_ESCAPE:
        return Act::Quit;
    case SDLK_RETURN:
    case SDLK_KP_ENTER:
    case SDLK_SPACE:
        return buttonAct(ui.focus);
    case SDLK_TAB:
        setFocus(ui, portRomSetupFocusStep(ui.focus, (key.mod & SDL_KMOD_SHIFT) ? -1 : 1));
        return Act::None;
    case SDLK_RIGHT:
    case SDLK_DOWN:
        setFocus(ui, portRomSetupFocusStep(ui.focus, 1));
        return Act::None;
    case SDLK_LEFT:
    case SDLK_UP:
        setFocus(ui, portRomSetupFocusStep(ui.focus, -1));
        return Act::None;
    default:
        return Act::None;
    }
}

/* What the event asks for; a dropped file's path goes to DROPPED. */
Act eventAct(Ui &ui, const SDL_Event &event, std::string &dropped)
{
    /* UPS-002: SDL3's window events are types of their own, a range, where
     * SDL2 had one type with a kind inside it */
    if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) return Act::Quit;
    if (event.type >= SDL_EVENT_WINDOW_FIRST && event.type <= SDL_EVENT_WINDOW_LAST) {
        ui.dirty = true; /* shown, uncovered or moved to another display */
        return Act::None;
    }
    switch (event.type) {
    case SDL_EVENT_QUIT:
        return Act::Quit;
    case SDL_EVENT_KEY_DOWN:
        return keyAct(ui, event.key);
    /* SDL3's mouse positions are floats; the window's are whole, as SDL2's were */
    case SDL_EVENT_MOUSE_MOTION: {
        const PortRomSetupButton over = buttonUnderMouse(ui, int(event.motion.x), int(event.motion.y));
        if (over != ui.hover) {
            ui.hover = over;
            ui.dirty = true;
        }
        return Act::None;
    }
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (event.button.button != SDL_BUTTON_LEFT) return Act::None;
        ui.pressed = buttonUnderMouse(ui, int(event.button.x), int(event.button.y));
        if (ui.pressed != PORT_ROM_BUTTON_NONE) setFocus(ui, ui.pressed);
        return Act::None;
    case SDL_EVENT_MOUSE_BUTTON_UP: {
        if (event.button.button != SDL_BUTTON_LEFT) return Act::None;
        /* a press that slid off its button before the release does nothing */
        const PortRomSetupButton released = buttonUnderMouse(ui, int(event.button.x), int(event.button.y));
        const PortRomSetupButton pressed = ui.pressed;
        ui.pressed = PORT_ROM_BUTTON_NONE;
        ui.dirty = true;
        return (released == pressed) ? buttonAct(pressed) : Act::None;
    }
    /* UPS-002: SDL3 keeps a drop's text itself; the window no longer frees it */
    case SDL_EVENT_DROP_FILE:
        dropped = event.drop.data ? event.drop.data : "";
        return dropped.empty() ? Act::None : Act::Offer;
    case SDL_EVENT_DROP_TEXT:
        return Act::None;
    default:
        return Act::None;
    }
}

/* Does what was asked. PORT_ROM_SETUP_LOADED or _QUIT ends the window; -1
 * keeps it open. */
int perform(Ui &ui, Act act, std::string path, PortRomSetupOffer offer, std::string &loaded)
{
    if (act == Act::Quit) return PORT_ROM_SETUP_QUIT;
    if (act == Act::Folder) {
        if (ui.scripted) portConLogf("ge: rom setup: script: would open %s\n", ui.dataDir.c_str());
        else portOpenFolder(ui.dataDir.c_str());
        return -1;
    }
    if (act == Act::Choose) {
        if (ui.scripted) {
            portConLogf("ge: rom setup: script: would open the file picker\n");
            return -1;
        }
        const int chosen = rom_setup::chooseFile(ui.window, path);
        ui.dirty = true;
        if (chosen < 0) {
#ifdef _WIN32
            say(ui, "Windows could not open its file picker.", "Drop the ROM file onto this window instead.", true);
#elif defined(__APPLE__)
            say(ui, "macOS could not open its file picker, or gave a file the game cannot use.",
                "Drop the ROM file onto this window instead.", true);
#else
            say(ui, "No file picker was found: install zenity or kdialog to choose a file.",
                "Or drop the ROM file onto this window.", true);
#endif
        }
        if (chosen <= 0) return -1;
        act = Act::Offer;
    }
    if (act != Act::Offer) return -1;
    return offerFile(ui, path, offer, loaded) ? PORT_ROM_SETUP_LOADED : -1;
}

/* ==== the audit's script =============================================== */

std::vector<std::string> split(const std::string &text, char separator)
{
    std::vector<std::string> parts;
    size_t start = 0;
    while (start <= text.size()) {
        const size_t end = std::min(text.find(separator, start), text.size());
        if (end > start) parts.push_back(text.substr(start, end - start));
        start = end + 1;
    }
    return parts;
}

SDL_Keycode scriptKey(const std::string &name, Uint16 &mod)
{
    mod = SDL_KMOD_NONE;
    if (name == "tab") return SDLK_TAB;
    if (name == "backtab") { mod = SDL_KMOD_LSHIFT; return SDLK_TAB; }
    if (name == "left") return SDLK_LEFT;
    if (name == "right") return SDLK_RIGHT;
    if (name == "enter") return SDLK_RETURN;
    if (name == "space") return SDLK_SPACE;
    if (name == "escape") return SDLK_ESCAPE;
    return SDLK_UNKNOWN;
}

/* One command. Files, keys and clicks are put in SDL's event queue, so the
 * window takes them as it takes a player's (drainEvents); true when the
 * command closes the window. */
bool scriptStep(Ui &ui, const std::string &command)
{
    const size_t equals = command.find('=');
    const std::string name = command.substr(0, equals);
    const std::string argument = equals == std::string::npos ? "" : command.substr(equals + 1);
    SDL_Event event;
    SDL_zero(event);

    portConLogf("ge: rom setup: script: %s\n", command.c_str());
    if (name == "quit") return true;
    if (name == "shot") {
        present(ui);
        if (!SDL_SaveBMP(ui.canvas, argument.c_str())) portConLogf("ge: rom setup: script: %s: %s\n", argument.c_str(), SDL_GetError());
    } else if (name == "offer") {
        event.type = SDL_EVENT_DROP_FILE;
        /* UPS-002: nobody frees a drop's text in SDL3, and SDL keeps only the
         * pointer of an event pushed to it: the window holds the path until
         * the event is taken, which is before the next command */
        ui.scriptOffer = argument;
        event.drop.data = ui.scriptOffer.c_str();
        event.drop.windowID = SDL_GetWindowID(ui.window);
        SDL_PushEvent(&event);
    } else if (name == "key") {
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.key = scriptKey(argument, event.key.mod);
        SDL_PushEvent(&event);
    } else if (name == "click") {
        int x = 0, y = 0, w = 0, h = 0;
        if (std::sscanf(argument.c_str(), "%d,%d", &x, &y) != 2) return false;
        SDL_GetWindowSize(ui.window, &w, &h);
        event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        event.button.button = SDL_BUTTON_LEFT;
        /* the middle of the unit, so that rounding back cannot leave it */
        event.button.x = float((x * w + w / 2) / PORT_ROM_SETUP_WIDTH);
        event.button.y = float((y * h + h / 2) / PORT_ROM_SETUP_HEIGHT);
        SDL_PushEvent(&event);
        event.type = SDL_EVENT_MOUSE_BUTTON_UP;
        SDL_PushEvent(&event);
    } else {
        portConLogf("ge: rom setup: script: unknown command %s\n", command.c_str());
    }
    return false;
}

/* ==== the window ======================================================= */

bool envOn(const char *name)
{
    const char *maybeValue = std::getenv(name);
    return maybeValue != nullptr && maybeValue[0] != '\0' && maybeValue[0] != '0';
}

/* Pixels a layout unit on the first display: Windows' scaling, where the game
 * is aware of each display's own (SDL3 is by itself, and a window's size is
 * in pixels there); 1 elsewhere. A Mac's
 * window is sized in points, and a Retina display gives its surface more
 * than a pixel a point (openWindow). */
float displayScale(void)
{
#ifdef _WIN32
    /* UPS-002: SDL_GetDisplayDPI is gone; the content scale is the figure it
     * gave over 96 (1.5 at 150%), and 0 when SDL cannot say */
    const float content = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    if (content > 0) return std::min(3.0f, std::max(1.0f, content));
#endif
    return 1.0f;
}

bool openWindow(Ui &ui)
{
    const float scale = displayScale();
    const int width = int(std::lround(PORT_ROM_SETUP_WIDTH * scale)), height = int(std::lround(PORT_ROM_SETUP_HEIGHT * scale));
    /* GE_WINDOW_HIDDEN: a task's run stays out of the owner's way, as the game's own window does */
    const SDL_WindowFlags flags = envOn("GE_WINDOW_HIDDEN") ? SDL_WINDOW_HIDDEN : 0;
    /* a Retina display's own pixels: the canvas below takes the surface's size, so the text is sharp */
#ifdef __APPLE__
    const SDL_WindowFlags retina = SDL_WINDOW_HIGH_PIXEL_DENSITY;
#else
    const SDL_WindowFlags retina = 0;
#endif
    int canvasW = width, canvasH = height;

    /* UPS-002: SDL3's SDL_CreateWindow takes no position; a new window is centred */
    ui.window = SDL_CreateWindow("Iron Sights - Add your ROM", width, height, flags | retina);
    if (ui.window == nullptr) return false;
    if (SDL_Surface *maybeScreen = SDL_GetWindowSurface(ui.window)) {
        canvasW = maybeScreen->w;
        canvasH = maybeScreen->h;
    }
    ui.canvas = SDL_CreateSurface(canvasW, canvasH, SDL_PIXELFORMAT_ARGB8888);
    if (ui.canvas == nullptr) return false;
    ui.scale = float(canvasW) / float(PORT_ROM_SETUP_WIDTH);
    portRomSetupLayout(&ui.layout);
    if (flags == 0) SDL_RaiseWindow(ui.window);
    return true;
}

void closeWindow(Ui &ui)
{
    if (ui.canvas) SDL_DestroySurface(ui.canvas);
    if (ui.window) SDL_DestroyWindow(ui.window);
    ui.canvas = nullptr;
    ui.window = nullptr;
}

/* The copy into Data, once the ROM is loaded. A ROM that cannot be copied
 * still plays, from where it is; the player is told it will be asked for
 * again. */
void keepRom(Ui &ui, const std::string &loaded, char *kept, size_t keptSize)
{
    char error[256] = "";
    if (portRomSetupKeepCopy(loaded.c_str(), ui.dataDir.c_str(), kept, keptSize, error, sizeof(error))) {
        portConLogf("ge: rom setup: kept as %s\n", kept);
        return;
    }
    if (keptSize > 0) kept[0] = '\0';
    portConLogf("ge: rom setup: could not copy the ROM into %s (%s); playing from %s\n", ui.dataDir.c_str(), error, loaded.c_str());
    if (ui.scripted) return;
    const std::string text = "Iron Sights could not copy your ROM into its Data folder (" + std::string(error)
        + ").\n\nIt will play from where the file is now, and ask for it again next time.\n\nData folder:\n" + ui.dataDir;
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING, "Iron Sights", text.c_str(), ui.window);
}

/* Every event waiting in SDL's queue; the same answer as perform. */
int drainEvents(Ui &ui, PortRomSetupOffer offer, std::string &loaded)
{
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        std::string dropped;
        /* its own statement: eventAct fills DROPPED, which perform is then given */
        const Act act = eventAct(ui, event, dropped);
        const int result = perform(ui, act, dropped, offer, loaded);
        if (result >= 0) return result;
    }
    return -1;
}

int runWindow(Ui &ui, PortRomSetupOffer offer, const std::vector<std::string> &script, std::string &loaded)
{
    size_t next = 0;
    for (;;) {
        if (ui.dirty) present(ui);
        if (ui.scripted) {
            if (next >= script.size()) {
                portConLogf("ge: rom setup: script: ended\n");
                return PORT_ROM_SETUP_QUIT;
            }
            if (scriptStep(ui, script[next++])) return PORT_ROM_SETUP_QUIT;
        } else {
            SDL_WaitEventTimeout(nullptr, 250);
        }
        const int result = drainEvents(ui, offer, loaded);
        if (result >= 0) return result;
    }
}

} // namespace

extern "C" int portRomSetupRun(const char *dataDir, PortRomSetupOffer offer, char *kept, size_t keptSize)
{
    const char *maybeScript = std::getenv("GE_ROMSETUP_SCRIPT");
    Ui ui;
    std::string loaded;

    if (keptSize > 0) kept[0] = '\0';
    /* As the message box (video.c's portShowErrorBox): never in an automated
     * run, where it would wait for ever. A script never waits. */
    if (maybeScript == nullptr && (std::getenv("GE_FRAMES") != nullptr || std::getenv("GE_NOMSGBOX") != nullptr)) {
        return PORT_ROM_SETUP_UNAVAILABLE;
    }
    /* UPS-002: SDL2 needed two hints here, the ones gfx_sdl_init set before
     * the game's own SDL_Init (SDL_HINT_VIDEO_HIGHDPI_DISABLED and
     * SDL_HINT_WINDOWS_DPI_AWARENESS), because Windows takes a process's DPI
     * awareness once, at the first start of SDL's video. SDL3 has neither: it
     * is aware of each display's scaling by itself on Windows, here as in the
     * game's start (gfx_sdl3.cpp), and gives more than a pixel a point only
     * to a window that asks for it by its flag (openWindow, on a Mac). */
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
        portConLogf("ge: rom setup: no window: %s\n", SDL_GetError());
        return PORT_ROM_SETUP_UNAVAILABLE;
    }

    int result = PORT_ROM_SETUP_UNAVAILABLE;
    const char *maybeDriver = SDL_GetCurrentVideoDriver();
    /* a display nobody sees: only a script can work the window there */
    const bool unseen = maybeDriver != nullptr && (std::strcmp(maybeDriver, "dummy") == 0 || std::strcmp(maybeDriver, "offscreen") == 0);
    ui.dataDir = dataDir;
    ui.scripted = maybeScript != nullptr;
    if (unseen && !ui.scripted) {
        portConLogf("ge: rom setup: no window: the %s video driver shows none\n", maybeDriver);
    } else if (!portRomSetupTextInit()) {
        portConLogf("ge: rom setup: no window: the open fonts could not be read\n");
    } else if (!openWindow(ui)) {
        portConLogf("ge: rom setup: no window: %s\n", SDL_GetError());
    } else {
        PortModalScope modal; /* a wait for the player is not a hung game (FORK-020) */
        portConLogf("ge: rom setup: window open\n");
        result = runWindow(ui, offer, ui.scripted ? split(maybeScript, ';') : std::vector<std::string>(), loaded);
        if (result == PORT_ROM_SETUP_LOADED) keepRom(ui, loaded, kept, keptSize);
    }
    closeWindow(ui);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    return result;
}
