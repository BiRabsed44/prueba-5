#include "LevelTestPopup.hpp"

#include <Geode/Geode.hpp>

#include <algorithm>

using namespace geode::prelude;

namespace warmup {
    namespace {
        constexpr size_t PER_PAGE = 5;
    }

    LevelTestPopup* LevelTestPopup::create() {
        auto popup = new LevelTestPopup();
        if (popup->init()) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }

    bool LevelTestPopup::init() {
        if (!Popup::init(400.f, 290.f)) return false;
        this->setTitle("LEVEL TEST");

        for (int i = 0; i < 5; ++i) {
            auto difficulty = static_cast<Difficulty>(i);
            auto sprite = ButtonSprite::create(
                difficultyName(difficulty), "bigFont.fnt", "GJ_button_01.png", 0.8f
            );
            sprite->setScale(std::min(0.7f, 72.f / sprite->getContentSize().width));
            auto button = CCMenuItemSpriteExtra::create(
                sprite, this, menu_selector(LevelTestPopup::onDifficulty)
            );
            button->setTag(i);
            button->setPosition({ 44.f + 78.f * i, 238.f });
            m_buttonMenu->addChild(button);
        }

        auto hint = CCLabelBMFont::create("Tap again for other levels", "chatFont.fnt");
        hint->setScale(0.6f);
        hint->setPosition({ 200.f, 24.f });
        m_mainLayer->addChild(hint);

        m_status = CCLabelBMFont::create("Choose a difficulty", "goldFont.fnt");
        m_status->setScale(0.5f);
        m_status->setPosition({ 200.f, 213.f });
        m_mainLayer->addChild(m_status);

        m_rows = CCNode::create();
        m_mainLayer->addChild(m_rows);

        m_fetcher = LevelFetcher::create();
        m_mainLayer->addChild(m_fetcher);

        return true;
    }

    void LevelTestPopup::onDifficulty(CCObject* sender) {
        if (m_fetcher->isBusy()) return;
        auto difficulty = static_cast<Difficulty>(static_cast<CCNode*>(sender)->getTag());

        m_entries.clear();
        this->showRows();
        m_status->setString(fmt::format("Loading {}...", difficultyName(difficulty)).c_str());

        // The fetcher is a child of this popup, so `this` outlives the callback.
        m_fetcher->fetch(difficulty, PER_PAGE, [this, difficulty](auto const& levels, auto const& error) {
            if (!error.empty()) {
                m_status->setString(error.c_str());
                return;
            }
            m_entries = filterLevels(levels, difficulty, PER_PAGE);
            auto eligible = std::count_if(m_entries.begin(), m_entries.end(), [](auto const& entry) {
                return entry.eligible;
            });
            m_status->setString(fmt::format(
                "{}: {} random levels", difficultyName(difficulty), std::min<size_t>(eligible, PER_PAGE)
            ).c_str());
            this->showRows();
        });
    }

    void LevelTestPopup::addText(
        CCNode* parent, std::string const& text, char const* font,
        float x, float y, float anchorX, float maxWidth, float scale
    ) {
        auto label = CCLabelBMFont::create(text.c_str(), font);
        label->limitLabelWidth(maxWidth, scale, 0.1f);
        label->setAnchorPoint({ anchorX, 0.5f });
        label->setPosition({ x, y });
        parent->addChild(label);
    }

    void LevelTestPopup::showRows() {
        m_rows->removeAllChildren();

        for (size_t row = 0; row < PER_PAGE; ++row) {
            if (row >= m_entries.size()) break;

            auto const& entry = m_entries[row];
            GJGameLevel* level = entry.level;
            float y = 186.f - 32.f * row;

            this->addText(m_rows, std::string(level->m_levelName), "bigFont.fnt",
                18.f, y + 6.f, 0.f, 200.f, 0.45f);
            this->addText(m_rows, fmt::format("ID {} - by {}",
                level->m_levelID.value(), std::string(level->m_creatorName)), "chatFont.fnt",
                18.f, y - 8.f, 0.f, 200.f, 0.6f);
            this->addText(m_rows, fmt::format("{} - Completed: {}",
                levelDifficultyName(level), entry.completed ? "Yes" : "No"), "chatFont.fnt",
                382.f, y + 6.f, 1.f, 160.f, 0.6f);
            this->addText(m_rows, fmt::format("Eligible: {} ({})",
                entry.eligible ? "Yes" : "No", entry.note), "chatFont.fnt",
                382.f, y - 8.f, 1.f, 160.f, 0.6f);
        }
    }
}
