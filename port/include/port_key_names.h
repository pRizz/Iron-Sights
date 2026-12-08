#ifndef PORT_KEY_NAMES_H
#define PORT_KEY_NAMES_H

/* The key names SDL gives differently per platform (FORK-122). The game
 * keeps a bind as the name SDL gives the key, writes it once SDL's video
 * has started and reads its binds before. SDL 2 has one table of names, and
 * a video driver renames keys in it as it starts (2.30.11 and 2.32.10, read
 * from their sources; Windows and macOS measured):
 *
 *   key (scancode)        before video         after video
 *   Application (101)     Application          Menu on Windows and Linux (X11, Wayland)
 *   Alt (226, 230)        Left Alt, Right Alt  Left Option, Right Option on a Mac
 *   GUI (227, 231)        Left GUI, Right GUI  Left Windows, Right Windows on Windows;
 *                                              Left Command, Right Command on a Mac
 *
 * No other key is renamed. So a name written on one platform was unknown,
 * or another key, at that platform's next start and on the others. "Menu"
 * is the hard one: before video, and on a Mac and in the browser always, it
 * is SDL's name for a separate key (118), which only Linux's KEY_MENU sends
 * and no PC or Mac keyboard has.
 *
 * portKeyName gives the SDL scancode of each of those names, in any case:
 * "Left Alt", "Left Option", "Right Alt", "Right Option"; "Left GUI", "Left
 * Windows", "Left Command" and the three for the right; "Application" and
 * "Menu", both the Application key. It gives 0 for any other name and for
 * NULL. Every build's video.c asks it before it asks SDL, so the names read
 * the same on every platform, whenever they are read. It only reads: names
 * are still written as SDL gives them. Nothing in the table depends on the
 * platform, so a harness on any host tests what every build compiles. */
int portKeyName(const char *maybeName);

#endif
