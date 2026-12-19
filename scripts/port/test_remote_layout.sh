#!/usr/bin/env bash
# The Siri Remote as a controller (TV-003 Task 5): port/src/port_remote.c,
# the rule that tells the remote from other controllers, its controls' names
# and the end of a bind capture on Menu, and the Apple Remote line of
# tools/gamecontrollerdefault.txt, from scripts/port/test_remote_layout.c.
# It also checks that no shipped layout binds Classic Mode (FORK-133).
# ROM-free, at every width harness_widths.sh offers.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
work=$(mktemp -d /tmp/midas-remote-layout.XXXXXX)
trap 'rm -rf "$work"' EXIT
compiler=${CC:-cc}
# its own line, so set -e stops the run when the helper fails
widths=$(harness_widths)
for width in $widths; do
    # shellcheck disable=SC2046  # harness_flags prints separate flags
    "$compiler" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -DGE_TVOS -Iport/include \
        scripts/port/test_remote_layout.c port/src/port_remote.c -o "$work/remote$width"
    "$work/remote$width" tools/gamecontrollerdefault.txt
    echo "test_remote_layout: PASS ($width-bit)"
done
