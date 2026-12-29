#pragma once

namespace warmup {
    enum class Difficulty { Hard, EasyDemon, MediumDemon, HardDemon, InsaneDemon };

    inline char const* difficultyName(Difficulty difficulty) {
        switch (difficulty) {
            case Difficulty::Hard: return "Hard";
            case Difficulty::EasyDemon: return "Easy Demon";
            case Difficulty::MediumDemon: return "Medium Demon";
            case Difficulty::HardDemon: return "Hard Demon";
            case Difficulty::InsaneDemon: return "Insane Demon";
        }
        return "Unknown";
    }
}
