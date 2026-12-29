#include "WarmupPopup.hpp"

#include "ChallengePopup.hpp"
#include "LevelTestPopup.hpp"
#include "PlaceholderPopup.hpp"

#include <Geode/Geode.hpp>

#include <algorithm>

using namespace geode::prelude;

namespace warmup {
    namespace {
        // Same order as WarmupPopup::Section.
        constexpr char const* SECTION_TITLES[] = {
            "DAILY WARMUP",
            "WEEKLY WARMUP",
            "NORMAL FIRES",
            "BLUE FIRES",
            "SEARCH PLAYERS"
        };
    }

    WarmupPopup* WarmupPopup::create() {
        auto popup = new WarmupPopup();
        if (popup->init()) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }

    bool WarmupPopup::init() {
        // 400x280 fits the narrowest (4:3) game window.
        if (!Popup::init(400.f, 280.f)) return false;
        this->setTitle("WARMUP");

        this->addChallengePanel(
            104.f, "DAILY WARMUP", "3 levels\nReward: 1 Normal Fire",
            "START DAILY WARMUP", Section::Daily
        );
        this->addChallengePanel(
            296.f, "WEEKLY WARMUP", "2 levels\nReward: 1 Blue Fire",
            "START WEEKLY WARMUP", Section::Weekly
        );

        auto heading = CCLabelBMFont::create("LEADERBOARDS", "goldFont.fnt");
        heading->setScale(0.7f);
        heading->setPosition({ 200.f, 114.f });
        m_mainLayer->addChild(heading);

        this->addSectionButton({ 118.f, 83.f }, "NORMAL FIRES", 150.f, Section::NormalFires);
        this->addSectionButton({ 282.f, 83.f }, "BLUE FIRES", 150.f, Section::BlueFires);
        this->addSectionButton({ 200.f, 34.f }, "SEARCH PLAYERS", 180.f, Section::SearchPlayers);

        // Temporary testing button (Phase 4).
        auto testSprite = ButtonSprite::create("TEST", "bigFont.fnt", "GJ_button_02.png", 0.8f);
        testSprite->setScale(0.6f);
        auto testButton = CCMenuItemSpriteExtra::create(
            testSprite, this, menu_selector(WarmupPopup::onLevelTest)
        );
        testButton->setPosition({ 362.f, 30.f });
        m_buttonMenu->addChild(testButton);

        return true;
    }

    void WarmupPopup::addChallengePanel(
        float x, char const* title, char const* description,
        char const* buttonText, Section section
    ) {
        auto panel = CCScale9Sprite::create("square02_001.png");
        panel->setContentSize({ 180.f, 112.f });
        panel->setOpacity(75);
        panel->setPosition({ x, 188.f });
        m_mainLayer->addChild(panel);

        auto titleLabel = CCLabelBMFont::create(title, "goldFont.fnt");
        titleLabel->limitLabelWidth(164.f, 0.65f, 0.1f);
        titleLabel->setPosition({ x, 229.f });
        m_mainLayer->addChild(titleLabel);

        auto text = CCLabelBMFont::create(description, "chatFont.fnt");
        text->setAlignment(kCCTextAlignmentCenter);
        text->limitLabelWidth(164.f, 0.7f, 0.1f);
        text->setPosition({ x, 198.f });
        m_mainLayer->addChild(text);

        this->addSectionButton({ x, 154.f }, buttonText, 164.f, section);
    }

    void WarmupPopup::addSectionButton(
        CCPoint position, char const* text, float maxWidth, Section section
    ) {
        auto sprite = ButtonSprite::create(text, "bigFont.fnt", "GJ_button_01.png", 0.8f);
        sprite->setScale(std::min(0.85f, maxWidth / sprite->getContentSize().width));

        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(WarmupPopup::onSection)
        );
        button->setTag(static_cast<int>(section));
        button->setPosition(position);
        m_buttonMenu->addChild(button);
    }

    void WarmupPopup::onLevelTest(CCObject*) {
        if (auto popup = LevelTestPopup::create()) {
            popup->show();
        }
    }

    void WarmupPopup::onSection(CCObject* sender) {
        auto index = static_cast<CCNode*>(sender)->getTag();
        auto title = SECTION_TITLES[index];

        geode::Popup* popup = nullptr;
        switch (static_cast<Section>(index)) {
            case Section::Daily:
                popup = ChallengePopup::create(title, {
                    Difficulty::Hard, Difficulty::EasyDemon, Difficulty::MediumDemon
                }, false);
                break;
            case Section::Weekly:
                popup = ChallengePopup::create(title, {
                    Difficulty::HardDemon, Difficulty::InsaneDemon
                }, true);
                break;
            default:
                popup = PlaceholderPopup::create(title);
                break;
        }
        if (popup) popup->show();
    }
}
