#!/usr/bin/env bash
# The in-game updater's parsing, archives, installs, rollbacks and refusals
# (FORK-095 UPD-002) at each pointer width, against update_fixture.py's fake
# releases. Needs python3; no ROM and no network.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
work=$(mktemp -d /tmp/midas-update.XXXXXX)
# A failed test may leave a fixture's folder read-only.
trap 'chmod -R u+w "$work"; rm -rf "$work"' EXIT
widths=$(harness_widths)
for width in $widths; do
    rm -rf "$work/fixture"
    python3 scripts/port/update_fixture.py "$work/fixture"
    # puff is upstream zlib code, built as the game builds it.
    "${CC:-gcc}" $(harness_flags "$width") $(harness_quiet_flags) -c port/fast3d/third_party/puff/puff.c \
        -o "$work/puff.o"
    # Large-file stat, as CMake gives port_update_files.c in a 32-bit Linux build.
    "${CC:-gcc}" $(harness_flags "$width") -D_FILE_OFFSET_BITS=64 -D_TIME_BITS=64 \
        -std=gnu11 -Wall -Wextra -Werror -Iport/include -Iport/src \
        scripts/port/test_update.c scripts/port/test_update_bundle.c \
        scripts/port/test_update_bundle_swap.c scripts/port/test_update_bundle_recover.c \
        scripts/port/test_update_gate.c port/src/port_update_gate.c scripts/port/test_update_move.c \
        scripts/port/test_update_place.c scripts/port/test_update_place_refuse.c \
        scripts/port/test_update_place_undo.c scripts/port/test_update_place_told.c \
        scripts/port/test_update_dest.c \
        scripts/port/test_update_dest_run.c scripts/port/test_update_dest_moved.c port/src/port_update_move.c \
        scripts/port/test_update_dest_home.c scripts/port/test_update_deadline.c \
        scripts/port/test_update_offer.c port/src/port_update_offer.c \
        scripts/port/test_update_notice.c port/src/port_update_notice.c \
        port/src/port_update.c port/src/port_update_install.c \
        port/src/port_update_core.c port/src/port_update_archive.c port/src/port_update_files.c \
        port/src/port_update_sha256.c port/src/port_update_bundle.c \
        port/src/port_update_bundle_swap.c port/src/port_update_bundle_plan.c \
        port/src/port_update_bundle_recover.c port/src/port_update_swap.c "$work/puff.o" -o "$work/test_update"
    if ! "$work/test_update" "$work/fixture" > "$work/log.txt" 2>&1; then
        cat "$work/log.txt"
        exit 1
    fi
    # What this system could not exercise, and which of a bundle's paths ran.
    sed -n '/^test_update: note:/p' "$work/log.txt"
    echo "test_update: PASS (${width}-bit)"
done
