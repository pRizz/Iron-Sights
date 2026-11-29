#!/usr/bin/env bash
# The ending song's wait (FORK-104): how long a script's level exit waits for
# its song, and when it does not wait at all. ROM-free.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
test_bin=$(mktemp /tmp/midas-ending-song-test.XXXXXX)
trap 'rm -f "$test_bin"' EXIT
widths=$(harness_widths)
for width in $widths; do
    "${CC:-gcc}" $(harness_flags "$width") -std=gnu11 -fms-extensions -fcommon -funsigned-char \
        -Werror=implicit-function-declaration $(harness_quiet_flags) $(harness_gc_flags) \
        -DVERSION_US -DLANG_US -DREFRESH_NTSC -D_LANGUAGE_C \
        -I. -Iinclude -Iinclude/ultra64 -Iinclude/PR -Isrc -Isrc/game -Iport/include -Iport/src \
        scripts/port/test_ending_song.c -o "$test_bin"
    "$test_bin"
    echo "test_ending_song: PASS (${width}-bit)"
done
