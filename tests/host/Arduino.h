#pragma once
#include <chrono>
#include <cstdint>
#include <cstring>
#include <string>

class String : public std::string {
public:
    using std::string::string;
};
inline uint32_t millis() {
    using namespace std::chrono;
    static const auto start = steady_clock::now();
    return duration_cast<milliseconds>(steady_clock::now() - start).count();
}
