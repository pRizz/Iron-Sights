#!/usr/bin/env bash
# Leaving and coming back on tvOS (TV-003 Task 6): port/src/port_tvos_life.c,
# when the game waits in the background, when play opens the watch and where
# the remote's Menu reaches the Home screen, from scripts/port/test_tvos_life.c.
# The file compiles to nothing outside tvOS, so GE_TVOS is defined here.
# ROM-free, at every width harness_widths.sh offers.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
work=$(mktemp -d /tmp/midas-tvos-life.XXXXXX)
trap 'rm -rf "$work"' EXIT
compiler=${CC:-cc}
# its own line, so set -e stops the run when the helper fails
widths=$(harness_widths)
for width in $widths; do
    # shellcheck disable=SC2046  # harness_flags prints separate flags
    "$compiler" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include -DGE_TVOS=1 \
        scripts/port/test_tvos_life.c port/src/port_tvos_life.c -o "$work/life$width"
    "$work/life$width"
    echo "test_tvos_life: PASS ($width-bit)"
done
