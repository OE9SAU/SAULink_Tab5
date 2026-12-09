#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <string>

class String : public std::string {
public:
    using std::string::string;
    String(std::string value) : std::string(std::move(value)) {}
    explicit String(unsigned value) : std::string(std::to_string(value)) {}
    int indexOf(char value, int start) const {
        const auto index = find(value, start);
        return index == npos ? -1 : static_cast<int>(index);
    }
    String substring(size_t first, size_t last) const { return substr(first, last - first); }
    void trim() {
        const auto first = find_first_not_of(" \r\n\t");
        *this = first == npos ? String{} : String(substr(first, find_last_not_of(" \r\n\t") - first + 1));
    }
    void toUpperCase() {
        std::transform(begin(), end(), begin(), [](unsigned char c) { return std::toupper(c); });
    }
};
