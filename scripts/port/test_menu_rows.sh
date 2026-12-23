#!/usr/bin/env bash
# Menu rows pick the nearest row (FORK-140) at each pointer width: the rule in
# port/src/port_menu_rows.c that says which row of the Options screen or of a
# settings page the cursor is on, from scripts/port/test_menu_rows.c. No ROM
# and no game.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
work=$(mktemp -d /tmp/midas-menu-rows.XXXXXX)
trap 'rm -rf "$work"' EXIT
widths=$(harness_widths)
for width in $widths; do
    read -r -a flags <<<"$(harness_flags "$width")"
    "${CC:-gcc}" "${flags[@]}" -std=gnu11 -Wall -Wextra -Werror -Iport/include \
        scripts/port/test_menu_rows.c port/src/port_menu_rows.c -o "$work/test_menu_rows"
    "$work/test_menu_rows"
    echo "test_menu_rows: PASS ($width-bit)"
done
