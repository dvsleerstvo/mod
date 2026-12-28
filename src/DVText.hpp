#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Label.hpp>
#include <Geode/ui/Popup.hpp>

namespace dv {
    inline bool russian() {
        return geode::Mod::get()->getSettingValue<std::string>("language") == "RU";
    }

    inline const char* tr(const char* ru, const char* en) {
        return russian() ? ru : en;
    }

    // The atlas is a file, not a resolution-dependent game sprite.
    inline float fontScale(float size) {
        return size * cocos2d::CCDirector::get()->getContentScaleFactor() / 48.f;
    }

    inline geode::Label* label(cocos2d::CCNode* parent, std::string text, float x, float y,
        float size, float width, cocos2d::ccColor3B color, float anchor = .5f) {
        using namespace geode::prelude;
        auto node = Label::create(std::move(text), "dv-ui.fnt"_spr);
        node->setAnchorPoint({anchor, .5f});
        node->setPosition({x, y});
        node->setColor(color);
        node->setLimitLabelWidth(width, fontScale(size), .01f);
        parent->addChild(node);
        return node;
    }

    // Stock GD alerts use fonts that cannot display the Russian messages.
    class Message : public geode::Popup {
    public:
        static void open(std::string text) {
            using namespace geode::prelude;
            auto popup = new Message();
            if (!popup->init(310.f, 95.f, "dv-panel.png"_spr)) {
                delete popup;
                return;
            }
            popup->autorelease();
            popup->m_bgSprite->setColor({19, 25, 39});
            label(popup->m_mainLayer, "DV Demonlist", 155, 68, 15, 265, {255, 202, 86});
            label(popup->m_mainLayer, std::move(text), 155, 37, 12, 280, {232, 236, 247});
            popup->show();
        }
    };

    inline void noProfile() {
        Message::open(tr("Игрок не привязал аккаунт GD", "This player hasn't linked a GD account"));
    }
}
