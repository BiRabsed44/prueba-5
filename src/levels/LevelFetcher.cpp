#include "LevelFetcher.hpp"

#include "CompletionChecker.hpp"
#include "LevelFilter.hpp"

#include <algorithm>
#include <chrono>
#include <random>
#include <unordered_map>

using namespace geode::prelude;

namespace warmup {
    namespace {
        using Clock = std::chrono::steady_clock;

        constexpr int RANDOM_PAGES = 40; // pages 0-39 of the search
        constexpr float REQUEST_GAP = 2.f;   // seconds between server requests
        constexpr float TIMEOUT = 15.f;
        constexpr auto CACHE_TIME = std::chrono::minutes(5);

        struct CachedPage {
            LevelFetcher::Levels levels;
            Clock::time_point time;
        };

        // Never destroyed, so no game objects are released while the game exits.
        std::unordered_map<std::string, CachedPage>& pageCache() {
            static auto cache = new std::unordered_map<std::string, CachedPage>();
            return *cache;
        }

        Clock::time_point s_lastRequest;

        std::mt19937& randomEngine() {
            static std::mt19937 engine { std::random_device {}() };
            return engine;
        }
    }

    LevelFetcher* LevelFetcher::create() {
        auto fetcher = new LevelFetcher();
        if (fetcher->init()) {
            fetcher->autorelease();
            return fetcher;
        }
        delete fetcher;
        return nullptr;
    }

    LevelFetcher::~LevelFetcher() {
        this->detach();
    }

    void LevelFetcher::onExit() {
        this->detach();
        CCNode::onExit();
    }

    void LevelFetcher::detach() {
        auto manager = GameLevelManager::sharedState();
        if (manager->m_levelManagerDelegate == this) {
            manager->m_levelManagerDelegate = nullptr;
        }
    }

    void LevelFetcher::fetch(Difficulty difficulty, size_t wanted, Callback callback) {
        if (m_busy) return;
        m_busy = true;
        m_allPages = false;
        m_difficulty = difficulty;
        m_wanted = wanted;
        m_callback = std::move(callback);
        m_results.clear();
        m_attempt = 0;

        // Two different random pages, then page 0 as a safe fallback.
        std::uniform_int_distribution<int> pick(1, RANDOM_PAGES - 1);
        int first = pick(randomEngine());
        int second = pick(randomEngine());
        while (second == first) second = pick(randomEngine());
        m_pages = { first, second, 0 };

        this->nextPage();
    }

    void LevelFetcher::nextPage() {
        auto search = GJSearchObject::create(SearchType::Search);
        search->m_page = m_pages[m_attempt];
        search->m_starFilter = true;
        search->m_length = "0,1,2,3,4"; // every length except Platformer (5)
        if (m_difficulty == Difficulty::Hard) {
            search->m_difficulty = "3";
        }
        else {
            search->m_difficulty = "-2"; // demon
            // Easy Demon = 1 ... Insane Demon = 4
            search->m_demonFilter = static_cast<GJDifficulty>(static_cast<int>(m_difficulty));
        }
        m_search = search;
        m_key = search->getKey();

        auto cached = pageCache().find(m_key);
        if (cached != pageCache().end() && Clock::now() - cached->second.time < CACHE_TIME) {
            auto levels = cached->second.levels;
            this->addPage(levels);
            return;
        }

        this->requestWhenAllowed();
    }

    void LevelFetcher::requestWhenAllowed() {
        auto elapsed = std::chrono::duration<float>(Clock::now() - s_lastRequest).count();
        if (elapsed < REQUEST_GAP) {
            this->scheduleOnce(schedule_selector(LevelFetcher::sendRequest), REQUEST_GAP - elapsed);
        }
        else {
            this->sendRequest(0.f);
        }
    }

    void LevelFetcher::fetchPages(
        Difficulty difficulty, int firstPage, int count, Callback callback
    ) {
        if (m_busy) return;
        m_busy = true;
        m_allPages = true;
        m_difficulty = difficulty;
        m_callback = std::move(callback);
        m_results.clear();
        m_pages.clear();
        for (int i = 0; i < count; ++i) m_pages.push_back(firstPage + i);
        m_attempt = 0;
        m_retries = 0;
        this->nextPage();
    }

    void LevelFetcher::fetchById(int id, Callback callback) {
        if (m_busy) return;
        m_busy = true;
        m_allPages = false;
        m_callback = std::move(callback);
        m_results.clear();
        m_pages.clear(); // no retries
        m_attempt = 0;
        m_wanted = 0;
        m_search = GJSearchObject::create(SearchType::Search, std::to_string(id));
        m_key = m_search->getKey();
        this->requestWhenAllowed();
    }

    void LevelFetcher::sendRequest(float) {
        s_lastRequest = Clock::now();
        this->scheduleOnce(schedule_selector(LevelFetcher::onTimeout), TIMEOUT);

        auto manager = GameLevelManager::sharedState();
        manager->m_levelManagerDelegate = this;
        manager->getOnlineLevels(m_search);
    }

    void LevelFetcher::loadLevelsFinished(CCArray* levels, char const* key) {
        if (!m_busy || !key || m_key != key) return;
        this->unschedule(schedule_selector(LevelFetcher::onTimeout));
        this->detach();

        Levels page;
        if (levels) {
            for (auto level : CCArrayExt<GJGameLevel*>(levels)) {
                page.emplace_back(level);
            }
        }
        if (!page.empty()) pageCache()[m_key] = { page, Clock::now() };
        this->addPage(page);
    }

    void LevelFetcher::loadLevelsFinished(CCArray* levels, char const* key, int) {
        this->loadLevelsFinished(levels, key);
    }

    void LevelFetcher::loadLevelsFailed(char const* key) {
        if (!m_busy || !key || m_key != key) return;
        this->unschedule(schedule_selector(LevelFetcher::onTimeout));
        this->detach();
        this->retryOrFinish();
    }

    void LevelFetcher::loadLevelsFailed(char const* key, int) {
        this->loadLevelsFailed(key);
    }

    void LevelFetcher::onTimeout(float) {
        this->detach();
        this->finish("The server did not answer in time");
    }

    void LevelFetcher::addPage(Levels const& page) {
        for (auto const& level : page) m_results.push_back(level);

        if (m_allPages) {
            m_retries = 0;
            if (++m_attempt < m_pages.size()) this->nextPage();
            else this->finish("");
            return;
        }

        auto fresh = std::count_if(m_results.begin(), m_results.end(), [this](auto const& level) {
            return matches(level, m_difficulty) && !isCompleted(level);
        });

        if (static_cast<size_t>(fresh) < m_wanted) {
            this->retryOrFinish();
        }
        else {
            this->finish("");
        }
    }

    void LevelFetcher::retryOrFinish() {
        if (m_allPages) {
            // Retry the same page; skipping one would change the weekly pick.
            if (++m_retries <= 2) this->nextPage();
            else this->finish("No results or network error");
            return;
        }
        if (++m_attempt < m_pages.size()) {
            this->nextPage();
        }
        else {
            this->finish("No results or network error");
        }
    }

    void LevelFetcher::finish(std::string const& error) {
        m_busy = false;
        if (m_allPages && !error.empty()) m_results.clear();
        // New random order every time.
        std::shuffle(m_results.begin(), m_results.end(), randomEngine());
        // Levels from earlier pages are still usable if a later page failed.
        if (m_callback) m_callback(m_results, m_results.empty() ? error : "");
    }
}
