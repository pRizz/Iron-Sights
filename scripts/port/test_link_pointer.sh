#!/usr/bin/env bash
# The system's hand pointer over a link (FORK-138) at each pointer width: the
# rule in port/src/port_link_pointer.c that says when the hand stands in for
# the menus' reticle, from scripts/port/test_link_pointer.c. No ROM, no game
# and no SDL: the pointer itself is input_pc.c's, and is seen only in a
# window.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
work=$(mktemp -d /tmp/midas-link-pointer.XXXXXX)
trap 'rm -rf "$work"' EXIT
widths=$(harness_widths)
for width in $widths; do
    read -r -a flags <<<"$(harness_flags "$width")"
    "${CC:-gcc}" "${flags[@]}" -std=gnu11 -Wall -Wextra -Werror -Iport/include \
        scripts/port/test_link_pointer.c port/src/port_link_pointer.c -o "$work/test_link_pointer"
    "$work/test_link_pointer"
    echo "test_link_pointer: PASS ($width-bit)"
done
