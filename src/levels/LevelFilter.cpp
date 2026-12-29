#include "LevelFilter.hpp"

#include "CompletionChecker.hpp"

using namespace geode::prelude;

namespace warmup {
    std::string levelDifficultyName(GJGameLevel* level) {
        if (level->m_demon.value() > 0) {
            switch (level->m_demonDifficulty) {
                case 3: return "Easy Demon";
                case 4: return "Medium Demon";
                case 5: return "Insane Demon";
                case 6: return "Extreme Demon";
                default: return "Hard Demon";
            }
        }
        if (level->m_autoLevel) return "Auto";
        switch (level->getAverageDifficulty()) {
            case 1: return "Easy";
            case 2: return "Normal";
            case 3: return "Hard";
            case 4: return "Harder";
            case 5: return "Insane";
            default: return "N/A";
        }
    }

    bool matches(GJGameLevel* level, Difficulty difficulty) {
        return level
            && level->m_stars.value() > 0
            && !level->isPlatformer()
            && levelDifficultyName(level) == difficultyName(difficulty);
    }

    std::vector<LevelEntry> filterLevels(
        std::vector<Ref<GJGameLevel>> const& levels,
        Difficulty difficulty, size_t wanted
    ) {
        std::vector<LevelEntry> fresh, done, rejected;

        for (auto const& ref : levels) {
            GJGameLevel* level = ref;
            LevelEntry entry { ref, isCompleted(level), false, "" };

            if (matches(level, difficulty)) {
                (entry.completed ? done : fresh).push_back(entry);
                continue;
            }
            if (level->m_stars.value() <= 0) entry.note = "unrated";
            else if (level->isPlatformer()) entry.note = "platformer";
            else entry.note = "wrong difficulty";
            rejected.push_back(entry);
        }

        for (auto& entry : fresh) {
            entry.eligible = true;
            entry.note = "new";
        }
        size_t total = fresh.size();
        for (auto& entry : done) {
            entry.eligible = total < wanted;
            entry.note = entry.eligible ? "backup" : "not needed";
            if (entry.eligible) ++total;
        }

        fresh.insert(fresh.end(), done.begin(), done.end());
        fresh.insert(fresh.end(), rejected.begin(), rejected.end());
        return fresh;
    }
}
