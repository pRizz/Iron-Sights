/* FORK-131: the ROM setup window. When romdataInit finds no usable ROM, a
 * Windows, Linux or macOS desktop build opens a small window, before the game's own,
 * that takes a ROM dropped onto it or chosen in the system's file picker,
 * copies it into the game's Data folder and lets the boot continue. Other
 * builds, automated runs and a display that cannot show it keep the message
 * box (romdata.c).
 *
 *   port_rom_setup_logic.c  what the window says and where things are: no
 *                           SDL and no files, so it is tested without either
 *   port_rom_setup_copy.c   the copy into Data
 *   port_rom_setup_text.cpp the game's own open fonts, drawn into pixels
 *   port_rom_setup_platform.cpp  the system's file picker and file names
 *   port_rom_setup.cpp      the window and its events */
#ifndef PORT_ROM_SETUP_H
#define PORT_ROM_SETUP_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

/* ---- the window (port_rom_setup.cpp) ---------------------------------- */

enum PortRomSetupResult {
    PORT_ROM_SETUP_UNAVAILABLE = 0, /* no window could be shown: use the message box */
    PORT_ROM_SETUP_LOADED,          /* offer() loaded a ROM: carry on booting */
    PORT_ROM_SETUP_QUIT             /* the player closed the window */
};

/* Loads the ROM at PATH if it is usable; 1 when it did. */
typedef int (*PortRomSetupOffer)(const char *path);

/* Shows the window until OFFER has loaded a file the player gave or the
 * player quits. KEPT is the copy's path in DATADIR, or "" when the ROM
 * loaded but could not be copied there and plays from where it is. */
int portRomSetupRun(const char *dataDir, PortRomSetupOffer offer, char *kept, size_t keptSize);

/* ---- what the window says (port_rom_setup_logic.c) -------------------- */

enum PortRomSetupRefusal {
    PORT_ROM_REFUSAL_NONE = 0,
    PORT_ROM_REFUSAL_UNREADABLE, /* could not be opened */
    PORT_ROM_REFUSAL_FOLDER,
    PORT_ROM_REFUSAL_ARCHIVE,    /* the ROM is still inside a .zip, .7z, .rar or .gz */
    PORT_ROM_REFUSAL_WRONG_CART, /* an N64 image, but not the stock GoldenEye 007 (U) */
    PORT_ROM_REFUSAL_NOT_A_ROM
};

/* Why the loader refused a file it could open, from the file's first HAVE
 * bytes (four are enough). */
enum PortRomSetupRefusal portRomSetupClassifyHead(const unsigned char *head, size_t have);
/* "is an archive (...)": follows the file's name on the first status line. */
const char *portRomSetupRefusalWhat(enum PortRomSetupRefusal refusal);
/* What to do about it: the second status line. */
const char *portRomSetupRefusalAdvice(enum PortRomSetupRefusal refusal);

/* The file's name within PATH (either separator). */
const char *portRomSetupBaseName(const char *path);
/* TEXT, or its start and end around "..." when it is longer than MAXCHARS. */
void portRomSetupElide(char *out, size_t size, const char *text, size_t maxChars);
/* Where a copy named NAME goes in DATADIR: the name itself on ATTEMPT 0, then
 * "stem (2).ext", "stem (3).ext"... so a file already there is never
 * replaced. 0 when OUT is too small. */
int portRomSetupDestPath(char *out, size_t size, const char *dataDir, const char *name, int attempt);
/* 1 when PATH is a file directly inside DIR. */
int portRomSetupIsInside(const char *path, const char *dir);

/* ---- where things are, in the window's own 720 x 470 units ------------ */

#define PORT_ROM_SETUP_WIDTH 720
#define PORT_ROM_SETUP_HEIGHT 470

enum PortRomSetupButton {
    PORT_ROM_BUTTON_NONE = -1,
    PORT_ROM_BUTTON_CHOOSE = 0,
    PORT_ROM_BUTTON_FOLDER,
    PORT_ROM_BUTTON_QUIT,
    PORT_ROM_BUTTON_COUNT
};

struct PortRomSetupRect {
    int x, y, w, h;
};

struct PortRomSetupLayout {
    struct PortRomSetupRect drop;
    struct PortRomSetupRect buttons[PORT_ROM_BUTTON_COUNT];
};

void portRomSetupLayout(struct PortRomSetupLayout *out);
const char *portRomSetupButtonLabel(enum PortRomSetupButton button);
/* The button under a point, or PORT_ROM_BUTTON_NONE. */
enum PortRomSetupButton portRomSetupButtonAt(const struct PortRomSetupLayout *layout, int x, int y);
/* The button STEP places from FOCUS, wrapping at either end. */
enum PortRomSetupButton portRomSetupFocusStep(enum PortRomSetupButton focus, int step);

/* ---- the copy into Data (port_rom_setup_copy.c) ----------------------- */

/* Copies the file at SRC into DATADIR under its own name, never replacing a
 * file there, and writes the copy's path to KEPT. A file already in DATADIR
 * is kept where it is. 0, with the reason in ERROR, when it cannot. */
int portRomSetupKeepCopy(const char *src, const char *dataDir, char *kept, size_t keptSize, char *error,
    size_t errorSize);

/* ---- text (port_rom_setup_text.cpp) ----------------------------------- */

enum PortRomSetupFont {
    PORT_ROM_FONT_TITLE = 0, /* the open title font (small capitals for lowercase) */
    PORT_ROM_FONT_BODY
};

/* Decodes the two compiled-in open fonts; 0 when either cannot be read. */
int portRomSetupTextInit(void);
/* The width of TEXT in pixels with capitals CAPPX pixels tall. */
float portRomSetupTextWidth(enum PortRomSetupFont font, float capPx, const char *text);
/* Draws TEXT into a WIDTH x HEIGHT image of 0xAARRGGBB pixels, PITCH pixels a
 * row, starting at X with its baseline at Y. */
void portRomSetupTextDraw(unsigned int *pixels, int pitch, int width, int height, float x, float baseline,
    enum PortRomSetupFont font, float capPx, unsigned int rgb, const char *text);

#ifdef __cplusplus
}
#endif
#endif
