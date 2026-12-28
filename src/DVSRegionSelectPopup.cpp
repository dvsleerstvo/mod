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
    if (!Popup::init(360.f, 250.f)) return false;

    m_currentRegion = currentRegion;
    m_onSelect = onSelect;
    this->setID("DVSRegionSelectPopup");
    setTitle(dv::tr("Выберите регион", "Select Region"), "bigFont-ru.fnt"_spr, dv::bigScale(.65f));
    m_title->setColor({255, 222, 90});

    auto winSize = m_size;

    m_buttonMenu->setZOrder(10);

    auto listBg = CCScale9Sprite::create("GJ_square02.png");
    listBg->setContentSize({330.f, 180.f});
    listBg->setPosition({winSize.width / 2.f, winSize.height / 2.f - 15.f});
    listBg->setColor({0, 0, 0});
    listBg->setOpacity(90);
    m_mainLayer->addChild(listBg);

    m_scrollLayer = ScrollLayer::create({320.f, 170.f});
    m_scrollLayer->setPosition({winSize.width / 2.f, winSize.height / 2.f - 15.f});

    m_scrollLayer->m_contentLayer->setLayout(
        ColumnLayout::create()
            ->setAxisReverse(true)
            ->setAxisAlignment(AxisAlignment::End)
            ->setAutoGrowAxis(true)
            ->setGap(3.f)
    );
    m_mainLayer->addChild(m_scrollLayer);

    for (const auto& reg : getDVRegions()) {
        createRegionCell(reg.code, dv::russian() ? reg.russianName : reg.name, getRegionFlagSprite(reg.code));
    }

    m_scrollLayer->m_contentLayer->updateLayout();
    m_scrollLayer->scrollToTop();

    return true;
}

void DVSRegionSelectPopup::createRegionCell(const std::string& code, const std::string& name, const std::string& flagSprite) {
    auto cell = CCNode::create();
    cell->setContentSize({300.f, 30.f});

    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    menu->setContentSize({300.f, 30.f});
    cell->addChild(menu);

    bool isCurrent = (code == m_currentRegion);

    auto btnBg = CCScale9Sprite::create("GJ_square01.png");
    btnBg->setContentSize({300.f, 30.f});
    if (isCurrent) {
        btnBg->setColor({194, 114, 62});
        btnBg->setOpacity(220);
    } else {
        btnBg->setColor({40, 40, 40});
        btnBg->setOpacity(160);
    }

    auto btn = CCMenuItemExt::createSpriteExtra(btnBg, [this, code](auto) {
        if (m_onSelect) {
            m_onSelect(code);
        }
        this->onClose(nullptr);
    });
    btn->setPosition({150.f, 15.f});
    menu->addChild(btn);

    float currentX = 14.f;

    if (code.empty()) {
        auto globe = CCSprite::createWithSpriteFrameName("geode.loader/globe.png");
        if (globe) {
            globe->setScale(17.f / globe->getContentHeight());
            globe->setPosition({currentX + 8.f, 15.f});
            btn->addChild(globe);
            currentX += 24.f;
        }
    } else if (!flagSprite.empty()) {
        auto flag = CCSprite::create(flagSprite.c_str());
        if (flag) {
            float targetH = 16.f;
            flag->setScale(targetH / flag->getContentHeight());
            float flagW = flag->getContentWidth() * flag->getScale();
            flag->setPosition({currentX + flagW / 2.f, 15.f});
            btn->addChild(flag);
            currentX += flagW + 8.f;
        }
    }

    dv::big(btn, name, currentX, 15, .43f, 230, isCurrent ? ccWHITE : ccColor3B{220,220,220}, 0);

    if (isCurrent) {
        auto check = CCSprite::createWithSpriteFrameName("GJ_completesIcon_001.png");
        if (check) {
            check->setScale(0.6f);
            check->setPosition({300.f, 15.f});
            btn->addChild(check);
        }
    }

    m_scrollLayer->m_contentLayer->addChild(cell);
}
