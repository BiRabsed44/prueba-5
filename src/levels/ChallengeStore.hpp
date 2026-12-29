#pragma once

#include "Difficulty.hpp"

#include <string>

namespace warmup {
    // The level chosen for one difficulty in the current day or week.
    struct StoredLevel {
        int id = 0; // 0 means nothing stored for this period
        std::string name;
        std::string creator;
        bool replacement = false; // weekly only
    };

    // Daily: today's local date. Weekly: the UTC week.
    std::string currentPeriod(bool weekly);

    StoredLevel loadLevel(Difficulty difficulty, std::string const& period);
    void storeLevel(Difficulty difficulty, std::string const& period, StoredLevel const& level);
}
