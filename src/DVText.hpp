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

    // bigFont-ru is a single 128px atlas, unlike the game's multi-resolution fonts.
    inline float bigScale(float scale) {
        return scale * cocos2d::CCDirector::get()->getContentScaleFactor() / 4.f;
    }

    inline geode::Label* label(cocos2d::CCNode* parent, std::string text, float x, float y,
        float size, float width, cocos2d::ccColor3B color, float anchor = .5f) {
        using namespace geode::prelude;
        auto node = Label::create(std::move(text), "chatFont.fnt");
        node->setAnchorPoint({anchor, .5f});
        node->setPosition({x, y});
        node->setColor(color);
        node->setLimitLabelWidth(width, size / 16.f, .01f);
        parent->addChild(node);
        return node;
    }

    inline geode::Label* big(cocos2d::CCNode* parent, std::string text, float x, float y,
        float scale, float width, cocos2d::ccColor3B color = {255,255,255}, float anchor = .5f) {
        using namespace geode::prelude;
        auto font = BitmapFont::load("bigFont-ru.fnt"_spr);
        if (!font) return label(parent, std::move(text), x, y, scale * 28, width, color, anchor);
        auto node = Label::create(std::move(text), font);
        node->setAnchorPoint({anchor, .5f});
        node->setPosition({x, y});
        node->setColor(color);
        node->setLimitLabelWidth(width, bigScale(scale), .01f);
        parent->addChild(node);
        return node;
    }

    class Message : public geode::Popup {
    public:
        static void open(std::string text) {
            using namespace geode::prelude;
            auto popup = new Message();
            if (!popup->init(310.f, 95.f)) {
                delete popup;
                return;
            }
            popup->autorelease();
            popup->setTitle("DV Demonlist");
            label(popup->m_mainLayer, std::move(text), 155, 37, 12, 280, {232, 236, 247});
            popup->show();
        }
    };

    inline void noProfile() {
        Message::open(tr("Игрок не привязал аккаунт GD", "This player hasn't linked a GD account"));
    }
}
