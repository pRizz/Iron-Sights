#!/usr/bin/env bash
# ROM-free test of the HTTPS transports (port/fast3d/enhanced_fonts_http.cpp:
# libcurl on Linux and macOS) against http_fixture.py on 127.0.0.1, at every
# width the host offers (FORK-052, FORK-053, FORK-093). Asks no other host.
# A Linux host whose libcurl the width cannot load must have both transports
# empty, and the driver says so; on macOS an empty transport fails.
set -euo pipefail
cd "$(dirname "$0")/../.."
source scripts/port/harness_widths.sh

out=$(mktemp -d "${TMPDIR:-/tmp}/midas-http-transport.XXXXXX")
server=""
cleanup() {
    rm -rf "$out"
    # The fixture ends with status 0 on SIGTERM, its /slow answers with it.
    if [[ -n $server ]] && kill "$server" 2>/dev/null; then
        wait "$server"
    fi
}
trap cleanup EXIT

# The fixture is the only server asked: no proxy may stand in between.
unset http_proxy https_proxy all_proxy HTTP_PROXY HTTPS_PROXY ALL_PROXY
export no_proxy='*' NO_PROXY='*'

python3 scripts/port/http_fixture.py "$out/port" &
server=$!
for _ in $(seq 100); do
    [[ -s $out/port ]] && break
    if ! kill -0 "$server" 2>/dev/null; then
        echo "test_http_transport: the fixture exited before listening" >&2
        exit 1
    fi
    sleep 0.1
done
if [[ ! -s $out/port ]]; then
    echo "test_http_transport: the fixture wrote no port within 10 s" >&2
    exit 1
fi
base="http://127.0.0.1:$(cat "$out/port")"

libs=()
if ! harness_apple_compiler; then
    libs=(-ldl)
fi
widths=$(harness_widths)
for width in $widths; do
    read -r -a flags <<<"$(harness_flags "$width")"
    "${CXX:-g++}" "${flags[@]}" -std=c++20 -O1 -Wall -Wextra -Iport/fast3d \
        port/fast3d/enhanced_fonts_http.cpp scripts/port/test_http_transport.cpp \
        "${libs[@]}" -pthread -o "$out/test_http_transport$width"
    "$out/test_http_transport$width" "$base"
    echo "test_http_transport: PASS (${width}-bit)"
done
