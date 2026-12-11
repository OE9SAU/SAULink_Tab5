#pragma once
#include <stdint.h>

// Give more slider travel to midrange PWM while preserving dim and full-power endpoints.
// The 63% point retains the previous default PWM value.
inline constexpr uint8_t tab5BacklightLevel(unsigned percent) {
    constexpr unsigned positions[] = {10, 25, 63, 90, 100};
    constexpr unsigned levels[] = {26, 100, 161, 224, 255};
    if (percent <= positions[0]) return levels[0];
    for (unsigned i = 1; i < 5; ++i) {
        if (percent <= positions[i]) {
            const unsigned width = positions[i] - positions[i - 1];
            const unsigned offset = percent - positions[i - 1];
            return levels[i - 1] + (offset * (levels[i] - levels[i - 1]) + width / 2) / width;
        }
    }
    return levels[4];
}
