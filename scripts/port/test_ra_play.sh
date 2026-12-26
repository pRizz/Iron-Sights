#!/usr/bin/env bash
# RetroAchievements fair play and pop-ups (FORK-136, RA-003) at each pointer
# width: port_ra_fairplay.c (what pauses achievements, the debug switches,
# the notice's text), port_ra_hold.c (the pauses that hold) and
# port_ra_toast.c (the pop-ups' queue and timing on a made-up clock, the
# progress line, the challenges, text as the game's fonts draw it) and
# port_ra_levels.c (the mission and the difficulty an achievement is for),
# from scripts/port/test_ra_play.c, test_ra_hold.c and test_ra_levels.c. No
# ROM, no game and no rcheevos; test_ra_client.sh has the pause, the pop-ups
# and a Suspend Point's progress beside rcheevos.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
work=$(mktemp -d /tmp/midas-ra-play.XXXXXX)
trap 'rm -rf "$work"' EXIT
widths=$(harness_widths)
for width in $widths; do
    "${CC:-gcc}" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include \
        scripts/port/test_ra_play.c scripts/port/test_ra_hold.c scripts/port/test_ra_levels.c \
        port/src/port_ra_fairplay.c port/src/port_ra_toast.c \
        port/src/port_ra_levels.c port/src/port_ra_hold.c -o "$work/test_ra_play"
    "$work/test_ra_play"
    echo "test_ra_play: PASS ($width-bit)"
done
