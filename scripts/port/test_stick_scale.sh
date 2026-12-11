#!/usr/bin/env bash
# Look Sensitivity and ADS Sensitivity (FORK-126): the Look stick's own
# multipliers, and that the Move stick never takes them. ROM-free.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
test_bin=$(mktemp /tmp/midas-stick-scale-test.XXXXXX)
trap 'rm -f "$test_bin"' EXIT
widths=$(harness_widths)
for width in $widths; do
    "${CC:-gcc}" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror $(harness_gc_flags) \
        -Iport/include scripts/port/test_stick_scale.c -lm -o "$test_bin"
    "$test_bin"
    echo "test_stick_scale: PASS (${width}-bit)"
done
