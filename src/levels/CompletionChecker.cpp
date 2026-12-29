#include "CompletionChecker.hpp"

using namespace geode::prelude;

namespace warmup {
    bool isCompleted(int id) {
        if (GameStatsManager::sharedState()->hasCompletedOnlineLevel(id)) return true;
        auto saved = GameLevelManager::sharedState()->getSavedLevel(id);
        return saved && saved->m_normalPercent.value() >= 100;
    }

    bool isCompleted(GJGameLevel* level) {
        if (!level) return false;
        auto id = level->m_levelID.value();

        // The game's completion records (they survive deleting the level).
        auto stats = GameStatsManager::sharedState();
        if (stats->hasCompletedLevel(level) || stats->hasCompletedOnlineLevel(id)) return true;

        // The saved copy of the level. m_practicePercent is deliberately ignored.
        auto saved = GameLevelManager::sharedState()->getSavedLevel(id);
        return saved && saved->m_normalPercent.value() >= 100;
    }
}
