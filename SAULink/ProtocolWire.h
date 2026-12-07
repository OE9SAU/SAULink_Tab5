#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

namespace wire {
using Bytes = std::vector<uint8_t>;
inline void be(Bytes& out, uint32_t value, unsigned width) {
    while (width) out.push_back(value >> (--width * 8));
}
inline void le(Bytes& out, uint32_t value, unsigned width = 4) {
    for (unsigned i = 0; i < width; ++i) out.push_back(value >> (i * 8));
}
inline uint32_t number(const uint8_t* data, unsigned width, bool little = false) {
    uint32_t result = 0;
    for (unsigned i = 0; i < width; ++i)
        result = (result << 8) | data[little ? width - 1 - i : i];
    return result;
}
inline void blob(Bytes& out, const uint8_t* data, size_t size) {
    be(out, size, 2);
    out.insert(out.end(), data, data + size);
}
inline void string(Bytes& out, const std::string& value) {
    blob(out, reinterpret_cast<const uint8_t*>(value.data()), value.size());
}
inline Bytes tcp(uint32_t type, const Bytes& body, bool remote) {
    Bytes out;
    out.reserve(8 + body.size());
    if (remote) {
        le(out, type);
        le(out, 8 + body.size());
    } else {
        be(out, 2 + body.size(), 4);
        be(out, type, 2);
    }
    out.insert(out.end(), body.begin(), body.end());
    return out;
}
class Reader {
    const uint8_t* cursor;
    size_t remaining;
public:
    bool ok = true;
    Reader(const uint8_t* data, size_t size) : cursor(data), remaining(size) {}
    const uint8_t* take(size_t count) {
        if (count > remaining) { ok = false; return nullptr; }
        const auto* data = cursor;
        cursor += count;
        remaining -= count;
        return data;
    }
    uint32_t get(unsigned width, bool little = false) {
        const auto* data = take(width);
        return data ? number(data, width, little) : 0;
    }
    std::string str() {
        auto size = get(2);
        auto data = take(size);
        return data ? std::string(reinterpret_cast<const char*>(data), size) : std::string{};
    }
    bool done() const { return ok && !remaining; }
};
}
