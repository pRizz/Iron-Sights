#!/usr/bin/env bash
# Rumble Lab (FORK-129): the lab core's live Reload Feel figures and its
# timeline of sound, click and pulses. ROM-free; built as a lab build.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
test_bin=$(mktemp /tmp/midas-rumble-lab-test.XXXXXX)
trap 'rm -f "$test_bin"' EXIT
widths=$(harness_widths)
for width in $widths; do
    "${CC:-gcc}" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror \
        -fno-builtin $(harness_gc_flags) -DGE_RUMBLE_LAB=1 \
        -DVERSION_US -DLANG_US -DREFRESH_NTSC -D_LANGUAGE_C \
        -I. -Iinclude -Iinclude/ultra64 -Iinclude/PR -Isrc -Isrc/game -Iport/include \
        scripts/port/test_rumble_lab.c -o "$test_bin"
    "$test_bin"
    echo "test_rumble_lab: PASS (${width}-bit)"
done
