#!/usr/bin/env bash
# The damaged-save guard (port/src/port_save_guard.c, FORK-148, UPS-002
# decision 3): test_save_guard.c includes the guard and runs it over files it
# writes into a temporary folder, at each width harness_widths.sh offers.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
work=$(mktemp -d /tmp/midas-save-guard.XXXXXX)
trap 'rm -rf "$work"' EXIT
widths=$(harness_widths)
for width in $widths; do
    mkdir -p "$work/$width"
    "${CC:-gcc}" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror \
        -Iport/include scripts/port/test_save_guard.c -o "$work/guard-$width"
    "$work/guard-$width" "$work/$width"
    echo "test_save_guard: PASS (${width}-bit)"
done
