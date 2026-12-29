#pragma once

#include <Geode/ui/Popup.hpp>

namespace warmup {
    // WARMUP main menu. The close button and the Escape key come from geode::Popup.
    class WarmupPopup : public geode::Popup {
    public:
        static WarmupPopup* create();

    protected:
        bool init();

    private:
        // Order must match the titles in WarmupPopup.cpp.
        enum class Section {
            Daily,
            Weekly,
            NormalFires,
            BlueFires,
            SearchPlayers
        };

        void addChallengePanel(
            float x, char const* title, char const* description,
            char const* buttonText, Section section
        );
        void addSectionButton(
            cocos2d::CCPoint position, char const* text,
            float maxWidth, Section section
        );
        void onSection(cocos2d::CCObject* sender);
        void onLevelTest(cocos2d::CCObject* sender); // temporary
    };
}
