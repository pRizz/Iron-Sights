/* FORK-131: the ROM setup window's dealings with the system
 * (port/src/port_rom_setup_platform.cpp), for port_rom_setup.cpp. */
#ifndef PORT_ROM_SETUP_PLATFORM_H
#define PORT_ROM_SETUP_PLATFORM_H
#include <SDL3/SDL.h>
#include <string>

namespace rom_setup {

/* The path the game's fopen takes for a file SDL or the picker named in
 * UTF-8; false when there is none. On Windows the game opens files by their
 * names in the system's code page, so a name with characters outside it is
 * given by its short name, where the drive keeps one. */
bool openablePath(const std::string &utf8, std::string &out);

/* Asks for a ROM in the system's file picker, over WINDOW: 1 with the chosen
 * file's UTF-8 path, 0 when the player cancelled, -1 when no picker could be
 * opened (on a Mac, also when the panel's answer could not be used: the log
 * says which). */
int chooseFile(SDL_Window *window, std::string &utf8);

}
#endif
