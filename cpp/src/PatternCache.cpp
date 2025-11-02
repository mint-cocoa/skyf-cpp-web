#include "PatternCache.hpp"

#include <algorithm>
#include <stdexcept>

namespace sky {

std::array<std::unique_ptr<PatternCache::CacheForN>, kMaxN + 1> PatternCache::caches_{};

const std::vector<std::array<uint8_t, kMaxN>> &PatternCache::lookup(int n, uint8_t left, uint8_t right) {
    if (n < 1 || n > kMaxN) {
        throw std::runtime_error("invalid board size");
    }
    ensure(n);
    CacheForN &cache = *caches_[n];
    if (left > static_cast<uint8_t>(n) || right > static_cast<uint8_t>(n)) {
        static const std::vector<std::array<uint8_t, kMaxN>> empty;
        return empty;
    }
    return cache.table[left][right];
}

void PatternCache::ensure(int n) {
    if (!caches_[n]) {
        caches_[n] = std::make_unique<CacheForN>();
    }
    CacheForN &cache = *caches_[n];
    if (!cache.generated) {
        generate(cache, n);
        cache.generated = true;
    }
}

void PatternCache::generate(CacheForN &cache, int n) {
    std::vector<uint8_t> perm(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) {
        perm[static_cast<std::size_t>(i)] = static_cast<uint8_t>(i + 1);
    }
    do {
        int left = visibleCount(perm.data(), n, true);
        int right = visibleCount(perm.data(), n, false);
        std::array<uint8_t, kMaxN> stored{};
        for (int i = 0; i < n; ++i) {
            stored[static_cast<std::size_t>(i)] = perm[static_cast<std::size_t>(i)];
        }
        cache.table[left][right].push_back(stored);
    } while (std::next_permutation(perm.begin(), perm.end()));
}

int PatternCache::visibleCount(const uint8_t *values, int n, bool forward) {
    int visible = 0;
    int tallest = 0;
    if (forward) {
        for (int i = 0; i < n; ++i) {
            int val = values[i];
            if (val > tallest) {
                tallest = val;
                ++visible;
            }
        }
    } else {
        for (int i = n - 1; i >= 0; --i) {
            int val = values[i];
            if (val > tallest) {
                tallest = val;
                ++visible;
            }
        }
    }
    return visible;
}

} // namespace sky
