#!/usr/bin/env bash
# HD Font (FORK-148, UPS-005 Task 3): that a damaged font file is refused or
# read safely, and that one font system alone draws a letter. ROM-free and
# without any font file; "test_port_fonts.sh ROUNDS FONT..." also damages
# copies of the named files.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
work=$(mktemp -d /tmp/midas-port-fonts.XXXXXX)
trap 'rm -rf "$work"' EXIT

# Every look at the Fonts setting's glyphs goes through the two functions that
# ask glyph_source.h first, so that a letter from the player's file is never
# grown or replaced by the other system as well.
fail() { echo "test_port_fonts: $1" >&2; exit 1; }
[[ $(cat port/fast3d/gfx_*.inl port/fast3d/gfx_pc.cpp | grep -c 'open_fonts::find(') == 1 ]] || fail "open_fonts::find is called outside ge_glyph_field"
[[ $(cat port/fast3d/gfx_*.inl port/fast3d/gfx_pc.cpp | grep -c 'enhanced_fonts::find(\|hd_glyphs::find(') == 2 ]] || fail "a glyph mask is looked up outside ge_glyph_mask"
[[ $(grep -c 'glyph_source::fonts_setting(s_GeTextGlyphs, s_GeFontGlyph)' port/fast3d/gfx_texture.inl) == 2 ]] || fail "ge_glyph_field and ge_glyph_mask must both ask glyph_source"
cat > "$work/source.cpp" <<'CPP'
#include "glyph_source.h"
using glyph_source::fonts_setting;
static_assert(fonts_setting(true, 0));             // text, no file or not this letter: what Fonts says
static_assert(!fonts_setting(true, (1u << 8) | 'A'));   // the player's letter
static_assert(!fonts_setting(true, (1u << 8) | 'A' | 0x80));   // its outline
static_assert(!fonts_setting(false, 0));           // not text
int main() {}
CPP
"${CXX:-g++}" -std=c++20 -Wall -Wextra -Werror -Iport/fast3d "$work/source.cpp" -o "$work/source"

widths=$(harness_widths)
for width in $widths; do
    "${CC:-gcc}" $(harness_flags "$width") -std=gnu11 -fms-extensions -funsigned-char -g -O1 -fsanitize=address -fno-omit-frame-pointer \
        -DGE_VIDEO -DVERSION_US -DLANG_US -DREFRESH_NTSC -D_LANGUAGE_C -DNONMATCHING -DAVOID_UB \
        $(harness_game_header_flags) -iquote port/include -iquote port/src -iquote . -idirafter . -idirafter include -idirafter include/ultra64 -idirafter include/PR -idirafter src \
        scripts/port/test_port_fonts.c -lm -o "$work/fonts$width"
    "$work/fonts$width" "$@"
    echo "test_port_fonts: PASS (${width}-bit)"
done
