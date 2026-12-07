#!/usr/bin/env bash
# ROM-free regression (FORK-122): portKeyName reads the names SDL gives the
# Alt, GUI and Application keys on each platform, before and after its video
# starts, so a bind written on one reads as the same key on every other and
# at the next start, and leaves every other name to SDL. The file has no SDL
# and nothing per platform in it, so it is built alone at every width, and a
# run on any host tests what every build compiles.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
test_bin=$(mktemp /tmp/midas-key-names.XXXXXX)
trap 'rm -f "$test_bin"' EXIT
# On its own line, so a failure of harness_widths stops the harness (set -e).
widths=$(harness_widths)
for width in $widths; do
    # shellcheck disable=SC2046 # harness_flags prints separate flags
    "${CC:-gcc}" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include \
        scripts/port/test_key_names.c port/src/port_key_names.c -o "$test_bin"
    "$test_bin"
    echo "test_key_names: PASS (${width}-bit)"
done
