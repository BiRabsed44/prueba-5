#include <Geode/Geode.hpp>
#include <Geode/modify/CreatorLayer.hpp>

#include <algorithm>

#include "ui/WarmupPopup.hpp"

using namespace geode::prelude;

// CreatorLayer is the screen opened by the right main menu button.
class $modify(WarmupCreatorLayer, CreatorLayer) {
    bool init() {
        if (!CreatorLayer::init()) return false;

        auto grid = this->getChildByID("creator-buttons-menu");
        auto reference = grid ? grid->getChildByID("create-button") : nullptr;
        if (!reference) {
            log::warn("Creator buttons not found; WARMUP button not added");
            return true;
        }

        // Free space between the top row of buttons and the top of the screen.
        auto winSize = CCDirector::get()->getWinSize();
        auto top = grid->convertToWorldSpace(reference->getPosition()).y
            + reference->getScaledContentSize().height / 2;
        auto gap = winSize.height - top;

        auto sprite = ButtonSprite::create("WARMUP", "bigFont.fnt", "GJ_button_01.png", 0.8f);
        auto height = sprite->getContentSize().height;
        sprite->setScale(std::min(1.2f, (gap - 8.f) / height));

        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(WarmupCreatorLayer::onWarmup)
        );
        button->setID("warmup-button"_spr);

        // Own menu, so the original buttons keep their size and position.
        auto menu = CCMenu::create();
        menu->setID("warmup-menu"_spr);
        menu->setPosition({ winSize.width / 2, top + gap / 2 });
        menu->addChild(button);
        this->addChild(menu);

        return true;
    }

    void onWarmup(CCObject*) {
        if (auto popup = warmup::WarmupPopup::create()) {
            popup->show();
        }
    }
};
