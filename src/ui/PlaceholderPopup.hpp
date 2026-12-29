#pragma once

#include <Geode/ui/Popup.hpp>

namespace warmup {
    // Temporary window for a section that is not implemented yet.
    class PlaceholderPopup : public geode::Popup {
    public:
        static PlaceholderPopup* create(char const* title);

    protected:
        bool init(char const* title);
    };
}
