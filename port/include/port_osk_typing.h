#ifndef PORT_OSK_TYPING_H
#define PORT_OSK_TYPING_H

#include "port_input_prompt.h"

/* The on-screen keyboard and a real keyboard (FORK-142). */

/**
 * 1 = an on-screen keyboard that opens now starts with the real keyboard
 * typing into it: the player's last press was a key or a mouse button. A
 * controller keeps the grid, and so does a touch tap, which arrives as a
 * mouse press and whose player has no keys to type with. So does a host
 * that answers the start of typing by raising a keyboard of its own over
 * the game (a Steam Deck): there the player asks for it with the TYPE row.
 */
static inline int portOskTypesAtOpen(int lastInput, int lastPressWasTouch, int hostRaisesKeyboard)
{
    return lastInput == PORT_PROMPT_INPUT_KBM && !lastPressWasTouch && !hostRaisesKeyboard;
}

/**
 * 1 = the field takes this typed or pasted character. A login's field
 * (`ext`) takes every one. A name refuses '|' (the layout file's separator,
 * which the save refuses), '<' (the list's "more" mark) and a leading '#'
 * (a comment line to the loader); the grid cannot type them either.
 */
static inline int portOskTypedCharTaken(char c, int ext, int fieldEmpty)
{
    if (c == '\0')
    {
        return 0;
    }
    return ext || (c != '|' && c != '<' && !(c == '#' && fieldEmpty));
}

/**
 * The CAPS button's state after a tick with typing on. The button is the
 * grid's, and a player who picks cells with the mouse never touches Shift,
 * so the real keyboard sets it only when it has something to say: Shift or
 * Caps Lock moved since the last look (`realBefore`, -1 = not looked at
 * yet), or a character was typed. Then the light shows what the keys type,
 * which is how a masked field shows Caps Lock.
 */
static inline int portOskCapsFollow(int caps, int realNow, int realBefore, int typed)
{
    return (typed || (realBefore >= 0 && realNow != realBefore)) ? realNow : caps;
}

/**
 * 1 = the grave key is text now, not the console's: typing is on and the
 * console is shut. A password with a backtick or a tilde must not open the
 * console over itself, where the rest of it would be typed in plain sight.
 * An open console still closes on the key.
 */
static inline int portOskGraveIsText(int typing, int consoleOpen)
{
    return typing && !consoleOpen;
}

/**
 * 1 = this key press is a paste: V with Command on a Mac or Control
 * elsewhere, pressed and not repeating. Not with Alt held: Windows reads
 * Control+Alt as AltGr, and on some layouts that V types a mark.
 */
static inline int portOskPasteKey(int keyIsV, int repeat, int ctrl, int alt, int gui, int apple)
{
    return keyIsV && !repeat && !alt && (apple ? gui : ctrl);
}

/**
 * What a paste types: the clipboard's first line, its printable ASCII only,
 * as many characters as fit in `out` with its terminator. A copied line
 * often ends in a line break, and what follows one was not meant for a
 * one-line field. Returns the number of characters written.
 */
static inline int portOskPasteFilter(const char *clip, char *out, int outSize)
{
    int n = 0;

    if (out == 0 || outSize <= 0)
    {
        return 0;
    }
    for (; clip != 0 && *clip != '\0' && *clip != '\n' && *clip != '\r' && n < outSize - 1; clip++)
    {
        if (*clip >= 0x20 && *clip < 0x7F)
        {
            out[n++] = *clip;
        }
    }
    out[n] = '\0';
    return n;
}

#endif
