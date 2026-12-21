#!/usr/bin/env bash
# The RetroAchievements memory view (FORK-136, RA-002) at each pointer width:
# port_ra_memory.c over a made-up map (scripts/port/test_ra_memory.c). It
# checks the console's byte order behind RetroAchievements' addresses, an
# array's member given as a column, pointers read as their record's N64
# address at either pointer size, records that are not there, that a read
# is never answered in part, and that a malformed map is refused. No ROM,
# no game and no rcheevos.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
work=$(mktemp -d /tmp/midas-ra-memory.XXXXXX)
trap 'rm -rf "$work"' EXIT
widths=$(harness_widths)
for width in $widths; do
    "${CC:-gcc}" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include \
        scripts/port/test_ra_memory.c port/src/port_ra_memory.c -o "$work/test_ra_memory"
    "$work/test_ra_memory"
    echo "test_ra_memory: PASS ($width-bit)"
done
