#pragma once

#include <Geode/Geode.hpp>

namespace warmup {
    // True only for a 100% Normal Mode completion. Reads data, never writes it.
    bool isCompleted(GJGameLevel* level);
    // Same check when only the ID is known.
    bool isCompleted(int id);
}
