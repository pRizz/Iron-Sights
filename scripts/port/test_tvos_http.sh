#!/usr/bin/env bash
# tvOS's downloads (TV-003 Task 9): port/src/port_tvos_http.m fetches through
# NSURLSession. Compiled for macOS against Foundation from
# scripts/port/test_tvos_http.m and run against scripts/port/tvos_http_fixture.py
# on the loopback: Objective-C, so 64 bits only (HARNESS_WIDTH_EXEMPT in
# test_harness_widths.sh). Off macOS it says so.
set -euo pipefail
cd "$(dirname "$0")/../.."
if [[ $(uname -s) != Darwin ]]; then
    echo "test_tvos_http: SKIP (not macOS)"
    exit 0
fi
work=$(mktemp -d /tmp/midas-tvos-http.XXXXXX)
server=
cleanup() {
    if [[ -n $server ]]; then kill "$server" 2>/dev/null || true; fi
    rm -rf "$work"
}
trap cleanup EXIT
clang -std=gnu11 -fobjc-arc -Wall -Wextra -Werror -Iport/include \
    scripts/port/test_tvos_http.m port/src/port_tvos_http.m \
    -framework Foundation -o "$work/http"
python3 -I scripts/port/tvos_http_fixture.py "$work/port" &
server=$!
# 30 s: on CI's busy macOS runner, among the other harnesses, Python took
# more than 5 s to start the server (TV-003 Task 10).
for _ in $(seq 300); do
    [[ -s $work/port ]] && break
    if ! kill -0 "$server" 2>/dev/null; then
        echo "test_tvos_http: the fixture server exited before naming its port" >&2
        exit 1
    fi
    sleep 0.1
done
if [[ ! -s $work/port ]]; then
    echo "test_tvos_http: the fixture server did not name its port in 30 s" >&2
    exit 1
fi
"$work/http" "$(cat "$work/port")"
