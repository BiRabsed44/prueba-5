#include "Startup.hpp"

#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace warmup {
    void logStartup() {
        auto mod = Mod::get();
        log::info("{} {} loaded", mod->getName(), mod->getVersion().toVString());
    }
}
