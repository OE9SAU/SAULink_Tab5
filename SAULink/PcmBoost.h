#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>

inline void boostPcm(int16_t* samples, std::size_t count, unsigned decibels) {
    constexpr int gain[] = {1000, 1122, 1259, 1413, 1585, 1778, 1995, 2239, 2512, 2818, 3162, 3548, 3981};
    if (!decibels) return;
    int peak = 1;
    for (std::size_t i = 0; i < count; ++i)
        peak = std::max(peak, std::abs(int(samples[i])));
    // Leave headroom when a frame is close to full scale.
    const int multiplier = std::clamp(30000000 / peak, 1000, gain[std::min(decibels, 12u)]);
    for (std::size_t i = 0; i < count; ++i)
        samples[i] = int(samples[i]) * multiplier / 1000;
}
