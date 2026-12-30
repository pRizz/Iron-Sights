#ifndef PORT_GLYPH_SOURCE_H
#define PORT_GLYPH_SOURCE_H
/* Which font system draws a letter (FORK-148, UPS-005 decision 1).
 *
 * Two of them hang on the same ROM glyph: upstream's HD Font, a picture made
 * from the player's own font file and named by the tag before the letter
 * (port_fonts.c), and the fork's Fonts setting, found by the address of the
 * glyph's pixels (FORK-050, FORK-052, FORK-100). The player's file wins, and
 * then the Fonts setting must not touch the letter at all: each system grows
 * the letter's rectangle in its own way. */
#include <cstdint>

namespace glyph_source {

/* Whether the Fonts setting may draw this letter: text is being drawn, and the
 * tag names no picture from the player's file (0 also when the file lacks the
 * letter, which then falls back to what Fonts says). */
constexpr bool fonts_setting(bool text, uint32_t player_glyph) { return text && player_glyph == 0; }

}  // namespace glyph_source
#endif
