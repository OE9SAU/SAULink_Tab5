#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
temp="$(mktemp -d)"
cleanup() {
    if [[ -n "${reflector:-}" ]]; then kill "$reflector" 2>/dev/null || true; fi
    if [[ -n "${remote:-}" ]]; then kill "$remote" 2>/dev/null || true; fi
    cat "$temp/reflector.log" "$temp/remote.log" 2>/dev/null || true
    rm -rf "$temp"
}
trap cleanup EXIT
c++ -std=c++17 -Wall -Wextra -Werror -Ihost -I../SAULink \
    $(pkg-config --cflags opus) test_protocol.cpp ../SAULink/Link.cpp \
    $(pkg-config --libs opus) -lcrypto -pthread -o "$temp/test"
svxreflector --config=reflector.conf >"$temp/reflector.log" 2>&1 &
reflector=$!
remotetrx --config=remotetrx.conf >"$temp/remote.log" 2>&1 &
remote=$!
sleep 1
kill -0 "$reflector" "$remote"
"$temp/test" 15300 15210
