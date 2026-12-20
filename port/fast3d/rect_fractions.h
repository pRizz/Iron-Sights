#ifndef PORT_RECT_FRACTIONS_H
#define PORT_RECT_FRACTIONS_H
/* The sub-quarter corner fractions of one rectangle (G_NOOP tag 0x59,
 * bondwalk2.c portRectPreciseTag: ulx, uly, lrx, lry in 1/64 of a U10.2 unit).
 * They are the tagged rect's alone. A rect can become precise with no tag (an
 * Enhanced mask wider than its glyph's cell, FORK-052), and it then drew with
 * the fractions of whatever scaled glyph came before it: after the Files
 * screen, about a pixel low and right at 2160 lines. */

namespace rect_fractions {

/* Starts a rect: true when fractions were sent for it. Otherwise the last
 * rect's are cleared, so that nothing drawn later is moved by them. */
inline bool take(float fractions[4], bool &pending) {
    const bool tagged = pending;
    pending = false;
    if (!tagged) {
        fractions[0] = fractions[1] = fractions[2] = fractions[3] = 0.0f;
    }
    return tagged;
}

}  // namespace rect_fractions

#endif
