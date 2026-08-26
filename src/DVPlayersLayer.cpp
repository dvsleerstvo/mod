#include "DVPlayersLayer.hpp"
#include <Geode/binding/ProfilePage.hpp> // <-- Нужно для открытия профиля игрока

DVSPlayersLayer* DVSPlayersLayer::create() {
    auto ret = new DVSPlayersLayer();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

CCScene* DVSPlayersLayer::scene() {
    auto ret = CCScene::create();
    ret->addChild(DVSPlayersLayer::create());
    return ret;
}

bool DVSPlayersLayer::init() {
    if (!CCLayer::init()) return false;
    this->setKeypadEnabled(true);
    this->setID("DVSPlayersLayer");

    auto winSize = CCDirector::get()->getWinSize();

    auto bg = CCSprite::create("GJ_gradientBG.png");
    auto bgSize = bg->getTextureRect().size;
    bg->setAnchorPoint({ 0.5f, 0.5f });
    bg->setScaleX(winSize.width / bgSize.width);
    bg->setScaleY(winSize.height / bgSize.height);
    bg->setPosition(winSize / 2);
    bg->setColor({ 20, 30, 40 });
    bg->setZOrder(-2);
    this->addChild(bg);

    auto listBg = CCScale9Sprite::create("GJ_square01.png");
    listBg->setContentSize({360.f, 230.f});
    listBg->setPosition(winSize / 2);
    listBg->setZOrder(-1);
    this->addChild(listBg);

    auto title = CCLabelBMFont::create("DV Slayer", "chatFont.fnt");
    title->setPosition({winSize.width / 2, winSize.height - 25.f});
    title->setScale(0.6f);
    this->addChild(title);

    m_scrollLayer = ScrollLayer::create({340.f, 210.f});
    m_scrollLayer->setPosition({winSize.width / 2 - 170.f, winSize.height / 2 - 105.f});

    m_scrollLayer->m_contentLayer->setLayout(
        ColumnLayout::create()
            ->setAxisReverse(true)
            ->setAxisAlignment(AxisAlignment::End)
            ->setAutoGrowAxis(true)
            ->setGap(-3.5f)
    );
    this->addChild(m_scrollLayer);

    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    this->addChild(menu, 10);

    auto backBtn = CCMenuItemSpriteExtra::create(
        CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"),
        this,
        menu_selector(DVSPlayersLayer::onBack)
    );
    backBtn->setPosition({25.f, winSize.height - 25.f});
    menu->addChild(backBtn);

    auto refreshBtn = CCMenuItemSpriteExtra::create(
        CCSprite::createWithSpriteFrameName("GJ_updateBtn_001.png"),
        this,
        menu_selector(DVSPlayersLayer::onRefresh)
    );
    refreshBtn->setPosition({winSize.width - 25.f, winSize.height - 25.f});
    menu->addChild(refreshBtn);

    m_loadingCircle = LoadingCircle::create();
    m_loadingCircle->setParentLayer(this);
    m_loadingCircle->show();

    loadPlayers();

    return true;
}

void DVSPlayersLayer::loadPlayers() {
    m_scrollLayer->m_contentLayer->removeAllChildren();
    m_loadingCircle->setVisible(true);

    std::string url = fmt::format("{}/api/online_players/", BASE_URL);

    m_listener.spawn(web::WebRequest().get(url), [this](web::WebResponse res) {
        m_loadingCircle->setVisible(false);

        if (res.ok() && res.json().isOk()) {
            auto json = res.json().unwrap();

            if (json.contains("success") && json["success"].asBool().unwrapOr(false)) {

                if (json.contains("players") && json["players"].isArray()) {
                    auto playersResult = json["players"].asArray();

                    if (playersResult.isOk()) {
                        for (auto& p : playersResult.unwrap()) {
                            std::string name = p.contains("username") ? p["username"].asString().unwrapOr("Unknown") : "Unknown";
                            int rank = p.contains("rank") ? p["rank"].asInt().unwrapOr(0) : 0;
                            double score = p.contains("score") ? p["score"].asDouble().unwrapOr(0.0) : 0.0;
                            bool isOnline = p.contains("is_online") ? p["is_online"].asBool().unwrapOr(false) : false;
                            std::string activity = p.contains("activity") ? p["activity"].asString().unwrapOr("Offline") : "Offline";

                            // Получаем новые данные
                            int accountID = p.contains("gd_account_id") ? p["gd_account_id"].asInt().unwrapOr(0) : 0;
                            std::string lastActive = p.contains("last_active") ? p["last_active"].asString().unwrapOr("Never") : "Never";

                            createPlayerCell(name, rank, score, isOnline, activity, accountID, lastActive);
                        }
                    }
                }

                m_scrollLayer->m_contentLayer->updateLayout();
                m_scrollLayer->scrollToTop();
                return;
            }
        }

        FLAlertLayer::create("Error", "Could not load players list.", "OK")->show();
    });
}

void DVSPlayersLayer::createPlayerCell(const std::string& name, int rank, double score, bool isOnline, const std::string& activity, int accountID, const std::string& lastActive) {
    auto cell = CCNode::create();
    cell->setContentSize({340.f, 40.f});

    // Создаем меню для кнопки
    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    menu->setContentSize({340.f, 40.f});
    menu->setScale(0.8f);
    cell->addChild(menu);

    auto bg = CCLayerColor::create({0, 0, 0, 70});
    bg->setContentSize({340.f, 40.f});

    // Делаем саму плашку кликабельной кнопкой
    auto btn = CCMenuItemSpriteExtra::create(
        bg,
        this,
        menu_selector(DVSPlayersLayer::onPlayerClick)
    );
    btn->setPosition({170.f, 20.f}); // Выравнивание по центру CCMenu
    btn->setTag(accountID); // Сохраняем AccountID в тег кнопки, чтобы получить его при клике!
    menu->addChild(btn);

    bg->setPosition({0.f, 0.f});

    // Добавляем текст на кнопку, чтобы он слегка увеличивался при нажатии
    auto rankLbl = CCLabelBMFont::create(fmt::format("#{}", rank).c_str(), "goldFont.fnt");
    rankLbl->setPosition({20.f, 20.f});
    rankLbl->setScale(0.6f);
    btn->addChild(rankLbl);

    auto nameLbl = CCLabelBMFont::create(name.c_str(), hasCyrillic(name) ? "bigFont-ru.fnt"_spr : "bigFont.fnt");
    nameLbl->setPosition({45.f, 25.f});
    nameLbl->setAnchorPoint({0.f, 0.5f});
    nameLbl->setScale(0.5f);
    nameLbl->limitLabelWidth(120.f, 0.5f, 0.1f);
    btn->addChild(nameLbl);

    auto scoreLbl = CCLabelBMFont::create(fmt::format("{:.1f} pts", score).c_str(), "chatFont.fnt");
    scoreLbl->setPosition({45.f, 12.f});
    scoreLbl->setAnchorPoint({0.f, 0.5f});
    scoreLbl->setScale(0.45f);
    scoreLbl->setColor({255, 200, 50});
    btn->addChild(scoreLbl);

    std::string statusText;
    ccColor3B statusColor;

    if (accountID == 0) {
        statusText = "Not Linked";
        statusColor = {150, 150, 150}; // Серый
    } else if (isOnline) {
        statusText = activity;
        statusColor = {100, 255, 100}; // Зеленый
    } else {
        statusText = fmt::format("Seen: {}", lastActive);
        statusColor = {150, 150, 150}; // Серый
    }

    auto actLbl = CCLabelBMFont::create(statusText.c_str(), "chatFont.fnt");
    actLbl->setPosition({330.f, 20.f});
    actLbl->setAnchorPoint({1.f, 0.5f});
    actLbl->setScale(0.5f);
    actLbl->limitLabelWidth(140.f, 0.5f, 0.1f);
    actLbl->setColor(statusColor);
    btn->addChild(actLbl);

    m_scrollLayer->m_contentLayer->addChild(cell);
}

// --- Обработка клика по игроку ---
void DVSPlayersLayer::onPlayerClick(CCObject* sender) {
    // Получаем AccountID из тега кнопки
    int accountID = sender->getTag();

    if (accountID > 0) {
        // Открываем внутриигровой профиль. "false" значит, что это чужой профиль.
        ProfilePage::create(accountID, false)->show();
    } else {
        // Если аккаунт не привязан
        FLAlertLayer::create("DV Slayer", "This player hasn't linked their GD account yet.", "OK")->show();
    }
}

void DVSPlayersLayer::onRefresh(CCObject*) {
    loadPlayers();
}

void DVSPlayersLayer::onBack(CCObject*) {
    keyBackClicked();
}

void DVSPlayersLayer::keyBackClicked() {
    CCDirector::get()->popSceneWithTransition(0.5f, kPopTransitionFade);
}