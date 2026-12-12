#!/usr/bin/env bash
# DualSense adaptive triggers (FORK-127): weapon classes, the settings, the
# effect bytes and the fire point's latch. ROM-free.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
test_bin=$(mktemp /tmp/midas-trigger-feel-test.XXXXXX)
trap 'rm -f "$test_bin"' EXIT
widths=$(harness_widths)
for width in $widths; do
    "${CC:-gcc}" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror \
        -fno-builtin $(harness_gc_flags) \
        -DVERSION_US -DLANG_US -DREFRESH_NTSC -D_LANGUAGE_C \
        -I. -Iinclude -Iinclude/ultra64 -Iinclude/PR -Isrc -Isrc/game -Iport/include \
        scripts/port/test_trigger_feel.c -o "$test_bin"
    "$test_bin"
    echo "test_trigger_feel: PASS (${width}-bit)"
done
