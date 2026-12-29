#include <Geode/Geode.hpp>
#include <Geode/loader/ModEvent.hpp>

#include "core/Startup.hpp"

$on_mod(Loaded) {
    warmup::logStartup();
}
