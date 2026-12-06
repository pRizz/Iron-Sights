#ifndef PORT_KEY_NAMES_H
#define PORT_KEY_NAMES_H

/* Windows' names for three keys (FORK-122). On Windows SDL renames them when
 * its video starts: the Application (context menu) key from "Application" to
 * "Menu", and the two GUI keys from "Left GUI" and "Right GUI" to "Left
 * Windows" and "Right Windows" (SDL 2.30.11, measured). The game names a
 * bind after the video has started and reads the binds before, when "Menu"
 * is SDL's separate Menu key, which no PC keyboard sends, and "Left Windows"
 * is no key at all. Once the video has started the earlier names are the
 * unknown ones.
 *
 * portWindowsKeyName gives the SDL scancode of "Menu", "Application", "Left
 * Windows", "Left GUI", "Right Windows" and "Right GUI", in any case, and 0
 * for any other name and for NULL. The Windows build's video.c asks it
 * before it asks SDL, so the six read the same whenever they are read. It
 * only reads with it: names are still written as SDL gives them. No other
 * build asks it. */
int portWindowsKeyName(const char *maybeName);

#endif
