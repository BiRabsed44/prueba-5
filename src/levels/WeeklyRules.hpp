#pragma once

// Pure rules (no game code), so every client computes the same result.

#include <algorithm>
#include <cstdint>
#include <vector>

namespace warmup::rules {
    // Weeks since 1969-12-29. Changes exactly on Monday 00:00 UTC.
    // `unixTime` counts seconds in UTC, whatever the device time zone.
    inline int64_t weekIndex(int64_t unixTime) {
        return (unixTime / 86400 + 3) / 7; // 1970-01-01 was a Thursday
    }

    // SplitMix64: same output on every platform, unlike std::hash.
    inline uint64_t mix(uint64_t x) {
        x += 0x9E3779B97F4A7C15ull;
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
        return x ^ (x >> 31);
    }

    inline uint64_t score(int64_t week, int difficulty, int levelID) {
        return mix(mix(mix(static_cast<uint64_t>(week)) ^ static_cast<uint64_t>(difficulty))
            ^ static_cast<uint64_t>(levelID));
    }

    // The order depends only on week, difficulty and IDs, not on server order.
    inline std::vector<int> rankIDs(std::vector<int> ids, int difficulty, int64_t week) {
        std::sort(ids.begin(), ids.end(), [&](int a, int b) {
            auto sa = score(week, difficulty, a), sb = score(week, difficulty, b);
            return sa != sb ? sa < sb : a < b;
        });
        ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
        return ids;
    }

    // First ID the player has not completed, or 0 if there is none.
    template <class Completed>
    int firstNew(std::vector<int> const& ranked, Completed completed) {
        for (int id : ranked) {
            if (!completed(id)) return id;
        }
        return 0;
    }
}
