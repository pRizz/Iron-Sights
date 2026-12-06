#!/usr/bin/env bash
# ROM-free regression (FORK-122): portWindowsKeyName reads Windows' names
# for the Application and Windows keys, those SDL gives once its video has
# started and those it gives before, and leaves every other name to SDL.
# The file has no SDL in it, so it is built alone at every width.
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
