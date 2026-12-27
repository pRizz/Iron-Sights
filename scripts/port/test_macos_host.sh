#!/usr/bin/env bash
# The macOS host functions (port/src/port_macos.c): the main executable's
# loaded range, which the 64-bit address check reads, the sleep to an absolute
# CLOCK_MONOTONIC time, which paces the game's frames (MAC-001 Task 1), and the
# executable's real path, for the data root and the restart (MAC-002 Task 2),
# and the rule and the count that hide the system pointer over the game's
# window (MAC-002; a video build's, so the file is compiled as one); and from
# port/src/port_macos_data.c the bundle's resources, the player's folder and
# the folders made for it (MAC-003 Task 1) and, built on its own from
# test_macos_defaults.c, the default files copied into it (MAC-003 Task 2),
# in folders whose names have a space; and, built on its
# own from test_macos_host_process.c (MAC-003 Task 6), that a process asking
# to end with its parent (the weapon icon worker) does, and that one asked
# to stay out of the Dock marks itself a UI-element app; and, built on its own
# from test_macos_panel.c (MAC-003 Task 7), port/src/port_macos_panel.c's
# rule for a file panel's answer and that AppKit has every message the panel
# code sends, with the types it was written for. No panel is opened. And,
# built on its own from test_macos_edr.c (MAC-007), port/src/port_macos_edr.c's
# two rules for HDR Output, the same check of the messages it sends, and HDR
# Brightness' sums (port/src/port_edr_math.c, shared with tvOS since TV-006). And,
# built on their own from test_macos_keys.c and test_macos_display_mode.c
# (MAC-003 Task 10), the ten Option and Command key names the game reads in
# a midas.ini from Windows, Linux or a Mac (port/src/port_key_names.c since
# FORK-122), and port_macos.c's rule for when the exit saves the Display
# Mode; and, from test_macos_wheel.c, that a wheel notch
# AppKit turned sideways because a Shift key is held still reaches the Mouse
# Wheel binds; and, from test_tvos_root.c, the tvOS app's flat bundle and
# its root in Library/Caches (TV-003 Task 1); and, from test_macos_update.c
# (UPD-006 Task 4), port/src/port_macos_update.c's three functions for the
# in-game updater, on small apps made and signed ad hoc here; and, from
# test_macos_update_move.c (UPD-007 Task 6), the home, the Applications
# folders and the app's build a move asks that file for.
# The file compiles only on macOS, so elsewhere this harness says so and
# passes. A Mac has no 32-bit half (harness_widths.sh).
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
if [[ $(uname -s) != Darwin ]]; then
    echo "test_macos_host: SKIP (not macOS)"
    exit 0
fi
work=$(mktemp -d /tmp/midas-macos-host.XXXXXX)
trap 'rm -rf "$work"' EXIT
compiler=${CC:-gcc}

widths=$(harness_widths)
for width in $widths; do
    # shellcheck disable=SC2046  # harness_flags prints separate flags
    "$compiler" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include \
        -DGE_VIDEO=1 scripts/port/test_macos_host.c port/src/port_macos.c port/src/port_macos_data.c \
        -framework CoreGraphics -framework CoreFoundation -lobjc -o "$work/host$width"
    "$work/host$width"
    # Through a symlink in a folder whose name has a space, the path is the
    # real file's, not the link's.
    mkdir -p "$work/a folder"
    ln -sf "$work/host$width" "$work/a folder/link$width"
    "$work/a folder/link$width" "$work/host$width"
    mkdir "$work/folders $width"
    "$work/host$width" --folders "$work/folders $width"
    # shellcheck disable=SC2046  # harness_flags prints separate flags
    "$compiler" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include \
        scripts/port/test_macos_defaults.c port/src/port_macos_data.c \
        -framework CoreFoundation -o "$work/defaults$width"
    mkdir "$work/defaults $width"
    "$work/defaults$width" "$work/defaults $width"
    # TV-004 Task 7: the same copy as an Apple TV makes it
    # shellcheck disable=SC2046  # harness_flags prints separate flags
    "$compiler" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include -DGE_TVOS \
        scripts/port/test_macos_defaults.c port/src/port_macos_data.c \
        -framework CoreFoundation -o "$work/defaults-tvos$width"
    mkdir "$work/defaults tvos $width"
    "$work/defaults-tvos$width" "$work/defaults tvos $width"
    # shellcheck disable=SC2046  # harness_flags prints separate flags
    "$compiler" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include \
        scripts/port/test_macos_host_process.c port/src/port_macos_data.c \
        -framework CoreFoundation -o "$work/process$width"
    "$work/process$width"
    # shellcheck disable=SC2046  # harness_flags prints separate flags
    "$compiler" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include \
        scripts/port/test_macos_keys.c port/src/port_key_names.c -o "$work/keys$width"
    "$work/keys$width"
    # shellcheck disable=SC2046  # harness_flags prints separate flags
    "$compiler" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include \
        scripts/port/test_macos_display_mode.c port/src/port_macos.c -o "$work/mode$width"
    "$work/mode$width"
    # shellcheck disable=SC2046  # harness_flags prints separate flags
    "$compiler" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include \
        scripts/port/test_macos_wheel.c port/src/port_macos.c -o "$work/wheel$width"
    "$work/wheel$width"
    # The panel file names AppKit's classes only at run time, so libobjc is
    # all it links; the test loads AppKit itself.
    # shellcheck disable=SC2046  # harness_flags prints separate flags
    "$compiler" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include \
        -DGE_VIDEO=1 scripts/port/test_macos_panel.c port/src/port_macos_panel.c port/src/port_macos.c \
        -framework CoreGraphics -lobjc -o "$work/panel$width"
    "$work/panel$width"
    # HDR Output's calls (MAC-007): the same check of its messages, and its
    # two rules. No window is made.
    # shellcheck disable=SC2046  # harness_flags prints separate flags
    "$compiler" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include \
        -DGE_VIDEO=1 scripts/port/test_macos_edr.c port/src/port_macos_edr.c port/src/port_edr_math.c \
        port/src/port_macos_panel.c \
        port/src/port_macos.c -framework CoreGraphics -lobjc -o "$work/edr$width"
    "$work/edr$width"
    # The tvOS form of the bundle's resources and the player's folder
    # (TV-003 Task 1): the same file, compiled as the tvOS trees compile it.
    # shellcheck disable=SC2046  # harness_flags prints separate flags
    "$compiler" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include \
        -DGE_TVOS=1 scripts/port/test_tvos_root.c port/src/port_macos_data.c \
        -framework CoreFoundation -o "$work/tvosroot$width"
    "$work/tvosroot$width"
    # The updater's signature check and bundle rules (UPD-006 Task 4). The
    # programs and the library are what its ad hoc apps hold; their folder and
    # the apps' both have a space in their names. The universal program needs
    # the x86_64 half of the SDK, which every Xcode has.
    # shellcheck disable=SC2046  # harness_flags prints separate flags
    "$compiler" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include \
        scripts/port/test_macos_update.c port/src/port_macos_update.c port/src/port_macos.c \
        port/src/port_macos_data.c -framework CoreFoundation -framework Security -o "$work/update$width"
    mkdir "$work/update $width" "$work/programs $width"
    echo 'int main(void) { return 0; }' | "$compiler" -x c - -o "$work/programs $width/one"
    echo 'int main(void) { return 2; }' | "$compiler" -x c - -o "$work/programs $width/two"
    echo 'const char nested[] = "text in the nested library";' |
        "$compiler" -x c - -dynamiclib -o "$work/programs $width/nested.dylib"
    printf '%s\n' '#ifdef __x86_64__' 'const char half[] = "text in the x86_64 half";' '#endif' \
        'int main(void) { return 0; }' >"$work/universal.c" # a file: stdin serves only the first -arch
    "$compiler" -arch arm64 -arch x86_64 "$work/universal.c" -o "$work/programs $width/universal"
    "$work/update$width" "$work/update $width" "$work/programs $width"
    # What a move asks the system (UPD-007 Task 6): the home, the two
    # Applications folders for it, as strings only, and an app's build.
    # shellcheck disable=SC2046  # harness_flags prints separate flags
    "$compiler" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include \
        scripts/port/test_macos_update_move.c port/src/port_macos_update.c port/src/port_macos.c \
        port/src/port_macos_data.c -framework CoreFoundation -framework Security -o "$work/move$width"
    mkdir "$work/move $width"
    "$work/move$width" "$work/move $width" "$work/programs $width/one"
    # Which Apple builds show the HDR rows (MAC-007, TV-006): the Mac and the
    # Apple TV show HDR Output and HDR Brightness, never the rows in nits;
    # a comparison build of either shows none. The fourth figure is HDR
    # Output in a new install: on wherever its row is. Compiled only.
    for rows in "1 0 1 1" "1 0 1 1 -DGE_TVOS=1" "0 0 0 0 -DGE_COMPARE=1" "0 0 0 0 -DGE_TVOS=1 -DGE_COMPARE=1"; do
        # shellcheck disable=SC2086  # $rows is four numbers and the build's flags
        set -- $rows
        expect_output=$1 expect_nits=$2 expect_brightness=$3 expect_default=$4
        shift 4
        # shellcheck disable=SC2046  # harness_flags prints separate flags
        "$compiler" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include -fsyntax-only \
            -DEXPECT_OUTPUT="$expect_output" -DEXPECT_NITS="$expect_nits" -DEXPECT_BRIGHTNESS="$expect_brightness" \
            -DEXPECT_DEFAULT="$expect_default" "$@" scripts/port/test_hdr_rows.c
    done
    echo "test_macos_host: PASS ($width-bit)"
done
