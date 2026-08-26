#include "DVSLevelPopup.hpp"
#include <Geode/binding/ProfilePage.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/binding/CCMenuItemToggler.hpp>

static double parseJsonDouble(const matjson::Value& val, double defaultVal = 0.0) {
    if (val.isNumber()) {
        return val.asDouble().unwrapOr(defaultVal);
    }
    if (val.isString()) {
        auto str = val.asString().unwrapOr("");
        if (!str.empty()) {
            try {
                return std::stod(str);
            } catch (...) {}
        }
    }
    return defaultVal;
}

static int parseJsonInt(const matjson::Value& val, int defaultVal = 0) {
    if (val.isNumber()) {
        return val.asInt().unwrapOr(defaultVal);
    }
    if (val.isString()) {
        auto str = val.asString().unwrapOr("");
        if (!str.empty()) {
            try {
                return std::stoi(str);
            } catch (...) {}
        }
    }
    return defaultVal;
}

static ccColor3B getEnjoymentColor(double enjoyment) {
    if (enjoyment < 5.0) {
        return {255, 100, 100};
    } else if (enjoyment < 7.5) {
        return {255, 215, 80};
    } else {
        return {120, 255, 130};
    }
}

DVSLevelPopup* DVSLevelPopup::create(int gdLevelId) {
    auto ret = new DVSLevelPopup();
    if (ret->init(gdLevelId)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool DVSLevelPopup::init(int gdLevelId) {
    if (!Popup::init(410.f, 280.f)) return false;

    m_gdLevelId = gdLevelId;
    this->setID("DVSLevelPopup");
    m_buttonMenu->setZOrder(10);

    auto winSize = m_size;

    m_titleContainer = CCNode::create();
    m_titleContainer->setPosition({winSize.width / 2.f, winSize.height - 24.f});
    m_titleContainer->setAnchorPoint({0.5f, 0.5f});
    m_titleContainer->setContentSize({300.f, 25.f});
    m_titleContainer->setLayout(
        RowLayout::create()
            ->setGap(6.f)
            ->setAxisAlignment(AxisAlignment::Center)
            ->setCrossAxisAlignment(AxisAlignment::Center)
            ->setAutoGrowAxis(true)
    );
    m_mainLayer->addChild(m_titleContainer);

    m_trophySprite = CCSprite::create("top.png"_spr);
    m_trophySprite->setScale(0.55f);
    m_titleContainer->addChild(m_trophySprite);

    m_rankLabel = CCLabelBMFont::create("", "goldFont.fnt");
    m_rankLabel->setScale(0.7f);
    m_titleContainer->addChild(m_rankLabel);

    m_titleLabel = CCLabelBMFont::create("Loading...", "bigFont.fnt");
    m_titleLabel->setScale(0.65f);
    m_titleContainer->addChild(m_titleLabel);
    m_titleContainer->updateLayout();

    m_creatorLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_creatorLabel->setScale(0.5f);
    m_creatorLabel->setColor({200, 200, 200});
    m_creatorLabel->setPosition({winSize.width / 2.f, winSize.height - 43.f});
    m_mainLayer->addChild(m_creatorLabel);

    m_infoBarBg = CCScale9Sprite::create("GJ_square02.png");
    m_infoBarBg->setContentSize({380.f, 26.f});
    m_infoBarBg->setColor({0, 0, 0});
    m_infoBarBg->setOpacity(95);
    m_infoBarBg->setPosition({winSize.width / 2.f, winSize.height - 64.f});
    m_infoBarBg->setVisible(false);
    m_mainLayer->addChild(m_infoBarBg);

    m_statusLabel = CCLabelBMFont::create("", "bigFont.fnt");
    m_statusLabel->setScale(0.48f);
    m_statusLabel->setColor({255, 110, 110});
    m_statusLabel->setPosition({winSize.width / 2.f, winSize.height - 64.f});
    m_statusLabel->setVisible(false);
    m_mainLayer->addChild(m_statusLabel);

    m_statsContainer = CCNode::create();
    m_statsContainer->setContentSize({370.f, 25.f});
    m_statsContainer->setPosition({winSize.width / 2.f, winSize.height - 64.f});
    m_statsContainer->setAnchorPoint({0.5f, 0.5f});
    m_statsContainer->setLayout(
        RowLayout::create()
            ->setGap(20.f)
            ->setAxisAlignment(AxisAlignment::Center)
            ->setCrossAxisAlignment(AxisAlignment::Center)
            ->setAutoGrowAxis(true)
    );
    m_statsContainer->setVisible(false);
    m_mainLayer->addChild(m_statsContainer);

    m_reqLabel = CCLabelBMFont::create("List: -", "bigFont.fnt");
    m_reqLabel->setScale(0.38f);
    m_reqLabel->setColor({120, 215, 255});
    m_statsContainer->addChild(m_reqLabel);

    m_pointsLabel = CCLabelBMFont::create("0.0 pts", "bigFont.fnt");
    m_pointsLabel->setScale(0.38f);
    m_pointsLabel->setColor({255, 215, 80});
    m_statsContainer->addChild(m_pointsLabel);

    m_enjoymentNode = CCNode::create();
    m_enjoymentNode->setContentSize({80.f, 20.f});
    m_enjoymentNode->setLayout(
        RowLayout::create()
            ->setGap(4.f)
            ->setAxisAlignment(AxisAlignment::Center)
            ->setCrossAxisAlignment(AxisAlignment::Center)
            ->setAutoGrowAxis(true)
    );

    m_enjoymentStar = CCSprite::createWithSpriteFrameName("GJ_starsIcon_001.png");
    m_enjoymentStar->setScale(0.40f);
    m_enjoymentNode->addChild(m_enjoymentStar);

    m_enjoymentLabel = CCLabelBMFont::create("-", "bigFont.fnt");
    m_enjoymentLabel->setScale(0.38f);
    m_enjoymentLabel->setColor({140, 255, 150});
    m_enjoymentNode->addChild(m_enjoymentLabel);
    m_enjoymentNode->updateLayout();

    m_statsContainer->addChild(m_enjoymentNode);
    m_statsContainer->updateLayout();

    auto deviceBtnOn = ButtonSprite::create("PC", 28, true, "bigFont.fnt", "GJ_button_01.png", 22.f, 0.45f);
    auto deviceBtnOff = ButtonSprite::create("Mobile", 28, true, "bigFont.fnt", "GJ_button_02.png", 22.f, 0.45f);
    m_deviceToggler = CCMenuItemToggler::create(
        deviceBtnOn,
        deviceBtnOff,
        this,
        menu_selector(DVSLevelPopup::onDeviceToggle)
    );
    m_deviceToggler->setScale(0.65f);
    m_deviceToggler->setPosition({winSize.width - 45.f, winSize.height - 24.f});
    m_buttonMenu->addChild(m_deviceToggler);

    m_scrollBg = CCScale9Sprite::create("GJ_square01.png");
    m_scrollBg->setContentSize({380.f, 150.f});
    m_scrollBg->setPosition({winSize.width / 2.f, 115.f});
    m_mainLayer->addChild(m_scrollBg);

    m_scrollLayer = ScrollLayer::create({366.f, 140.f});
    m_scrollLayer->setPosition({winSize.width / 2.f - 183.f, 45.f});
    m_scrollLayer->m_contentLayer->setLayout(
        ColumnLayout::create()
            ->setAxisReverse(true)
            ->setAxisAlignment(AxisAlignment::End)
            ->setAutoGrowAxis(true)
            ->setGap(2.0f)
    );
    m_mainLayer->addChild(m_scrollLayer);

    m_emptyVictorsLabel = CCLabelBMFont::create("No records yet", "chatFont.fnt");
    m_emptyVictorsLabel->setScale(0.6f);
    m_emptyVictorsLabel->setColor({160, 160, 160});
    m_emptyVictorsLabel->setPosition({winSize.width / 2.f, 115.f});
    m_emptyVictorsLabel->setVisible(false);
    m_mainLayer->addChild(m_emptyVictorsLabel);

    auto webSpr = ButtonSprite::create("Website", 45, true, "goldFont.fnt", "GJ_button_05.png", 24.f, 0.5f);
    auto webBtn = CCMenuItemSpriteExtra::create(
        webSpr,
        this,
        menu_selector(DVSLevelPopup::onWebClick)
    );
    webBtn->setPosition({winSize.width / 2.f, 20.f});
    m_buttonMenu->addChild(webBtn);

    m_loadingCircle = LoadingCircle::create();
    m_loadingCircle->setParentLayer(this);
    m_loadingCircle->show();

    loadLevelData();

    return true;
}

void DVSLevelPopup::loadLevelData() {
    m_loadingCircle->setVisible(true);
    m_scrollLayer->m_contentLayer->removeAllChildren();
    m_emptyVictorsLabel->setVisible(false);
    m_infoBarBg->setVisible(false);
    m_statsContainer->setVisible(false);
    m_statusLabel->setVisible(false);

    std::string url = fmt::format("{}/api/v2/levels/{}/?device={}", BASE_URL, m_gdLevelId, m_device);

    m_listener.spawn(web::WebRequest().get(url), [this](web::WebResponse res) {
        m_loadingCircle->setVisible(false);

        if (res.ok() && res.json().isOk()) {
            auto json = res.json().unwrap();
            updateUI(json);
            return;
        }

        m_trophySprite->setVisible(false);
        m_rankLabel->setVisible(false);
        m_statsContainer->setVisible(false);

        if (!m_cachedName.empty()) {
            m_titleLabel->setFntFile(hasCyrillic(m_cachedName) ? "bigFont-ru.fnt"_spr : "bigFont.fnt");
            m_titleLabel->setString(m_cachedName.c_str());
            m_creatorLabel->setString(fmt::format("By {} | Verifier: {}", m_cachedCreator, m_cachedVerifier).c_str());
            m_infoBarBg->setVisible(true);
            m_statusLabel->setString(fmt::format("Not beaten on {}", m_device).c_str());
            m_statusLabel->setVisible(true);
            m_emptyVictorsLabel->setString(fmt::format("No records on {} yet", m_device).c_str());
        } else {
            m_titleLabel->setString("Level Not Found");
            m_creatorLabel->setString("");
            m_infoBarBg->setVisible(false);
            m_statusLabel->setVisible(false);
            m_emptyVictorsLabel->setString("Could not load level info from DV Demonlist.");
        }

        m_titleContainer->updateLayout();
        m_emptyVictorsLabel->setVisible(true);
    });
}

void DVSLevelPopup::updateUI(const matjson::Value& data) {
    std::string name = data.contains("name") ? data["name"].asString().unwrapOr("Unknown") : "Unknown";
    int rank = data.contains("rank") ? parseJsonInt(data["rank"]) : 0;
    std::string creator = data.contains("creator") ? data["creator"].asString().unwrapOr("-") : "-";
    std::string verifier = data.contains("verifier") ? data["verifier"].asString().unwrapOr("-") : "-";

    m_cachedName = name;
    m_cachedCreator = creator;
    m_cachedVerifier = verifier;

    bool has100Victor = false;
    if (data.contains("victors") && data["victors"].isArray()) {
        auto victors = data["victors"].asArray().unwrapOr(std::vector<matjson::Value>());
        for (const auto& v : victors) {
            if (parseJsonInt(v["progress"]) == 100) {
                has100Victor = true;
                break;
            }
        }
    }

    bool isPassedOnDevice = (rank > 0) || has100Victor;

    if (isPassedOnDevice && rank > 0) {
        m_trophySprite->setVisible(true);
        m_rankLabel->setVisible(true);
        m_rankLabel->setString(fmt::format("{}", rank).c_str());
    } else {
        m_trophySprite->setVisible(false);
        m_rankLabel->setVisible(false);
    }
    m_titleLabel->setFntFile(hasCyrillic(name) ? "bigFont-ru.fnt"_spr : "bigFont.fnt");
    m_titleLabel->setString(name.c_str());
    m_titleLabel->limitLabelWidth(230.f, 0.65f, 0.1f);
    m_titleContainer->updateLayout();

    m_creatorLabel->setString(fmt::format("By {} | Verifier: {}", creator, verifier).c_str());
    m_creatorLabel->limitLabelWidth(360.f, 0.5f, 0.1f);

    m_infoBarBg->setVisible(true);
    if (!isPassedOnDevice) {
        m_statusLabel->setString(fmt::format("Not beaten on {}", m_device).c_str());
        m_statusLabel->setVisible(true);
        m_statsContainer->setVisible(false);
    } else {
        m_statusLabel->setVisible(false);
        m_statsContainer->setVisible(true);

        int req = 0;
        double points = 0.0;

        if (m_device == "Mobile") {
            req = data.contains("list_percentage_mobile") ? parseJsonInt(data["list_percentage_mobile"]) : 0;
            points = data.contains("completion_points_mobile") ? parseJsonDouble(data["completion_points_mobile"]) : 0.0;
        } else {
            req = data.contains("list_percentage_pc") ? parseJsonInt(data["list_percentage_pc"]) : 0;
            points = data.contains("completion_points_pc") ? parseJsonDouble(data["completion_points_pc"]) : 0.0;
        }

        if (req > 0) {
            m_reqLabel->setString(fmt::format("List: {}%", req).c_str());
            m_reqLabel->setVisible(true);
        } else {
            m_reqLabel->setVisible(false);
        }

        m_pointsLabel->setString(fmt::format("{:.1f} pts", points).c_str());
        m_pointsLabel->setVisible(true);

        if (data.contains("average_enjoyment") && !data["average_enjoyment"].isNull()) {
            double enjoyment = parseJsonDouble(data["average_enjoyment"], -1.0);
            if (enjoyment >= 0.0) {
                m_enjoymentLabel->setString(fmt::format("{:.1f}/10", enjoyment).c_str());
                auto color = getEnjoymentColor(enjoyment);
                m_enjoymentLabel->setColor(color);
                m_enjoymentStar->setColor(color);
                m_enjoymentStar->setVisible(true);
                m_enjoymentNode->setVisible(true);
            } else {
                m_enjoymentNode->setVisible(false);
            }
        } else {
            m_enjoymentNode->setVisible(false);
        }

        m_enjoymentNode->updateLayout();
        m_statsContainer->updateLayout();
    }

    if (data.contains("victors") && data["victors"].isArray()) {
        auto victors = data["victors"].asArray().unwrap();
        populateVictors(victors);
    } else {
        m_emptyVictorsLabel->setString(fmt::format("No records on {} yet", m_device).c_str());
        m_emptyVictorsLabel->setVisible(true);
    }
}

void DVSLevelPopup::populateVictors(const matjson::Value& victorsArray) {
    m_scrollLayer->m_contentLayer->removeAllChildren();

    auto victorsList = victorsArray.asArray().unwrapOr(std::vector<matjson::Value>());
    if (victorsList.empty()) {
        m_emptyVictorsLabel->setString(fmt::format("No records on {} yet", m_device).c_str());
        m_emptyVictorsLabel->setVisible(true);
        return;
    }

    m_emptyVictorsLabel->setVisible(false);

    for (const auto& victor : victorsList) {
        createVictorCell(victor);
    }

    m_scrollLayer->m_contentLayer->updateLayout();
    m_scrollLayer->scrollToTop();
}

void DVSLevelPopup::createVictorCell(const matjson::Value& victor) {
    auto cell = CCNode::create();
    cell->setContentSize({360.f, 28.f});

    auto bg = CCLayerColor::create({0, 0, 0, 75}, 360.f, 28.f);
    cell->addChild(bg);

    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    cell->addChild(menu, 2);

    std::string username = "Unknown";
    std::string regionCode = "";
    int accountID = 0;

    if (victor.contains("username_detail") && victor["username_detail"].isObject()) {
        auto udetail = victor["username_detail"];
        username = udetail.contains("username") ? udetail["username"].asString().unwrapOr("Unknown") : "Unknown";
        regionCode = udetail.contains("region") ? udetail["region"].asString().unwrapOr("") : "";
        accountID = udetail.contains("gd_account_id") ? parseJsonInt(udetail["gd_account_id"]) : 0;
    }

    int progress = victor.contains("progress") ? parseJsonInt(victor["progress"], 100) : 100;
    bool isFirstVictor = victor.contains("is_first_victor") ? victor["is_first_victor"].asBool().unwrapOr(false) : false;
    std::string youtube = victor.contains("youtube") ? victor["youtube"].asString().unwrapOr("") : "";
    int attempts = victor.contains("attempts") ? parseJsonInt(victor["attempts"], 0) : 0;
    int enjoyment = (victor.contains("enjoyment") && !victor["enjoyment"].isNull()) ? parseJsonInt(victor["enjoyment"], 0) : 0;

    float currentX = 8.f;

    std::string flagSprite = getRegionFlagSprite(regionCode);
    if (!flagSprite.empty()) {
        if (auto flag = CCSprite::create(flagSprite.c_str())) {
            float targetH = 14.f;
            flag->setScale(targetH / flag->getContentHeight());
            float flagW = flag->getContentWidth() * flag->getScale();
            flag->setPosition({currentX + flagW / 2.f, 14.f});
            cell->addChild(flag);
            currentX += flagW + 6.f;
        }
    }

    if (isFirstVictor) {
        auto star = CCSprite::createWithSpriteFrameName("GJ_starsIcon_001.png");
        star->setScale(0.55f);
        star->setPosition({currentX + 5.f, 14.f});
        cell->addChild(star);
        currentX += 14.f;
    }

    bool ruName = hasCyrillic(username);
    auto nameLabel = CCLabelBMFont::create(username.c_str(), ruName ? "bigFont-ru.fnt"_spr : (isFirstVictor ? "goldFont.fnt" : "bigFont.fnt"));
    if (ruName && isFirstVictor) {
        nameLabel->setColor({255, 215, 80});
    }
    nameLabel->setScale(isFirstVictor ? 0.45f : 0.42f);
    nameLabel->setAnchorPoint({0.f, 0.5f});
    nameLabel->limitLabelWidth(100.f, isFirstVictor ? 0.45f : 0.42f, 0.1f);

    auto nameBtn = CCMenuItemSpriteExtra::create(
        nameLabel,
        this,
        menu_selector(DVSLevelPopup::onPlayerClick)
    );
    nameBtn->setAnchorPoint({0.f, 0.5f});
    nameBtn->setPosition({currentX, 14.f});
    nameBtn->setTag(accountID);
    menu->addChild(nameBtn);

    std::string progressStr = fmt::format("{}%", progress);
    auto progressLabel = CCLabelBMFont::create(progressStr.c_str(), progress == 100 ? "goldFont.fnt" : "chatFont.fnt");
    progressLabel->setScale(progress == 100 ? 0.55f : 0.5f);
    if (progress != 100) {
        progressLabel->setColor({120, 220, 255});
    }
    progressLabel->setPosition({178.f, 14.f});
    cell->addChild(progressLabel);

    if (attempts > 0) {
        std::string attStr = attempts >= 1000 ? fmt::format("{:.1f}k att", attempts / 1000.f) : fmt::format("{} att", attempts);
        auto attLabel = CCLabelBMFont::create(attStr.c_str(), "chatFont.fnt");
        attLabel->setScale(0.38f);
        attLabel->setColor({170, 170, 170});
        attLabel->setPosition({232.f, 14.f});
        cell->addChild(attLabel);
    }

    if (enjoyment > 0) {
        auto color = getEnjoymentColor(static_cast<double>(enjoyment));

        auto starSpr = CCSprite::createWithSpriteFrameName("GJ_starsIcon_001.png");
        starSpr->setScale(0.36f);
        starSpr->setColor(color);
        starSpr->setPosition({274.f, 14.f});
        cell->addChild(starSpr);

        auto enjLbl = CCLabelBMFont::create(fmt::format("{}/10", enjoyment).c_str(), "chatFont.fnt");
        enjLbl->setScale(0.40f);
        enjLbl->setAnchorPoint({0.f, 0.5f});
        enjLbl->setPosition({283.f, 14.f});
        enjLbl->setColor(color);
        cell->addChild(enjLbl);
    }

    if (!youtube.empty()) {
        auto ytSpr = CCSprite::createWithSpriteFrameName("gj_ytIcon_001.png");
        ytSpr->setScale(0.55f);

        auto ytBtn = CCMenuItemSpriteExtra::create(
            ytSpr,
            this,
            menu_selector(DVSLevelPopup::onVideoClick)
        );
        ytBtn->setPosition({342.f, 14.f});
        ytBtn->setUserObject(CCString::create(youtube));
        menu->addChild(ytBtn);
    }

    m_scrollLayer->m_contentLayer->addChild(cell);
}

void DVSLevelPopup::onDeviceToggle(CCObject* sender) {
    m_device = (m_device == "PC") ? "Mobile" : "PC";
    loadLevelData();
}

void DVSLevelPopup::onWebClick(CCObject* sender) {
    std::string url = fmt::format("{}/level/{}/{}", BASE_URL, m_gdLevelId, string::toLower(m_device));
    web::openLinkInBrowser(url);
}

void DVSLevelPopup::onPlayerClick(CCObject* sender) {
    int accountID = sender->getTag();
    if (accountID > 0) {
        ProfilePage::create(accountID, false)->show();
    } else {
        FLAlertLayer::create("DV Slayer", "This player has not linked their GD account.", "OK")->show();
    }
}

void DVSLevelPopup::onVideoClick(CCObject* sender) {
    if (auto item = typeinfo_cast<CCMenuItemSpriteExtra*>(sender)) {
        if (auto strObj = typeinfo_cast<CCString*>(item->getUserObject())) {
            web::openLinkInBrowser(strObj->getCString());
        }
    }
}
