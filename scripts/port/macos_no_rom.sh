#!/usr/bin/env bash
# With no ROM the game must stop by name, not crash or wait (MAC-001 Task 10):
# a copy of EXECUTABLE runs in an empty folder whose name has a space, with
# GE_ROM unset, GE_NOINPUT=1 and GE_NOMSGBOX=1 (a video build's message box
# never opens; GE_WINDOW_HIDDEN and SDL_MAC_BACKGROUND_APP keep anything
# else of it off the screen and out of the Dock), and must exit with status 3
# having logged "ge: romdata: NO ROM". On macOS the message must also name the Data
# folder's full path and must not offer to take a ROM dragged onto the game,
# which a Mac cannot do (MAC-003 Task 3). CI's macos-arm64-tests job runs
# this, having no ROM; it reads no ROM and writes nothing outside its
# temporary folder.
#
#   bash scripts/port/macos_no_rom.sh build/mac/headless/IronSights
set -euo pipefail
if [[ $# -ne 1 || ! -x $1 ]]; then
    echo "usage: macos_no_rom.sh EXECUTABLE (a built game)" >&2
    exit 2
fi
# The physical path: dyld names the executable by it, and so does the game's
# message (/tmp is a link to /private/tmp on macOS).
work=$(cd "$(mktemp -d "/tmp/midas no-rom.XXXXXX")" && pwd -P)
trap 'rm -rf "$work"' EXIT
cp "$1" "$work/IronSights"

fail() {
    echo "macos_no_rom: $1; the log:" >&2
    cat "$work/run.log" >&2
    exit 1
}

status=0
(cd "$work" && env -u GE_ROM GE_NOINPUT=1 GE_NOMSGBOX=1 GE_WINDOW_HIDDEN=1 SDL_MAC_BACKGROUND_APP=1 \
    ./IronSights >run.log 2>&1) || status=$?
if [[ $status -ne 3 ]]; then
    fail "exit status $status, expected 3"
fi
if ! grep -qF "ge: romdata: NO ROM" "$work/run.log"; then
    fail "the log lacks 'ge: romdata: NO ROM'"
fi
if [[ $(uname -s) == Darwin ]]; then
    if ! grep -qxF "$work/Data" "$work/run.log"; then
        fail "the message does not name $work/Data"
    fi
    if grep -qF "drag one onto the game" "$work/run.log"; then
        fail "the message offers to take a dragged ROM, which a Mac cannot"
    fi
fi
echo "macos_no_rom: OK (exit 3, $(grep -F "ge: romdata: NO ROM" "$work/run.log" | head -n 1 | cut -c1-60)...)"
