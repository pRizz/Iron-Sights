#!/usr/bin/env bash
# ROM-free regression (LP64-007 Task 2): portBuildArchitecture() returns
# "i686" for a 32-bit x86 build and "x86_64" or "aarch64" for a 64-bit one,
# and (MAC-003 Task 9) portBuildPlatform() names the host it runs on, as
# `uname -s` says it: macOS on a Mac, Linux in the containers and on CI's
# Ubuntu, Windows under MSYS2's MinGW. Every width here is a native build.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
test_bin=$(mktemp /tmp/midas-build-arch.XXXXXX)
trap 'rm -f "$test_bin"' EXIT
case $(uname -s) in
Darwin) platform=macOS ;;
Linux) platform=Linux ;;
MINGW* | MSYS*) platform=Windows ;;
*)
    echo "test_build_arch: FAIL: no expected platform name for host '$(uname -s)'" >&2
    exit 1
    ;;
esac
widths=$(harness_widths)
for width in $widths; do
    "${CC:-gcc}" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror -Iport/include \
        scripts/port/test_build_arch.c -o "$test_bin"
    "$test_bin" "$platform"
    echo "test_build_arch: PASS (${width}-bit, $platform)"
done
