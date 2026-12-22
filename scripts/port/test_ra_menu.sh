#!/usr/bin/env bash
# RetroAchievements menus (FORK-136, RA-004) at each pointer width: the pure
# pieces, from scripts/port/test_ra_menu.c. port_ra_pages.c lays the account
# page and the achievement list out in lines for the Options folder and the
# watch, and has the extended keyboard's keys (every printable ASCII
# character within reach) and the masked field; port_ra_toast.c has the
# Achievement Pop-ups and Challenge Marks settings; port_ra_badge_rules.c
# and port_ra_badge_png.cpp have the names and addresses a badge may have
# and its PNG as the game's texels, through the fonts' decoder asked for
# the wider set of PNG forms. No ROM, no game and no rcheevos;
# test_ra_client.sh has the pages filled from rcheevos, the login from the
# menu and the badges' fetching and keeping.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
work=$(mktemp -d /tmp/midas-ra-menu.XXXXXX)
trap 'rm -rf "$work"' EXIT
widths=$(harness_widths)
for width in $widths; do
    read -r -a flags <<<"$(harness_flags "$width")"
    objects=()
    for source in scripts/port/test_ra_menu.c scripts/port/test_ra_menu_groups.c port/src/port_ra_pages.c \
        port/src/port_ra_toast.c \
        port/src/port_ra_levels.c port/src/port_ra_badge_rules.c; do
        object="$work/$(basename "$source" .c).o"
        "${CC:-gcc}" "${flags[@]}" -std=gnu11 -Wall -Wextra -Werror -Iport/include -c "$source" -o "$object"
        objects+=("$object")
    done
    "${CC:-gcc}" "${flags[@]}" -std=c99 -O1 -c port/fast3d/third_party/puff/puff.c -o "$work/puff.o"
    "${CXX:-g++}" "${flags[@]}" -std=c++20 -O1 -Wall -Wextra -Iport/fast3d -Iport/include \
        port/src/port_ra_badge_png.cpp port/fast3d/png_decode.cpp "${objects[@]}" "$work/puff.o" \
        -o "$work/test_ra_menu"
    "$work/test_ra_menu"
    echo "test_ra_menu: PASS ($width-bit)"
done
