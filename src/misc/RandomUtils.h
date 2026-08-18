// =================================================================================
// File: RandomUtils.h
// Description: Utilities for random number generation.
// =================================================================================
#pragma once

#include <algorithm>  // For std::swap
#include <random>
#include <vector>

namespace RandomUtils {
// Thread-local random engine for better randomness in multithreaded contexts (though Curses is
// single-threaded) For general use, a static engine is often fine.
inline std::mt19937 &getThreadLocalEngine() {
    thread_local static std::mt19937 engine(std::random_device{}());
    return engine;
}

// Generate a random integer in [min, max]
inline int getRandomInt(int min, int max) {
    if (min > max) {
        std::swap(min, max);
    }
    std::uniform_int_distribution<int> dist(min, max);
    return dist(getThreadLocalEngine());
}

// Select a random character from a given vector of chars
inline char getRandomChar(const std::vector<char> &chars) {
    if (chars.empty()) {
        return ' ';  // Or throw an exception
    }
    return chars[getRandomInt(0, static_cast<int>(chars.size()) - 1)];
}

}  // namespace RandomUtils