#pragma once

#include <array>
#include <string_view>

namespace ota {
inline constexpr std::string_view TagPrefix = "SAULink_Tab5_";

inline bool parseVersion(std::string_view text, std::array<unsigned, 3>& result) {
    if (text.empty() || text.front() != 'v') return false;
    text.remove_prefix(1);
    for (unsigned i = 0; i < result.size(); ++i) {
        const auto separator = text.find('.');
        const auto digits = text.substr(0, separator);
        if (digits.empty() || digits.size() > 4 ||
            (digits.size() > 1 && digits.front() == '0') ||
            (i < 2) != (separator != std::string_view::npos)) return false;
        unsigned value = 0;
        for (const char digit : digits) {
            if (digit < '0' || digit > '9') return false;
            value = value * 10 + digit - '0';
        }
        result[i] = value;
        if (separator != std::string_view::npos) text.remove_prefix(separator + 1);
    }
    return true;
}

inline std::string_view appChecksum(std::string_view sums, std::string_view filename) {
    while (!sums.empty()) {
        const auto end = sums.find('\n');
        auto line = sums.substr(0, end);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (line.size() == 66 + filename.size() && line.substr(64, 2) == "  " &&
            line.substr(66) == filename) return line.substr(0, 64);
        if (end == std::string_view::npos) break;
        sums.remove_prefix(end + 1);
    }
    return {};
}
}
