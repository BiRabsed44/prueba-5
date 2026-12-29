#pragma once

#include "levels/ChallengeStore.hpp"
#include "levels/LevelFetcher.hpp"
#include "levels/LevelFilter.hpp"

#include <Geode/ui/Popup.hpp>

#include <vector>

namespace warmup {
    // One level per difficulty, kept for the whole day or week.
    class ChallengePopup : public geode::Popup {
    public:
        static ChallengePopup* create(
            char const* title, std::vector<Difficulty> difficulties, bool weekly
        );

    protected:
        bool init(char const* title, std::vector<Difficulty> difficulties, bool weekly);

    private:
        void loadNext();
        void showResult(LevelFetcher::Levels const& levels, std::string const& error);
        void showLevel(size_t index, StoredLevel const& level);
        void onWeeklyPool(LevelFetcher::Levels const& levels, std::string const& error, bool extra);
        void chooseLevel(GJGameLevel* level, bool replacement);
        void failRow(std::string const& message);
        void continueLater();
        void addPlayButtons();
        void onPlay(cocos2d::CCObject* sender);
        void openLevel(GJGameLevel* level);
        void setText(cocos2d::CCLabelBMFont* label, std::string const& text, float scale);
        cocos2d::CCLabelBMFont* addText(
            std::string const& text, char const* font, float y, float scale
        );
        float rowCenter(size_t index) const;

        std::vector<Difficulty> m_difficulties;
        std::vector<cocos2d::CCLabelBMFont*> m_names; // children of m_mainLayer
        std::vector<cocos2d::CCLabelBMFont*> m_details; // children of m_mainLayer
        std::vector<StoredLevel> m_chosen;
        std::vector<geode::Ref<GJGameLevel>> m_levels; // downloaded this time
        LevelFetcher* m_fetcher = nullptr; // child of m_mainLayer
        size_t m_index = 0;
        float m_height = 0.f;
        bool m_weekly = false;
        std::string m_period; // fixed while this window is open
        int64_t m_week = 0;
        geode::Ref<GJGameLevel> m_global; // this week's shared level for the current row
    };
}
