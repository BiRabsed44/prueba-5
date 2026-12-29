#include "ChallengeStore.hpp"

#include "WeeklyRules.hpp"

#include <Geode/Geode.hpp>

#include <ctime>

using namespace geode::prelude;

namespace warmup {
    namespace {
        std::string slotKey(Difficulty difficulty) {
            return fmt::format("slot-{}-", static_cast<int>(difficulty));
        }
    }

    std::string currentPeriod(bool weekly) {
        auto now = std::time(nullptr);
        if (weekly) {
            return fmt::format("utc-week-{}", rules::weekIndex(static_cast<int64_t>(now)));
        }
        std::tm date = *std::localtime(&now);
        return fmt::format("{}-{}-{}", date.tm_year + 1900, date.tm_mon + 1, date.tm_mday);
    }

    StoredLevel loadLevel(Difficulty difficulty, std::string const& period) {
        auto mod = Mod::get();
        auto key = slotKey(difficulty);
        if (mod->getSavedValue<std::string>(key + "period") != period) return {};
        return {
            mod->getSavedValue<int>(key + "id"),
            mod->getSavedValue<std::string>(key + "name"),
            mod->getSavedValue<std::string>(key + "creator"),
            mod->getSavedValue<bool>(key + "replacement")
        };
    }

    void storeLevel(Difficulty difficulty, std::string const& period, StoredLevel const& level) {
        auto mod = Mod::get();
        auto key = slotKey(difficulty);
        mod->setSavedValue<std::string>(key + "period", period);
        mod->setSavedValue<bool>(key + "replacement", level.replacement);
        mod->setSavedValue<int>(key + "id", level.id);
        mod->setSavedValue<std::string>(key + "name", level.name);
        mod->setSavedValue<std::string>(key + "creator", level.creator);

        // Written now, so it survives if the game is closed abruptly.
        if (mod->saveData().isErr()) log::warn("Could not save the WARMUP levels");
    }
}
