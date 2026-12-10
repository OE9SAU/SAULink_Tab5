#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
cli="${ARDUINO_CLI:-arduino-cli}"
deps="${SAULINK_DEPS:-$root/.deps}"
out="${SAULINK_BUILD:-$root/build}"
mkdir -p "$deps" "$out"
fetch() {
    local name="$1" repository="$2" tag="$3" commit="$4"
    if [[ ! -d "$deps/$name/.git" ]]; then
        git clone --depth 1 --branch "$tag" "$repository" "$deps/$name"
    fi
    test "$(git -C "$deps/$name" rev-parse HEAD)" = "$commit"
}
fetch M5Unified-0.2.29 https://github.com/m5stack/M5Unified.git 0.2.29 44952cb8e4ac88bf04ad23b9dfd6f4b05c788348
fetch M5GFX-0.2.36 https://github.com/m5stack/M5GFX.git 0.2.36 7cb26b44ab31bb41a0a597196dd2c6d868869a21
fetch lvgl https://github.com/lvgl/lvgl.git v9.3.0 c033a98afddd65aaafeebea625382a94020fe4a7
fetch opus https://github.com/xiph/opus.git v1.5.2 ddbe48383984d56acd9e1ab6a090c54ca6b735a6
python3 tools/prepare-opus.py "$deps/opus" "$deps/SAULinkOpusFixed"
cp "$root/SAULink/lv_conf.h" "$deps/lv_conf.h"
opus="$deps/SAULinkOpusFixed/src"
flags="-DLV_CONF_INCLUDE_SIMPLE -I$deps -DOPUS_BUILD -DFIXED_POINT -DDISABLE_FLOAT_API -DUSE_ALLOCA -I$opus/include -I$opus/celt -I$opus/silk -I$opus/silk/fixed"
"$cli" compile --fqbn esp32:esp32:m5stack_tab5:USBMode=hwcdc,CDCOnBoot=cdc --build-path "$out" \
    --library "$deps/M5Unified-0.2.29" --library "$deps/M5GFX-0.2.36" --library "$deps/lvgl" \
    --library "$deps/SAULinkOpusFixed" --build-property "compiler.c.extra_flags=$flags" \
    --build-property "compiler.cpp.extra_flags=$flags" SAULink "$@"
