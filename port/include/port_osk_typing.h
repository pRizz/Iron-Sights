#ifndef PORT_OSK_TYPING_H
#define PORT_OSK_TYPING_H

#include "port_input_prompt.h"

/* The on-screen keyboard and a real keyboard (FORK-142). */

/**
 * 1 = an on-screen keyboard that opens now starts with the real keyboard
 * typing into it: the player's last press was a key or a mouse button. A
 * controller keeps the grid, and so does a touch tap, which arrives as a
 * mouse press and whose player has no keys to type with.
 */
static inline int portOskTypesAtOpen(int lastInput, int lastPressWasTouch)
{
    return lastInput == PORT_PROMPT_INPUT_KBM && !lastPressWasTouch;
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
