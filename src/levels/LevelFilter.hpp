#pragma once

#include "Difficulty.hpp"

#include <Geode/Geode.hpp>

#include <string>
#include <vector>

namespace warmup {
    struct LevelEntry {
        geode::Ref<GJGameLevel> level;
        bool completed = false;
        bool eligible = false;
        std::string note;
    };

    // True if the level is rated, Classic and of exactly this difficulty.
    bool matches(GJGameLevel* level, Difficulty difficulty);

    std::string levelDifficultyName(GJGameLevel* level);

    // Order: uncompleted eligible, completed backups, completed not needed, rejected.
    // Completed levels are eligible only to reach `wanted`.
    std::vector<LevelEntry> filterLevels(
        std::vector<geode::Ref<GJGameLevel>> const& levels,
        Difficulty difficulty, size_t wanted
    );
}
