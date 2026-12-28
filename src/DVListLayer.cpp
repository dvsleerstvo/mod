#include "DVListLayer.hpp"
#include "DVSRegionSelectPopup.hpp"

// Vanilla dialogs create BMFont labels with a Latin-only font.
static void translateTitle(CCNode* root, std::string_view original, const char* text) {
    if (!dv::russian()) return;
    auto title = findFirstChildRecursive<CCLabelBMFont>(root, [original](auto label) {
        return original == label->getString();
    });
    if (title) {
        title->setFntFile("bigFont-ru.fnt"_spr);
        title->setString(text);
        title->limitLabelWidth(190, dv::bigScale(.67f), .05f);
        title->setColor({255, 202, 87});
    }
}

DVSListLayer* DVSListLayer::create() {
    auto ret = new DVSListLayer();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

CCScene* DVSListLayer::scene() {
    auto ret = CCScene::create();
    ret->addChild(DVSListLayer::create());
    return ret;
}

bool DVSListLayer::init() {
    if (!CCLayer::init()) return false;

    setID("DVSListLayer");
    auto winSize = CCDirector::get()->getWinSize();

    auto bg = CCSprite::create("GJ_gradientBG.png");
    auto bgSize = bg->getTextureRect().size;
    bg->setAnchorPoint({ 0.5f, 0.5f });
    bg->setScaleX(winSize.width / bgSize.width);
    bg->setScaleY(winSize.height / bgSize.height);
    bg->setPosition({ winSize.width / 2, winSize.height / 2 });
    bg->setColor({ 30, 30, 30 });
    bg->setZOrder(0);
    addChild(bg);

    m_levelsCountLabel = dv::label(this, "", winSize.width - 7, winSize.height - 10, 11, 140, {255, 202, 87}, 1);

    m_levelList = GJListLayer::create(nullptr, "DV List", { 0, 0, 0, 180 }, 356.0f, 220.0f, 0);
    translateTitle(m_levelList, "DV List", "Лист DV");
    m_levelList->setPosition(winSize / 2.0f - m_levelList->getContentSize() / 2.0f);
    m_levelList->setColor({ 194, 114, 62 });
    addChild(m_levelList, 5);

    m_searchBarMenu = CCMenu::create();
    m_searchBarMenu->setContentSize({ 356.0f, 30.0f });
    m_searchBarMenu->setPosition({ 0.0f, 190.0f });
    m_levelList->addChild(m_searchBarMenu);

    auto searchBarBG = CCLayerColor::create({ 194, 114, 62, 255 }, 356.0f, 30.0f);
    m_searchBarMenu->addChild(searchBarBG);

    m_searchBar = TextInput::create(420.0f, dv::tr("Название уровня или ID", "Level name or ID"), "bigFont-ru.fnt"_spr);
    m_searchBar->setFontScale(dv::bigScale(.54f));
    m_searchBar->setPlaceholderScale(dv::bigScale(.5f));
    m_searchBar->setMaxCharCount(35);
    m_searchBar->setPosition({ 165.0f, 15.0f });
    m_searchBar->setScale(0.75f);
    m_searchBarMenu->addChild(m_searchBar);

    auto searchBtn = CCMenuItemExt::createSpriteExtraWithFrameName("gj_findBtn_001.png", 0.7f, [this](auto) { search(); });
    searchBtn->setPosition({ m_searchBarMenu->getContentWidth() - searchBtn->getContentWidth() * searchBtn->getScaleX() / 2.0f - 6.0f, 15.0f});
    m_searchBarMenu->addChild(searchBtn);

    auto btnsMenu = CCMenu::create();
    btnsMenu->setPosition({ 0.0f, 0.0f });
    addChild(btnsMenu, 10);

    m_backButton = CCMenuItemExt::createSpriteExtraWithFrameName("GJ_arrow_01_001.png", 1.0f, [this](auto) {
        CCDirector::get()->popSceneWithTransition(0.5f, kPopTransitionFade);
    });
    m_backButton->setPosition({ 25.0f, winSize.height - 25.0f });
    btnsMenu->addChild(m_backButton);

    m_regionButton = CCMenuItemSpriteExtra::create(
        createRegionButtonSprite(),
        this,
        menu_selector(DVSListLayer::onRegionSelect)
    );
    m_regionButton->setPosition({ 25.0f, 25.0f });
    m_regionButton->setID("dvs-region");
    btnsMenu->addChild(m_regionButton);

    m_leftButton = CCMenuItemExt::createSpriteExtraWithFrameName("GJ_arrow_03_001.png", 1.0f, [this](auto) { page(m_page - 1); });
    m_leftButton->setPosition({ 24.0f, winSize.height / 2.0f });
    btnsMenu->addChild(m_leftButton);

    auto rightBtnSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
    rightBtnSpr->setFlipX(true);
    m_rightButton = CCMenuItemExt::createSpriteExtra(rightBtnSpr, [this](auto) { page(m_page + 1); });
    m_rightButton->setPosition({ winSize.width - 24.0f, winSize.height / 2.0f });
    btnsMenu->addChild(m_rightButton);

    auto refreshBtnSpr = CCSprite::createWithSpriteFrameName("GJ_updateBtn_001.png");
    auto refreshButton = CCMenuItemExt::createSpriteExtra(refreshBtnSpr, [this](auto) {
        m_searchBar->setString("");
        showLoading();
        loadList();
    });
    refreshButton->setPosition({ winSize.width - refreshBtnSpr->getContentWidth() / 2.0f - 4.0f, refreshBtnSpr->getContentHeight() / 2.0f + 4.0f });
    btnsMenu->addChild(refreshButton);

    auto pageBtnSpr = CCSprite::create("GJ_button_02.png");
    pageBtnSpr->setScale(0.7f);
    m_pageLabel = CCLabelBMFont::create("1", "bigFont.fnt");
    m_pageLabel->setScale(0.8f);
    m_pageLabel->setPosition(pageBtnSpr->getContentSize() / 2.0f);
    pageBtnSpr->addChild(m_pageLabel);

    m_pageButton = CCMenuItemExt::createSpriteExtra(pageBtnSpr, [this](auto) {
        auto popup = SetIDPopup::create(m_page + 1, 1, (m_searchResults.size() + 9) / m_lvlsPerPage, "Go to Page", dv::tr("OK", "Go"), true, 1, 60.0f, false, false);
        translateTitle(popup, "Go to Page", "Номер страницы");
        popup->m_delegate = this;
        popup->show();
    });
    m_pageButton->setPosition({ winSize.width - m_pageButton->getContentWidth() * m_pageButton->getScaleX() / 2.0f - 3.0f, winSize.height - 39.5f });
    btnsMenu->addChild(m_pageButton);

    m_loadingCircle = LoadingCircle::create();
    m_loadingCircle->setParentLayer(this);
    m_loadingCircle->show();

    setKeypadEnabled(true);
    setKeyboardEnabled(true);
    showLoading();
    loadList();

    return true;
}

void DVSListLayer::loadList() {
    std::string url = m_selectedRegion.empty()
        ? fmt::format("{}/api/levels/", BASE_URL)
        : fmt::format("{}/api/levels/?region={}", BASE_URL, m_selectedRegion);

    auto req = web::WebRequest();
    m_listener.spawn(req.get(url), [this](web::WebResponse value) {
        if (!value.ok()) {
            failure(value.code());
            return;
        }

        m_levelsCache.clear();
        auto data = value.json().unwrapOr(matjson::Value());

        if (!data.contains("data") || !data["data"]["levels"].isArray()) {
            failure(204);
            return;
        }

        for (const auto& level : data["data"]["levels"]) {
            DVSListLevel newLevel;
            newLevel.id = level["id"].asInt().unwrapOr(0);
            newLevel.levelID = level["ingame_id"].asInt().unwrapOr(0);
            newLevel.name = level["name"].asString().unwrapOr("");
            newLevel.placement = level["placement"].asInt().unwrapOr(0);

            if (newLevel.levelID != 0) {
                m_levelsCache.push_back(newLevel);
            }
        }

        populateList(m_query);
    });
}

void DVSListLayer::populateList(const std::string& query) {
    m_searchResults.clear();

    for (const auto& level : m_levelsCache) {
        if (query.empty() || level.contains(query)) {
            m_searchResults.push_back(level.levelID);
        }
    }

    m_query = query;

    if (m_searchResults.empty()) {
        loadLevelsFinished(CCArray::create(), "", 0);
    } else {
        auto glm = GameLevelManager::get();
        glm->m_levelManagerDelegate = this;

        auto searchObject = GJSearchObject::create(SearchType::Type26);

        size_t begin = m_lvlsPerPage * m_page;
        size_t end = std::min(m_lvlsPerPage * (m_page + 1), m_searchResults.size());

        std::string searchQuery;
        for (int i = begin; i < end; i++) {
            searchQuery += std::to_string(m_searchResults[i]);
            if (i < end - 1) searchQuery += ",";
        }
        searchObject->m_searchQuery = searchQuery;

        glm->getOnlineLevels(searchObject);
    }
}

void DVSListLayer::search() {
    auto query = m_searchBar->getString();
    if (m_query != query) {
        showLoading();
        m_page = 0;
        populateList(query);
    }
}

void DVSListLayer::loadLevelsFinished(CCArray* levels, const char*, int) {
    if (auto listView = m_levelList->m_listView) {
        listView->removeFromParent();
        listView->release();
    }

    auto listView = CustomListView::create(levels, BoomListType::Level, 190.0f, 356.0f);
    listView->retain();
    m_levelList->addChild(listView, 6, 9);
    m_levelList->m_listView = listView;

    m_searchBarMenu->setVisible(true);
    m_levelsCountLabel->setVisible(true);
    m_loadingCircle->setVisible(false);

    auto size = m_searchResults.size();
    if (size > m_lvlsPerPage) {
        auto maxPage = (size - 1) / m_lvlsPerPage;
        m_leftButton->setVisible(m_page > 0);
        m_rightButton->setVisible(m_page < maxPage);
        m_pageButton->setVisible(true);
    }
    setupPageInfo("", "");
}

void DVSListLayer::loadLevelsFailed(char const* key) {
    dv::Message::open(dv::tr("Не удалось загрузить уровни с серверов GD", "Could not load levels from GD servers"));
    m_loadingCircle->setVisible(false);
}

void DVSListLayer::page(size_t page) {
    size_t maxPage = (m_searchResults.size() + 9) / m_lvlsPerPage;
    m_page = page <= maxPage ? (page < 0 ? 0 : page) : maxPage;

    showLoading();
    populateList(m_query);
}

void DVSListLayer::setupPageInfo(std::string, const char*) {
    std::string regionPrefix = "";
    if (!m_selectedRegion.empty()) {
        regionPrefix = fmt::format("[{}] ", m_selectedRegion);
    }
    if (m_searchResults.empty()) {
        m_levelsCountLabel->setText(regionPrefix + dv::tr("Ничего не найдено", "No results"));
    } else {
        m_levelsCountLabel->setText(fmt::format("{}{}–{} {} {}", regionPrefix, m_page * m_lvlsPerPage + 1,
            std::min<size_t>(m_searchResults.size(), (m_page + 1) * m_lvlsPerPage), dv::tr("из", "of"), m_searchResults.size()));
    }
}

void DVSListLayer::onRegionSelect(CCObject* sender) {
    auto popup = DVSRegionSelectPopup::create(m_selectedRegion, [this](const std::string& newRegion) {
        if (m_selectedRegion != newRegion) {
            m_selectedRegion = newRegion;
            m_page = 0;
            updateRegionButton();
            showLoading();
            loadList();
        }
    });
    popup->show();
}

void DVSListLayer::updateRegionButton() {
    if (m_regionButton) {
        m_regionButton->setNormalImage(createRegionButtonSprite());
    }
}

CCNode* DVSListLayer::createRegionButtonSprite() {
    auto container = CCNode::create();
    container->setContentSize({36.f, 36.f});

    auto circleBg = CCSprite::createWithSpriteFrameName("GJ_colorBtn_001.png");
    if (!circleBg) {
        circleBg = CCSprite::create("GJ_button_01.png");
    }
    if (circleBg) {
        circleBg->setScale(0.85f);
        circleBg->setPosition({18.f, 18.f});
        container->addChild(circleBg);
    }

    if (m_selectedRegion.empty()) {
        auto globe = CCSprite::createWithSpriteFrameName("geode.loader/globe.png");
        if (globe) {
            globe->setScale(22.f / globe->getContentHeight());
            globe->setPosition({18.f, 18.f});
            container->addChild(globe);
        }
    } else {
        std::string flagPath = getRegionFlagSprite(m_selectedRegion);
        if (!flagPath.empty()) {
            auto flag = CCSprite::create(flagPath.c_str());
            if (flag) {
                float targetH = 14.f;
                flag->setScale(targetH / flag->getContentHeight());
                flag->setPosition({18.f, 18.f});
                container->addChild(flag);
            }
        }
    }

    return container;
}

void DVSListLayer::showLoading() {
    m_pageLabel->setString(fmt::to_string(m_page + 1).c_str());
    m_loadingCircle->setVisible(true);
    if (auto listView = m_levelList->m_listView) listView->setVisible(false);
    m_searchBarMenu->setVisible(false);
    m_levelsCountLabel->setVisible(false);
    m_leftButton->setVisible(false);
    m_rightButton->setVisible(false);
    m_pageButton->setVisible(false);
}

void DVSListLayer::failure(int code) {
    dv::Message::open(fmt::format("{} ({})", dv::tr("Нет связи с листом DV", "Could not connect to DV Demonlist"), code));
    m_loadingCircle->setVisible(false);
}

void DVSListLayer::setIDPopupClosed(SetIDPopup*, int page) {
    m_page = std::clamp<size_t>(page - 1, 0, (m_searchResults.size() - 1) / m_lvlsPerPage);
    showLoading();
    populateList(m_query);
}

void DVSListLayer::keyDown(enumKeyCodes key, double d) {
    switch (key) {
    case KEY_Left:
    case CONTROLLER_Left:
        if (m_leftButton->isVisible()) page(m_page - 1);
        break;
    case KEY_Right:
    case CONTROLLER_Right:
        if (m_rightButton->isVisible()) page(m_page + 1);
        break;
    case KEY_Enter:
        search();
        break;
    default:
        CCLayer::keyDown(key, d);
        break;
    }
}

void DVSListLayer::keyBackClicked() {
    CCDirector::get()->popSceneWithTransition(0.5f, kPopTransitionFade);
}

DVSListLayer::~DVSListLayer() {
    auto glm = GameLevelManager::get();
    if (glm->m_levelManagerDelegate == this) glm->m_levelManagerDelegate = nullptr;
}
