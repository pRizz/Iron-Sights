#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
test_bin=$(mktemp /tmp/midas-osk-typing-test.XXXXXX)
probe_log=$(mktemp /tmp/midas-osk-typing-probe.XXXXXX)
trap 'rm -f "$test_bin" "$probe_log"' EXIT

# The driver includes port/src/video_text.c (video.c's part since upstream 1.1.0
# broke that file up), which needs the real SDL3 headers and library at the
# width it builds (SDL3 since upstream 1.1.0, FORK-148): the build
# image has both widths (harness_sdl3_flags), and a host with only its own
# width's SDL3 has the 32-bit half skipped by name. True when SDL3/SDL.h
# compiles at WIDTH; otherwise prints the first error.
sdl_available() {
    local width=$1 cflags
    if cflags=$(harness_sdl3_flags "$width" cflags 2>"$probe_log") \
        && printf '#include <SDL3/SDL.h>\n' | "${CC:-gcc}" $(harness_flags "$width") $cflags \
            -x c -fsyntax-only - >"$probe_log" 2>&1; then
        return 0
    fi
    grep -m1 'error' "$probe_log" || head -n 1 "$probe_log"
    return 1
}

widths=$(harness_widths)
for width in $widths; do
    if harness_pending test_osk_typing "$width"; then
        echo "test_osk_typing: ${width}-bit half pending (LP64-003 task 11)"
        continue
    fi
    # Only the 32-bit half may be skipped; without SDL3 at 64 bits the compile
    # below fails as before.
    if [[ $width == 32 ]] && ! reason=$(sdl_available "$width"); then
        echo "test_osk_typing: 32-bit half skipped: no 32-bit SDL3 ($reason)"
        continue
    fi
    "${CC:-gcc}" $(harness_flags "$width") -std=gnu11 -fms-extensions -fcommon -ffreestanding -funsigned-char $(harness_quiet_flags) \
        $(harness_gc_flags) \
        -DVERSION_US -DLANG_US -DREFRESH_NTSC -D_LANGUAGE_C \
        -I. -Iinclude -Iinclude/ultra64 -Iinclude/PR -Isrc -Isrc/game -Iport/include \
        $(harness_sdl3_flags "$width" cflags) scripts/port/test_osk_typing.c port/src/port_key_names.c \
        $(harness_sdl3_flags "$width" libs) -lm -o "$test_bin"
    libdir=$(harness_sdl3_libdir "$width")
    LD_LIBRARY_PATH=${libdir:+$libdir:}${LD_LIBRARY_PATH:-} "$test_bin"
    echo "test_osk_typing: PASS (${width}-bit)"
done
