#!/usr/bin/env bash
# The ROM setup window's logic and its copy into Data (FORK-131):
# port/src/port_rom_setup_logic.c and port_rom_setup_copy.c, from
# scripts/port/test_rom_setup.c. Why a refused file was refused, the words
# for it, the copy's name, the buttons' places and the copy itself, which
# never replaces a file. No SDL, no window and no ROM, at every width
# harness_widths.sh offers. The window itself is run by
# scripts/port/rom_setup_audit.py, which needs a built game.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
work=$(mktemp -d /tmp/midas-rom-setup.XXXXXX)
trap 'rm -rf "$work"' EXIT
compiler=${CC:-cc}
# its own line, so set -e stops the run when the helper fails
widths=$(harness_widths)
for width in $widths; do
    mkdir "$work/scratch$width"
    # shellcheck disable=SC2046  # harness_flags prints separate flags
    "$compiler" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include \
        scripts/port/test_rom_setup.c port/src/port_rom_setup_logic.c port/src/port_rom_setup_copy.c \
        -o "$work/setup$width"
    "$work/setup$width" "$work/scratch$width"
    echo "test_rom_setup: PASS ($width-bit)"
done
