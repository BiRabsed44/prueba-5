#include "ChallengePopup.hpp"

#include "levels/CompletionChecker.hpp"
#include "levels/WeeklyRules.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/LevelInfoLayer.hpp>

#include <ctime>
#include <map>

using namespace geode::prelude;

namespace warmup {
    namespace {
        constexpr float WIDTH = 340.f;
        constexpr float ROW_HEIGHT = 64.f;
        constexpr float TEXT_X = 145.f;
        constexpr float TEXT_WIDTH = 230.f;
        // The weekly level comes from search pages 0-4. Do not change these
        // between versions, or players on different versions will differ.
        constexpr int GLOBAL_PAGES = 5;
        constexpr int EXTRA_PAGES = 10; // only when all of those are completed
    }

    ChallengePopup* ChallengePopup::create(
        char const* title, std::vector<Difficulty> difficulties, bool weekly
    ) {
        auto popup = new ChallengePopup();
        if (popup->init(title, std::move(difficulties), weekly)) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }

    float ChallengePopup::rowCenter(size_t index) const {
        return m_height - 72.f - ROW_HEIGHT * index;
    }

    bool ChallengePopup::init(
        char const* title, std::vector<Difficulty> difficulties, bool weekly
    ) {
        m_height = 60.f + ROW_HEIGHT * difficulties.size();
        if (!Popup::init(WIDTH, m_height)) return false;
        this->setTitle(title);
        m_difficulties = std::move(difficulties);
        m_weekly = weekly;
        m_period = currentPeriod(weekly);
        m_week = rules::weekIndex(static_cast<int64_t>(std::time(nullptr)));
        m_chosen.resize(m_difficulties.size());
        m_levels.resize(m_difficulties.size());

        for (size_t i = 0; i < m_difficulties.size(); ++i) {
            float center = this->rowCenter(i);

            auto panel = CCScale9Sprite::create("square02_001.png");
            panel->setContentSize({ 310.f, 58.f });
            panel->setOpacity(75);
            panel->setPosition({ WIDTH / 2, center });
            m_mainLayer->addChild(panel);

            this->addText(difficultyName(m_difficulties[i]), "goldFont.fnt", center + 17.f, 0.55f);
            m_names.push_back(this->addText("Loading...", "bigFont.fnt", center - 2.f, 0.45f));
            m_details.push_back(this->addText(" ", "chatFont.fnt", center - 19.f, 0.6f));
        }

        m_fetcher = LevelFetcher::create();
        m_mainLayer->addChild(m_fetcher);
        this->loadNext();

        return true;
    }

    CCLabelBMFont* ChallengePopup::addText(
        std::string const& text, char const* font, float y, float scale
    ) {
        auto label = CCLabelBMFont::create(text.c_str(), font);
        label->limitLabelWidth(TEXT_WIDTH, scale, 0.1f);
        label->setPosition({ TEXT_X, y });
        m_mainLayer->addChild(label);
        return label;
    }

    void ChallengePopup::setText(CCLabelBMFont* label, std::string const& text, float scale) {
        label->setString(text.c_str());
        label->limitLabelWidth(TEXT_WIDTH, scale, 0.1f);
    }

    void ChallengePopup::showLevel(size_t index, StoredLevel const& level) {
        m_chosen[index] = level;
        this->setText(m_names[index], level.name, 0.45f);
        this->setText(m_details[index], fmt::format("ID {} - by {} - Completed: {}{}",
            level.id, level.creator, isCompleted(level.id) ? "Yes" : "No",
            level.replacement ? " - Replacement" : ""), 0.6f);
    }

    // One difficulty at a time: the game only handles one search listener.
    void ChallengePopup::loadNext() {
        // Levels already chosen for this day or week need no search.
        while (m_index < m_difficulties.size()) {
            auto stored = loadLevel(m_difficulties[m_index], m_period);
            if (stored.id <= 0) break;
            this->showLevel(m_index, stored);
            ++m_index;
        }

        if (m_index >= m_difficulties.size()) {
            this->addPlayButtons();
            return;
        }

        // The fetcher is a child of this popup, so `this` outlives the callback.
        if (m_weekly) {
            this->setText(m_names[m_index], "Loading... (about 10 s)", 0.45f);
            m_fetcher->fetchPages(m_difficulties[m_index], 0, GLOBAL_PAGES,
                [this](auto const& levels, auto const& error) {
                    this->onWeeklyPool(levels, error, false);
                });
            return;
        }

        m_fetcher->fetch(m_difficulties[m_index], 1, [this](auto const& levels, auto const& error) {
            this->showResult(levels, error);
        });
    }

    // Daily only.
    void ChallengePopup::showResult(LevelFetcher::Levels const& levels, std::string const& error) {
        auto entries = filterLevels(levels, m_difficulties[m_index], 1);
        if (!entries.empty() && entries.front().eligible) {
            this->chooseLevel(entries.front().level, false);
        }
        else {
            this->failRow(error.empty() ? "No eligible level found" : error);
        }
    }

    // `extra` is true for the second search, used only to find a replacement.
    void ChallengePopup::onWeeklyPool(
        LevelFetcher::Levels const& levels, std::string const& error, bool extra
    ) {
        auto difficulty = m_difficulties[m_index];
        std::map<int, Ref<GJGameLevel>> byID;
        std::vector<int> ids;
        for (auto const& level : levels) {
            if (!matches(level, difficulty)) continue;
            int id = level->m_levelID.value();
            byID[id] = level;
            ids.push_back(id);
        }
        auto ranked = rules::rankIDs(ids, static_cast<int>(difficulty), m_week);

        if (!extra) {
            if (ranked.empty()) {
                this->failRow(error.empty() ? "No eligible level found" : error);
                return;
            }
            m_global = byID[ranked.front()];
        }
        else if (!error.empty()) {
            this->failRow(error);
            return;
        }

        int globalID = m_global->m_levelID.value();
        if (!extra && !isCompleted(globalID)) {
            this->chooseLevel(m_global, false);
            return;
        }

        int replacement = rules::firstNew(ranked, [](int id) { return isCompleted(id); });
        if (replacement != 0) {
            this->chooseLevel(byID[replacement], true);
        }
        else if (!extra) {
            // Start after this callback has returned.
            this->runAction(CCSequence::create(
                CCDelayTime::create(0.1f),
                CallFuncExt::create([this] {
                    m_fetcher->fetchPages(m_difficulties[m_index], GLOBAL_PAGES, EXTRA_PAGES,
                        [this](auto const& levels, auto const& error) {
                            this->onWeeklyPool(levels, error, true);
                        });
                }),
                nullptr
            ));
        }
        else {
            // No uncompleted level left: keep the shared one.
            this->chooseLevel(m_global, false);
        }
    }

    void ChallengePopup::chooseLevel(GJGameLevel* level, bool replacement) {
        StoredLevel chosen {
            level->m_levelID.value(),
            std::string(level->m_levelName),
            std::string(level->m_creatorName),
            replacement
        };
        storeLevel(m_difficulties[m_index], m_period, chosen);
        m_levels[m_index] = level;
        this->showLevel(m_index, chosen);
        this->continueLater();
    }

    void ChallengePopup::failRow(std::string const& message) {
        // Nothing is stored, so it is tried again next time.
        this->setText(m_names[m_index], message, 0.45f);
        this->continueLater();
    }

    // Starts the next row after the current callback has returned.
    void ChallengePopup::continueLater() {
        ++m_index;
        this->runAction(CCSequence::create(
            CCDelayTime::create(0.1f),
            CCCallFunc::create(this, callfunc_selector(ChallengePopup::loadNext)),
            nullptr
        ));
    }

    // Added once every row has finished, so leaving cannot cut a search short.
    void ChallengePopup::addPlayButtons() {
        for (size_t i = 0; i < m_chosen.size(); ++i) {
            if (m_chosen[i].id <= 0) continue;

            auto sprite = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png");
            sprite->setScale(38.f / sprite->getContentSize().height);
            auto button = CCMenuItemSpriteExtra::create(
                sprite, this, menu_selector(ChallengePopup::onPlay)
            );
            button->setTag(static_cast<int>(i));
            button->setPosition({ 294.f, this->rowCenter(i) });
            m_buttonMenu->addChild(button);
        }
    }

    void ChallengePopup::onPlay(CCObject* sender) {
        if (m_fetcher->isBusy()) return;
        auto index = static_cast<size_t>(static_cast<CCNode*>(sender)->getTag());
        int id = m_chosen[index].id;

        // Prefer the player's saved copy, which keeps their progress.
        if (auto saved = GameLevelManager::sharedState()->getSavedLevel(id)) {
            this->openLevel(saved);
            return;
        }
        if (m_levels[index]) {
            this->openLevel(m_levels[index]);
            return;
        }

        m_fetcher->fetchById(id, [this, index, id](auto const& levels, auto const& error) {
            for (auto const& level : levels) {
                if (level->m_levelID.value() == id) {
                    m_levels[index] = level;
                    this->openLevel(level);
                    return;
                }
            }
            this->setText(m_details[index], "Could not open the level, try again", 0.6f);
        });
    }

    void ChallengePopup::openLevel(GJGameLevel* level) {
        CCDirector::get()->pushScene(
            CCTransitionFade::create(0.5f, LevelInfoLayer::scene(level, false))
        );
    }
}
