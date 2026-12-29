#pragma once

#include "Difficulty.hpp"

#include <Geode/Geode.hpp>

#include <functional>
#include <string>
#include <vector>

namespace warmup {
    // Downloads level search results through the game's own GameLevelManager.
    // Add it as a child of the window that uses it: it is cleaned up with it.
    class LevelFetcher : public cocos2d::CCNode, public LevelManagerDelegate {
    public:
        using Levels = std::vector<geode::Ref<GJGameLevel>>;
        // `error` is empty on success.
        using Callback = std::function<void(Levels const&, std::string const& error)>;

        static LevelFetcher* create();
        ~LevelFetcher() override;

        bool isBusy() const { return m_busy; }
        void fetch(Difficulty difficulty, size_t wanted, Callback callback);

        // Downloads these result pages in order. All or nothing: on any
        // failure the result is empty, so a partial list is never used.
        void fetchPages(Difficulty difficulty, int firstPage, int count, Callback callback);

        // Downloads one level by its ID.
        void fetchById(int id, Callback callback);

        void onExit() override;

        void loadLevelsFinished(cocos2d::CCArray* levels, char const* key) override;
        void loadLevelsFinished(cocos2d::CCArray* levels, char const* key, int type) override;
        void loadLevelsFailed(char const* key) override;
        void loadLevelsFailed(char const* key, int type) override;

    private:
        void nextPage();
        void retryOrFinish();
        void requestWhenAllowed();
        void sendRequest(float);
        void onTimeout(float);
        void addPage(Levels const& page);
        void finish(std::string const& error);
        void detach();

        geode::Ref<GJSearchObject> m_search;
        std::string m_key;
        Levels m_results;
        Callback m_callback;
        Difficulty m_difficulty = Difficulty::Hard;
        size_t m_wanted = 0;
        std::vector<int> m_pages; // random result pages to try
        size_t m_attempt = 0;
        bool m_busy = false;
        bool m_allPages = false;
        int m_retries = 0;
    };
}
