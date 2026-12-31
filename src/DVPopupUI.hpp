#pragma once

#include "DVText.hpp"
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/utils/web.hpp>

namespace dv::popup {
    using namespace geode::prelude;
    using dv::big;
    using dv::label;
    using dv::tr;
    constexpr ccColor3B gold{255, 220, 60}, green{120, 255, 100}, blue{100, 235, 255};
    constexpr float rowHeight = 28.f;
    constexpr float listWidth = 370.f;
    constexpr float listHeight = 112.f;

    inline CCSprite* icon(CCNode* parent, const char* frame, float x, float y, float height) {
        auto sprite = CCSprite::createWithSpriteFrameName(frame);
        sprite->setScale(height / sprite->getContentHeight());
        sprite->setPosition({x, y});
        parent->addChild(sprite);
        return sprite;
    }

    inline CCMenuItemSpriteExtra* button(CCMenu* menu, CCNode* image, const char* id, float x, float y, auto callback) {
        auto btn = CCMenuItemExt::createSpriteExtra(image, std::move(callback));
        btn->m_scaleMultiplier = 1.02f;
        btn->setID(id);
        btn->setPosition({x, y});
        menu->addChild(btn);
        return btn;
    }

    inline void videoButton(CCMenu* menu, const matjson::Value& url, const char* id, float x, float y) {
        auto video = url.asString().unwrapOr("");
        if (!video.starts_with("https://") && !video.starts_with("http://")) return;
        auto yt = CCSprite::createWithSpriteFrameName("gj_ytIcon_001.png");
        yt->setScale(17.f / yt->getContentHeight());
        button(menu, yt, id, x, y, [video](auto) { web::openLinkInBrowser(video); });
    }

    inline CCNode* rankBadge(int pc, int mobile) {
        auto badge = CCNode::create();
        badge->setContentSize({104, 28});
        auto cup = CCSprite::create("top.png"_spr);
        cup->setScale(25.f / cup->getContentHeight());
        cup->setPosition({15, 14});
        badge->addChild(cup);
        bool both = pc > 0 && mobile > 0;
        auto line = [=](bool phone, int rank) {
            auto device = phone ? tr("Мобайл", "Mobile") : tr("ПК", "PC");
            float y = both ? (phone ? 7.f : 21.f) : 14.f;
            auto text = big(badge, fmt::format("{} {}", device, rank), 33, y,
                            both ? .40f : .48f, 70, gold, 0);
            text->setID(phone ? "dvs-rank-mobile-label" : "dvs-rank-label");
        };
        if (pc > 0) line(false, pc);
        if (mobile > 0) line(true, mobile);
        if (pc <= 0 && mobile <= 0) big(badge, "DV", 33, 14, .55f, 70, gold, 0);
        return badge;
    }

    inline ButtonSprite* caption(const char* text, int width, const char* bg = "GJ_button_01.png") {
        auto spr = ButtonSprite::create(text, width, true, "bigFont-ru.fnt"_spr, bg, 30, dv::bigScale(.55f));
        spr->setScale(.75f);
        return spr;
    }

    // Decimal fields from the API can be JSON strings as well as numbers.
    inline double number(const matjson::Value& value, double fallback = 0) {
        if (value.isNumber()) return value.asDouble().unwrapOr(fallback);
        if (value.isString()) return numFromString<double>(value.asString().unwrapOr("")).unwrapOr(fallback);
        return fallback;
    }

    inline std::string decimal(double value) {
        if (value < 0) return "-";
        auto text = fmt::format("{:.1f}", value);
        if (dv::russian()) std::replace(text.begin(), text.end(), '.', ',');
        return text;
    }

    inline ccColor3B ratingColor(double rating) {
        if (rating < 0) return ccWHITE;
        if (rating < 5) return {255, 125, 125};
        return rating < 7.5 ? gold : green;
    }
}
