#!/usr/bin/env bash
# The tvOS store (TV-003 Task 3): port/src/port_tvos_store.m keeps the
# player's settings, saves, profiles and layouts in a defaults suite, because
# tvOS may empty the app's Library/Caches. Compiled for macOS against
# Foundation from scripts/port/test_tvos_store.m: the store is Objective-C and
# only 64-bit Apple builds have it, so the harness runs at 64 bits only
# (HARNESS_WIDTH_EXEMPT in test_harness_widths.sh). Off macOS it says so.
# RA-TV (FORK-136): the RetroAchievements login file is in the store's set,
# so port/src/port_ra_login.c is compiled in as an Apple TV build compiles
# it (GE_TVOS), with port_ra_core.c for the file's text.
set -euo pipefail
cd "$(dirname "$0")/../.."
if [[ $(uname -s) != Darwin ]]; then
    echo "test_tvos_store: SKIP (not macOS)"
    exit 0
fi
work=$(mktemp -d /tmp/midas-tvos-store-build.XXXXXX)
trap 'rm -rf "$work"' EXIT
clang -std=gnu11 -fobjc-arc -Wall -Wextra -Werror -DGE_TVOS=1 -Iport/include \
    scripts/port/test_tvos_store.m scripts/port/test_tvos_store_login.m port/src/port_tvos_store.m \
    port/src/port_ra_login.c port/src/port_ra_core.c \
    -framework Foundation -o "$work/store"
"$work/store"
