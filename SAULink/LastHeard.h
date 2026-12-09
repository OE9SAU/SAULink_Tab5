#pragma once

#include <cstdint>
#include <optional>
#include <string>

struct HeardEntry {
    std::string time;
    std::string call;
    uint32_t group;
    uint32_t started;
    bool active = true;
    std::optional<uint32_t> durationMs;
};
