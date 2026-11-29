#!/usr/bin/env bash
# The text renderer's extra characters (FORK-100): the infinity sign and the
# thin group space, measured and drawn. ROM-free; scripts/port/test_ads.sh runs
# it. Also checks the infinity glyph matches its generator.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
test_bin=$(mktemp /tmp/midas-text-extra-test.XXXXXX)
trap 'rm -f "$test_bin"' EXIT
python3 scripts/port/make_infinity_glyph.py --check
widths=$(harness_widths)
for width in $widths; do
    "${CC:-gcc}" $(harness_flags "$width") -std=gnu11 -fms-extensions -fcommon -funsigned-char \
        -fno-builtin -Werror=implicit-function-declaration $(harness_quiet_flags) $(harness_gc_flags) \
        -DVERSION_US -DLANG_US -DREFRESH_NTSC -D_LANGUAGE_C \
        -I. -Iinclude -Iinclude/ultra64 -Iinclude/PR -Isrc -Isrc/game -Iport/include -Iport/src \
        scripts/port/test_text_extra.c -lm -o "$test_bin"
    "$test_bin"
    echo "test_text_extra: PASS (${width}-bit)"
done
