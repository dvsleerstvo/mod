#include "DVSRegionSelectPopup.hpp"
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>

DVSRegionSelectPopup* DVSRegionSelectPopup::create(const std::string& currentRegion, std::function<void(const std::string&)> onSelect) {
    auto ret = new DVSRegionSelectPopup();
    if (ret->init(currentRegion, onSelect)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool DVSRegionSelectPopup::init(const std::string& currentRegion, std::function<void(const std::string&)> onSelect) {
    if (!Popup::init(420.f, 274.f)) return false;

    m_currentRegion = currentRegion;
    m_onSelect = onSelect;
    this->setID("DVSRegionSelectPopup");
    setTitle(dv::tr("Выберите регион", "Select Region"), "bigFont-ru.fnt"_spr, dv::bigScale(.65f));
    m_title->setColor({255, 222, 90});

    constexpr float gridWidth = 388.f, step = 39.f, viewport = 156.f;
    auto const& regions = getDVRegions();
    auto height = std::max(viewport, step * static_cast<float>(regions.size() / 2));
    auto bg = CCScale9Sprite::create("GJ_square02.png");
    bg->setContentSize({gridWidth + 8, viewport + 8});
    bg->setPosition({210, 99});
    bg->setColor(ccBLACK);
    bg->setOpacity(90);
    m_mainLayer->addChild(bg);

    auto scroll = ScrollLayer::create({gridWidth, viewport});
    scroll->setPosition({210, 99});
    m_mainLayer->addChild(scroll);
    scroll->m_contentLayer->setContentHeight(height);
    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    menu->setContentSize({gridWidth, height});
    scroll->m_contentLayer->addChild(menu);
    size_t index = 0;
    for (auto const& region : regions) {
        if (region.code.empty()) {
            createRegionCell(m_buttonMenu, region, {210, 205}, 388);
            continue;
        }
        float x = 97.f + (index % 2) * 194.f;
        float y = height - (index / 2 + .5f) * step;
        createRegionCell(menu, region, {x, y}, 189);
        ++index;
    }
    scroll->scrollToTop();
    return true;
}

void DVSRegionSelectPopup::createRegionCell(CCMenu* menu, const DVRegionInfo& region, CCPoint position, float width) {
    auto const& code = region.code;
    bool active = code == m_currentRegion;
    auto face = NineSlice::create(active ? "region-cell-active.png"_spr : "region-cell-normal.png"_spr);
    face->setContentSize({width, 35});
    auto btn = CCMenuItemExt::createSpriteExtra(face, [this, code](auto) {
        if (m_onSelect) m_onSelect(code);
        onClose(nullptr);
    });
    btn->setID(code.empty() ? "region-reset" : "region-" + code);
    // Keep the native press animation within the grid's five-unit column gap.
    btn->m_scaleMultiplier = 1.02f;
    btn->setPosition(position);
    menu->addChild(btn);
    auto path = getRegionFlagSprite(code);
    if (code.empty()) path = "region-world.png"_spr;
    if (!path.empty()) {
        if (auto icon = CCSprite::create(path.c_str())) {
            float h = code.empty() ? 28.f : 17.f;
            icon->setScale(std::min(28.f / icon->getContentWidth(), h / icon->getContentHeight()));
            if (code.empty()) {
                icon->setPosition({21, 17.5f});
                btn->addChild(icon);
            } else {
                addRegionFlag(btn, icon, {21, 17.5f});
            }
        }
    }
    std::string name = dv::russian() ? region.russianName : region.name;
    auto split = !code.empty() && name.size() > 13 ? name.find(' ') : std::string::npos;
    if (split != std::string::npos) {
        dv::big(btn, name.substr(0, split), 41, 24, .38f, 124, ccWHITE, 0);
        dv::big(btn, name.substr(split + 1), 41, 11, .38f, 124, ccWHITE, 0);
    } else {
        dv::big(btn, name, code.empty() ? width / 2 : 41.f, 17.5f, code.empty() ? .52f : .41f,
            width - 65, ccWHITE, code.empty() ? .5f : 0.f);
    }
    if (active) {
        auto check = CCSprite::createWithSpriteFrameName("GJ_completesIcon_001.png");
        check->setScale(15.f / check->getContentHeight());
        check->setPosition({width - 13, 17.5f});
        btn->addChild(check);
    }
}
