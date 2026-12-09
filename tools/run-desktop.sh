#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
lvgl="${SAULINK_LVGL:-$root/.deps/lvgl}"
build="${SAULINK_DESKTOP_BUILD:-$root/build-desktop}"
pin=c033a98afddd65aaafeebea625382a94020fe4a7
if [[ ! -d "$lvgl/.git" ]]; then
    mkdir -p "$(dirname "$lvgl")"
    git clone --depth 1 --branch v9.3.0 https://github.com/lvgl/lvgl.git "$lvgl"
fi
if [[ "$(git -C "$lvgl" rev-parse HEAD)" != "$pin" ]]; then
    printf 'LVGL v9.3.0 erwartet (%s).\n' "$pin" >&2
    exit 1
fi
cmake -S desktop -B "$build" -DLVGL_SOURCE="$lvgl" -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" --parallel "${SAULINK_JOBS:-3}"
exec "$build/saulink-desktop" "$@"
