#pragma once

#include "Puzzle.hpp"

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

namespace sky {

class PatternCache {
public:
    static const std::vector<std::array<uint8_t, kMaxN>> &lookup(int n, uint8_t left, uint8_t right);

private:
    struct CacheForN {
        bool generated = false;
        std::array<std::array<std::vector<std::array<uint8_t, kMaxN>>, kMaxN + 1>, kMaxN + 1> table;
    };

    static std::array<std::unique_ptr<CacheForN>, kMaxN + 1> caches_;

    static void ensure(int n);
    static void generate(CacheForN &cache, int n);
    static int visibleCount(const uint8_t *values, int n, bool forward);
};

} // namespace sky
