#!/usr/bin/env bash
# A rumble lasts as long at every poll rate, and held fire keeps it going
# (FORK-148). Runs src/joy.c against a made-up clock. ROM-free.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
test_bin=$(mktemp /tmp/midas-rumble-length-test.XXXXXX)
trap 'rm -f "$test_bin"' EXIT
widths=$(harness_widths)
for width in $widths; do
    # shellcheck disable=SC2046
    "${CC:-gcc}" $(harness_flags "$width") -std=gnu11 -O1 $(harness_quiet_flags) \
        -fno-builtin $(harness_gc_flags) \
        -DVERSION_US -DLANG_US -DREFRESH_NTSC -D_LANGUAGE_C \
        -I. -Iinclude -Iinclude/ultra64 -Iinclude/PR -Isrc -Isrc/game -Iport/include \
        scripts/port/test_rumble_length.c -o "$test_bin"
    "$test_bin"
    echo "test_rumble_length: PASS (${width}-bit)"
done
