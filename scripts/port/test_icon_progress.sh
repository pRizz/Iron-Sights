#!/usr/bin/env bash
# The weapon icon progress screen's model (FORK-019): port/src/port_icon_progress.c,
# what the tvOS progress screen shows while the in-process icon stage runs,
# and whether a repeated icon capture is the same picture
# (port/include/port_icon_compare.h), from scripts/port/test_icon_progress.c. ROM-free, at every width
# harness_widths.sh offers.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
work=$(mktemp -d /tmp/midas-icon-progress.XXXXXX)
trap 'rm -rf "$work"' EXIT
compiler=${CC:-cc}
# its own line, so set -e stops the run when the helper fails
widths=$(harness_widths)
for width in $widths; do
    # shellcheck disable=SC2046  # harness_flags prints separate flags
    "$compiler" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include \
        scripts/port/test_icon_progress.c port/src/port_icon_progress.c -lm -o "$work/progress$width"
    "$work/progress$width"
    echo "test_icon_progress: PASS ($width-bit)"
done
