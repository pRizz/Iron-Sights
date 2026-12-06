#!/usr/bin/env bash
# Pose Lab (FORK-113): its figure store, export file and raise pictures,
# without a ROM or a window. The lab's hooks in the game are covered by
# test_ads.sh (an ordinary build's lookups are unchanged) and, with a ROM, by
# `python scripts/port/pose_lab.py selftest`.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
root=$PWD
work=$(mktemp -d /tmp/midas-pose-lab-test.XXXXXX)
trap 'rm -rf "$work"' EXIT
widths=$(harness_widths)
for width in $widths; do
    if harness_pending test_pose_lab "$width"; then
        echo "test_pose_lab: ${width}-bit half pending"
        continue
    fi
    flags=$(harness_flags "$width")
    # The 32-bit half needs the 32-bit C++ library, which not every host has.
    if [[ $width == 32 ]] && ! echo '#include <string>' | "${CXX:-g++}" $flags -std=c++20 -x c++ -fsyntax-only - 2>/dev/null; then
        echo "test_pose_lab: 32-bit half skipped (no 32-bit C++ library)"
        continue
    fi
    "${CC:-gcc}" $flags -std=gnu11 -fms-extensions -fcommon $(harness_quiet_flags) \
        -DVERSION_US -DLANG_US -DREFRESH_NTSC -D_LANGUAGE_C -DGE_POSE_LAB=1 \
        -I. -Iinclude -Iinclude/ultra64 -Iinclude/PR -Isrc -Isrc/game -Iport/include \
        -c tools/pose_lab/pose_lab.c -o "$work/pose_lab.o"
    "${CXX:-g++}" $flags -std=c++20 -Wall -Wextra -Werror -DGE_POSE_LAB=1 -Iport/include \
        scripts/port/test_pose_lab.cpp tools/pose_lab/pose_lab_file.cpp "$work/pose_lab.o" -o "$work/driver"
    rm -rf "$work/run" && mkdir "$work/run"
    (cd "$work/run" && env -u GE_POSE_LAB "$work/driver" off && GE_POSE_LAB=1 "$work/driver")
    echo "test_pose_lab: PASS (${width}-bit)"
done
cd "$root"
