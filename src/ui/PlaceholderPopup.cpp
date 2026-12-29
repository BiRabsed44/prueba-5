#include "PlaceholderPopup.hpp"

#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace warmup {
    PlaceholderPopup* PlaceholderPopup::create(char const* title) {
        auto popup = new PlaceholderPopup();
        if (popup->init(title)) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }

    bool PlaceholderPopup::init(char const* title) {
        if (!Popup::init(260.f, 160.f)) return false;
        this->setTitle(title);

        auto text = CCLabelBMFont::create("Coming soon", "bigFont.fnt");
        text->setScale(0.5f);
        text->setPosition({ 130.f, 70.f });
        m_mainLayer->addChild(text);

        return true;
    }
}
