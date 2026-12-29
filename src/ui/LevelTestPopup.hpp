#pragma once

#include "levels/LevelFetcher.hpp"
#include "levels/LevelFilter.hpp"

#include <Geode/ui/Popup.hpp>

namespace warmup {
    // Temporary window to test level retrieval and filtering.
    class LevelTestPopup : public geode::Popup {
    public:
        static LevelTestPopup* create();

    protected:
        bool init();

    private:
        void onDifficulty(cocos2d::CCObject* sender);
        void showRows();
        void addText(
            cocos2d::CCNode* parent, std::string const& text, char const* font,
            float x, float y, float anchorX, float maxWidth, float scale
        );

        LevelFetcher* m_fetcher = nullptr; // child node
        cocos2d::CCNode* m_rows = nullptr; // child node
        cocos2d::CCLabelBMFont* m_status = nullptr; // child node
        std::vector<LevelEntry> m_entries;
    };
}
