#!/usr/bin/env bash
# ROM-free checks for the game's What's New list (FORK-117): which lines are
# new for a player, the record of shown lines, and the wrapped page.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh
work=$(mktemp -d /tmp/midas-whats-new.XXXXXX)
trap 'rm -rf "$work"' EXIT

# Three lists: an older build's, a newer one that adds a line to an old day
# as a merge does, and one too long for a page.
mkdir -p "$work/old" "$work/new" "$work/long" "$work/real" "$work/sweep"
cat > "$work/old/port_whats_new_data.h" <<'DATA'
PORT_WHATS_NEW_DATE("2026-12-03")
PORT_WHATS_NEW_LINE("Added Relentless 2x, 5x and 10x to Reinforcements and removed More.")
PORT_WHATS_NEW_DATE("2026-12-01")
PORT_WHATS_NEW_LINE("Added Enemy Boxes.")
DATA
cat > "$work/new/port_whats_new_data.h" <<'DATA'
PORT_WHATS_NEW_DATE("2026-12-05")
PORT_WHATS_NEW_LINE("Added Visual Dead Bodies Kept and Dead Bodies Shootable: dead guards can stay where they fall and take shots.")
PORT_WHATS_NEW_LINE("Fixed a \"quoted\" thing with a Supercalifragilisticexpialidocious_word_longer_than_a_row.")
PORT_WHATS_NEW_DATE("2026-12-03")
PORT_WHATS_NEW_LINE("Added Relentless 2x, 5x and 10x to Reinforcements and removed More.")
PORT_WHATS_NEW_DATE("2026-12-01")
PORT_WHATS_NEW_LINE("Added Enemy Boxes.")
PORT_WHATS_NEW_LINE("Fixed a line that a late merge put under an old day.")
DATA
{
    echo 'PORT_WHATS_NEW_DATE("2026-11-01")'
    for n in $(seq 1 90); do
        echo "PORT_WHATS_NEW_LINE(\"Added change number $n, which takes more than one row on the watch face.\")"
    done
} > "$work/long/port_whats_new_data.h"
python3 scripts/port/whats_new.py embed "$work/real/port_whats_new_data.h"

# expect NAME WANT GOT...: fails naming the case unless a GOT line equals WANT.
expect() {
    local name=$1 want=$2
    shift 2
    if ! printf '%s\n' "$@" | grep -qxF -- "$want"; then
        echo "test_whats_new_game: $name: expected \"$want\" in:" >&2
        printf '%s\n' "$@" >&2
        exit 1
    fi
}

widths=$(harness_widths)
for width in $widths; do
    for list in old new long real; do
        "${CC:-gcc}" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror \
            -Iport/include -I"$work/$list" scripts/port/test_whats_new_game.c -o "$work/$list.bin"
    done
    root="$work/root-$width"
    mkdir -p "$root"   # the game makes Data/Saves itself

    # A first start shows nothing and records the build's lines.
    out=$("$work/old.bin" "$root")
    expect "first start" "new=0 unread=0" "$out"
    expect "first start" "sheet: first=2026-12-03" "$out"
    expect "first start" "sheet: last=That is every change so far." "$out"
    [[ $(grep -c '^[0-9a-f]\{8\}$' "$root/Data/Saves/whats_new_seen.txt") == 2 ]]

    # The next build: its three added lines are new, the one under an old day
    # too, and stay so until the page is opened.
    out=$("$work/new.bin" "$root")
    expect "after an update" "new=3 unread=1" "$out"
    expect "after an update" "sheet: first=New since your last build:" "$out"
    expect "after an update" "sheet: second=2026-12-05" "$out"
    out=$("$work/new.bin" "$root" open)
    expect "opening" "new=3 unread=1" "$out"
    expect "opening" "opened: new=3 unread=0" "$out"
    expect "opening" "watch: row0=New since your last build:" "$out"
    [[ $(grep -c '^[0-9a-f]\{8\}$' "$root/Data/Saves/whats_new_seen.txt") == 5 ]]
    out=$("$work/new.bin" "$root")
    expect "after opening" "new=0 unread=0" "$out"

    # No row is wider than its page, a word longer than a row included.
    widest=$(sed -n 's/^sheet: rows=[0-9]* widest=\([0-9]*\)$/\1/p' <<<"$out")
    (( widest <= 44 )) || { echo "test_whats_new_game: a sheet row is $widest wide" >&2; exit 1; }
    widest=$(sed -n 's/^watch: rows=[0-9]* widest=\([0-9]*\)$/\1/p' <<<"$out")
    (( widest <= 29 )) || { echo "test_whats_new_game: a watch row is $widest wide" >&2; exit 1; }

    # An update from a build without the record: the newest day's lines.
    rm "$root/Data/Saves/whats_new_seen.txt"
    out=$("$work/new.bin" "$root" update)
    expect "first update" "new=2 unread=1" "$out"
    [[ ! -e "$root/Data/Saves/whats_new_seen.txt" ]]

    # A harness run writes nothing; GE_WHATSNEW shows lines and writes nothing.
    out=$(GE_NOINISAVE=1 "$work/new.bin" "$root" open)
    expect "GE_NOINISAVE" "new=0 unread=0" "$out"
    [[ ! -e "$root/Data/Saves/whats_new_seen.txt" ]]
    out=$(GE_WHATSNEW=4 "$work/new.bin" "$root" open)
    expect "GE_WHATSNEW" "new=4 unread=1" "$out"
    expect "GE_WHATSNEW" "opened: new=4 unread=0" "$out"
    [[ ! -e "$root/Data/Saves/whats_new_seen.txt" ]]

    # A list longer than a page stops at whole lines and says where the rest is.
    out=$("$work/long.bin" "$root")
    expect "long list" "sheet: last=The full list has the rest." "$out"
    expect "long list" "watch: last=The full list has the rest." "$out"
    rows=$(sed -n 's/^sheet: rows=\([0-9]*\) .*/\1/p' <<<"$out")
    (( rows <= 78 )) || { echo "test_whats_new_game: a page has $rows rows" >&2; exit 1; }
    # and the sheet's closing line leaves its screen a blank row and the button
    room=$(sed -n 's/^sheet: room=\([0-9]*\)$/\1/p' <<<"$out")
    (( room >= 2 )) || { echo "test_whats_new_game: the long sheet leaves $room rows for its button" >&2; exit 1; }
    screens=$(sed -n 's/^watch: screens=\([0-9]*\)$/\1/p' <<<"$out")
    (( screens >= 2 && screens <= 12 )) || { echo "test_whats_new_game: the watch has $screens screens" >&2; exit 1; }

    expect "long list" "sheet: split=0" "$out"

    # The repository's own list compiles and reads as a first start, and no
    # screen of it parts a change from its date or cuts one in two.
    rm -f "$root/Data/Saves/whats_new_seen.txt"
    out=$("$work/real.bin" "$root")
    expect "real list" "new=0 unread=0" "$out"
    expect "real list" "sheet: split=0" "$out"
    expect "real list" "sheet: cut=0" "$out"
    expect "real list" "watch: split=0" "$out"
    room=$(sed -n 's/^sheet: room=\([0-9]*\)$/\1/p' <<<"$out")
    (( room >= 2 )) || { echo "test_whats_new_game: the real sheet leaves $room rows for its button" >&2; exit 1; }

    # Lists of every length: the sheet's closing line, a blank row and the
    # button stay on one screen, on a page of at most 78 rows.
    for count in $(seq 1 40); do
        {
            echo 'PORT_WHATS_NEW_DATE("2026-11-01")'
            for n in $(seq 1 "$count"); do
                echo "PORT_WHATS_NEW_LINE(\"Added change number $n, which takes two rows of the folder's page.\")"
            done
        } > "$work/sweep/port_whats_new_data.h"
        "${CC:-gcc}" $(harness_flags "$width") -std=gnu11 -Wall -Wextra -Werror \
            -Iport/include -I"$work/sweep" scripts/port/test_whats_new_game.c -o "$work/sweep.bin"
        out=$(GE_NOINISAVE=1 "$work/sweep.bin" "$root")
        rows=$(sed -n 's/^sheet: rows=\([0-9]*\) .*/\1/p' <<<"$out")
        room=$(sed -n 's/^sheet: room=\([0-9]*\)$/\1/p' <<<"$out")
        (( rows <= 78 && room >= 2 )) || {
            echo "test_whats_new_game: $count changes: $rows rows, $room left for the button" >&2; exit 1; }
    done

    # The button: one press asks the opener once, its words follow the
    # result, and opening the page again puts the first words back.
    out=$(GE_NOINISAVE=1 "$work/new.bin" "$root" button)
    expect "button" "button: Full list on GitHub" "$out"
    expect "button" "button: second=none" "$out"
    expect "button" "button: files=0 help=@whatsnew_open" "$out"
    expect "button" "button: after 1=Opened in your browser" "$out"
    expect "button" "button: after 2=Use the link on the page" "$out"
    expect "button" "button: after 3=No browser could be opened" "$out"
    expect "button" "button: asked=3" "$out"
    expect "button" "button: reopened=Full list on GitHub" "$out"

    # The address: only a GitHub repository's releases address makes one.
    out=$("$work/new.bin" urls https://github.com/pRizz/Iron-Sights/releases \
        https://github.com/a/b/releases https://github.com/pRizz/Iron-Sights \
        https://github.com/pRizz/Iron-Sights/releases/ https://github.com/pRizz/releases \
        https://github.com//Iron-Sights/releases https://github.com/pRizz/Iron-Sights/x/releases \
        'https://github.com/pRizz/Iron Sights/releases' 'https://github.com/pRizz/Iron"Sights/releases' \
        https://example.com/pRizz/Iron-Sights/releases http://github.com/pRizz/Iron-Sights/releases \
        https://github.com/an-owner-with-a-long-name/and-a-long-repository/releases)
    expect "address" "url: https://github.com/pRizz/Iron-Sights/releases -> 1 https://github.com/pRizz/Iron-Sights/blob/HEAD/WHATS_NEW.md" "$out"
    expect "address" "url: https://github.com/a/b/releases -> 1 https://github.com/a/b/blob/HEAD/WHATS_NEW.md" "$out"
    expect "address" "url: (null) -> 0 " "$out"
    [[ $(grep -c -- '-> 1 ' <<<"$out") == 2 && $(grep -c -- '-> 0 $' <<<"$out") == 11 ]] || {
        echo "test_whats_new_game: an address that should make none made one:" >&2; echo "$out" >&2; exit 1; }
    ! grep -q ' fits ' <<<"$out" || { echo "test_whats_new_game: an address overran its room:" >&2; echo "$out" >&2; exit 1; }
    lines=$(grep -c 'PORT_WHATS_NEW_LINE' "$work/real/port_whats_new_data.h")
    [[ $(grep -c '^[0-9a-f]\{8\}$' "$root/Data/Saves/whats_new_seen.txt") == "$lines" ]]
    echo "test_whats_new_game: PASS (${width}-bit)"
done
