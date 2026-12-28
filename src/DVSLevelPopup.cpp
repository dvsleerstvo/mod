#include "DVSLevelPopup.hpp"
#include "DVListLayer.hpp"
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/ProfilePage.hpp>

namespace {
    using dv::big;
    using dv::label;
    using dv::tr;
    constexpr ccColor3B gold{255, 220, 60}, green{120, 255, 100}, blue{100, 235, 255};
    constexpr float rowHeight = 28.f;
    constexpr float listWidth = 370.f;
    constexpr float listHeight = 112.f;

    CCSprite* icon(CCNode* parent, const char* frame, float x, float y, float height) {
        auto sprite = CCSprite::createWithSpriteFrameName(frame);
        sprite->setScale(height / sprite->getContentHeight());
        sprite->setPosition({x, y});
        parent->addChild(sprite);
        return sprite;
    }

    CCMenuItemSpriteExtra* button(CCMenu* menu, CCNode* image, const char* id, float x, float y, auto callback) {
        auto btn = CCMenuItemExt::createSpriteExtra(image, std::move(callback));
        btn->setID(id);
        btn->setPosition({x, y});
        menu->addChild(btn);
        return btn;
    }

    ButtonSprite* caption(const char* text, int width, const char* bg = "GJ_button_01.png") {
        auto spr = ButtonSprite::create(text, width, true, "bigFont-ru.fnt"_spr, bg, 30, dv::bigScale(.55f));
        spr->setScale(.75f);
        return spr;
    }

    Label* metric(CCNode* parent, float x, const char* frame, const char* title, ccColor3B color) {
        icon(parent, frame, x - 42, 213, 21);
        big(parent, title, x + 12, 222, .31f, 85);
        return big(parent, "-", x + 12, 206, .47f, 86, color);
    }

    // Decimal fields from the API can be JSON strings as well as numbers.
    double number(const matjson::Value& value, double fallback = 0) {
        if (value.isNumber()) return value.asDouble().unwrapOr(fallback);
        if (value.isString()) return numFromString<double>(value.asString().unwrapOr("")).unwrapOr(fallback);
        return fallback;
    }

    std::string decimal(double value) {
        if (value < 0) return "-";
        auto text = fmt::format("{:.1f}", value);
        if (dv::russian()) std::replace(text.begin(), text.end(), '.', ',');
        return text;
    }

    ccColor3B ratingColor(double rating) {
        if (rating < 0) return ccWHITE;
        if (rating < 5) return {255, 125, 125};
        return rating < 7.5 ? gold : green;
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
    if (!Popup::init(410, 286)) return false;
    m_gdLevelId = gdLevelId;
    setID("DVSLevelPopup");
    auto trophy = CCSprite::create("top.png"_spr);
    trophy->setID("dvs-trophy");
    trophy->setScale(28.f / trophy->getContentHeight());
    trophy->setPosition({32, 259});
    m_mainLayer->addChild(trophy);
    m_rank = Label::create("-", "goldFont.fnt");
    m_rank->setPosition({70, 259});
    m_rank->setLimitLabelWidth(40, .74f, .15f);
    m_mainLayer->addChild(m_rank);
    m_name = big(m_mainLayer, tr("Загрузка...", "Loading..."), 205, 264, .76f, 220);
    m_name->setID("dvs-level-name");
    m_creator = label(m_mainLayer, "", 205, 244, 12, 250, {255, 240, 165});
    auto copy = CCSprite::createWithSpriteFrameName("threadBtn_copy_001.png");
    copy->setScale(24 / copy->getContentHeight());
    button(m_buttonMenu, copy, "dvs-copy-id", 383, 260, [this](auto) {
        bool ok = clipboard::write(std::to_string(m_gdLevelId));
        auto notice = label(m_mainLayer, ok ? tr("ID скопирован", "ID copied") : tr("Ошибка", "Copy failed"),
            365, 240, 10, 65, ok ? green : ccWHITE);
        notice->runAction(CCSequence::create(CCDelayTime::create(1.2f), CCRemoveSelf::create(), nullptr));
    });

    auto bar = NineSlice::create("GJ_square02.png");
    bar->setContentSize({382, 41});
    bar->setPosition({205, 214});
    bar->setColor(ccBLACK);
    bar->setOpacity(90);
    m_mainLayer->addChild(bar);
    m_requirement = metric(m_mainLayer, 80, "GJ_completesIcon_001.png", tr("Лист%", "List%"), blue);
    m_points = metric(m_mainLayer, 205, "GJ_pointsIcon_001.png", tr("Очки за 100%", "Points for 100%"), gold);
    m_rating = metric(m_mainLayer, 330, "GJ_starsIcon_001.png", tr("Оценка", "Enjoyment"), green);

    big(m_mainLayer, tr("Рекорды", "Records"), 20, 181, .46f, 100, gold, 0);
    m_summary = label(m_mainLayer, "", 390, 181, 12, 258, ccWHITE, 1);
    auto list = NineSlice::create("GJ_square02.png");
    list->setContentSize({listWidth + 12, listHeight + 22});
    list->setPosition({205, 104});
    list->setColor(ccBLACK);
    list->setOpacity(90);
    m_mainLayer->addChild(list);
    big(m_mainLayer, tr("Игрок", "Player"), 32, 160, .32f, 105, gold, 0);
    big(m_mainLayer, tr("Попытки", "Attempts"), 199, 160, .32f, 65, gold);
    big(m_mainLayer, tr("Оценка", "Rating"), 260, 160, .32f, 52, gold);
    big(m_mainLayer, tr("Прогресс", "Progress"), 322, 160, .32f, 65, gold);
    m_scroll = ScrollLayer::create({listWidth, listHeight});
    m_scroll->setID("dvs-records");
    m_scroll->setPosition({205, 39 + listHeight / 2});
    m_mainLayer->addChild(m_scroll);
    m_status = big(m_mainLayer, "", 205, 95, .48f, 345);
    m_retry = button(m_buttonMenu, caption(tr("Повторить", "Retry"), 110), "dvs-retry", 205, 76,
        [this](auto) { loadLevelData(); });

    m_pcTab = makeTab(false);
    m_mobileTab = makeTab(true);
    label(m_mainLayer, fmt::format("ID: {}", gdLevelId), 219, 20, 12, 105, {255, 238, 170});
    auto site = caption(tr("На сайт", "Website"), 108, "GJ_button_02.png");
    button(m_buttonMenu, site, "dvs-website", 343, 20, [this](auto) {
        web::openLinkInBrowser(fmt::format("{}/level/{}/{}", BASE_URL, m_gdLevelId, m_mobile ? "mobile" : "pc"));
    });
    loadLevelData();
    return true;
}

ButtonSprite* DVSLevelPopup::makeTab(bool mobile) {
    auto tab = caption(mobile ? tr("Телефон", "Mobile") : tr("ПК", "PC"), mobile ? 100 : 56);
    button(m_buttonMenu, tab, mobile ? "dvs-mobile" : "dvs-pc", mobile ? 120 : 44, 20,
        [this, mobile](auto) {
            if (m_mobile == mobile) return;
            m_mobile = mobile;
            loadLevelData();
        });
    return tab;
}

void DVSLevelPopup::loadLevelData() {
    m_pcTab->updateBGImage(m_mobile ? "GJ_button_04.png" : "GJ_button_01.png");
    m_mobileTab->updateBGImage(m_mobile ? "GJ_button_01.png" : "GJ_button_04.png");
    m_scroll->m_contentLayer->removeAllChildren();
    m_scroll->setVisible(false);
    for (auto field : {m_rank, m_requirement, m_points, m_rating}) field->setText("-");
    m_rating->setColor(ccWHITE);
    m_summary->setText("");
    m_retry->setVisible(false);
    m_status->setVisible(true);
    m_status->setPositionY(95);
    m_status->setText(tr("Загрузка рекордов...", "Loading records..."));
    auto url = fmt::format("{}/api/v2/levels/{}/?device={}", BASE_URL, m_gdLevelId, m_mobile ? "Mobile" : "PC");
    m_listener.spawn(web::WebRequest().get(url), [this](web::WebResponse res) {
        auto data = res.json();
        if (res.ok() && data.isOk() && data.unwrap().isObject() && data.unwrap()["name"].isString()
            && data.unwrap()["victors"].isArray()) {
            updateUI(data.unwrap());
            return;
        }
        if (m_creator->getText().empty()) m_name->setText(fmt::format("ID {}", m_gdLevelId));
        m_status->setPositionY(108);
        m_status->setText(res.code() == 404 ? tr("Уровень не найден", "Level not found")
            : tr("Не удалось загрузить данные", "Could not load level data"));
        m_retry->setVisible(true);
    });
}

void DVSLevelPopup::updateUI(const matjson::Value& data) {
    m_name->setText(data["name"].asString().unwrapOr("-"));
    m_creator->setText(fmt::format("{}: {}  •  {}: {}", tr("Автор", "By"), data["creator"].asString().unwrapOr("-"),
        tr("Проверил", "Verifier"), data["verifier"].asString().unwrapOr("-")));
    int rank = number(data["rank"]);
    if (rank > 0) m_rank->setText(fmt::format("#{}", rank));
    auto const& records = data["victors"];
    size_t total = records.size();
    size_t clears = 0;
    bool rated = false;
    for (size_t i = 0; i < total; ++i) {
        if (number(records[i]["progress"]) == 100) ++clears;
        if (number(records[i]["enjoyment"], -1) >= 0) rated = true;
    }
    if (rank > 0 || clears > 0) {
        int req = number(data[m_mobile ? "list_percentage_mobile" : "list_percentage_pc"]);
        if (req > 0) m_requirement->setText(fmt::format("{}%", req));
        m_points->setText(decimal(number(data[m_mobile ? "completion_points_mobile" : "completion_points_pc"], -1)));
    }
    double rating = rated ? number(data["average_enjoyment"], -1) : -1;
    m_rating->setText(rating < 0 ? "-" : decimal(rating) + "/10");
    m_rating->setColor(ratingColor(rating));
    m_summary->setText(fmt::format("{}: {}   •   {}: {}", tr("Прохождения", "Completions"), clears,
        tr("Прогресс", "Progress"), total - clears));
    m_status->setVisible(!total);
    m_status->setText(m_mobile ? tr("На телефоне пока нет рекордов", "No mobile records yet")
                               : tr("На ПК пока нет рекордов", "No PC records yet"));
    if (!total) return;
    m_scroll->setVisible(true);
    m_scroll->m_contentLayer->setContentHeight(std::max(listHeight, total * rowHeight));
    for (size_t i = 0; i < total; ++i) addRecord(records[i], i);
    m_scroll->scrollToTop();
}

void DVSLevelPopup::addRecord(const matjson::Value& record, size_t index) {
    auto const& user = record["username_detail"];
    auto name = user["username"].asString().unwrapOr(tr("Неизвестно", "Unknown"));
    auto flag = getRegionFlagSprite(user["region"].asString().unwrapOr(""));
    int account = number(user["gd_account_id"]);
    bool first = record["is_first_victor"].asBool().unwrapOr(false);
    auto cell = CCNode::create();
    cell->setContentSize({listWidth, rowHeight});
    auto content = m_scroll->m_contentLayer;
    cell->setPosition({0, content->getContentHeight() - (index + 1) * rowHeight});
    content->addChild(cell);
    auto bg = CCLayerColor::create(index % 2 ? ccColor4B{161, 88, 44, 255} : ccColor4B{194, 114, 62, 255}, listWidth, rowHeight - 1);
    bg->setPosition({0, 1});
    cell->addChild(bg);
    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    cell->addChild(menu);
    auto player = CCNode::create();
    player->setContentSize({144, rowHeight});
    float x = 9;
    if (!flag.empty()) {
        auto sprite = CCSprite::create(flag.c_str());
        sprite->setScale(std::min(19.f / sprite->getContentWidth(), 13.f / sprite->getContentHeight()));
        sprite->setPosition({18, 14});
        player->addChild(sprite);
        x += 24;
    }
    if (first) {
        icon(player, "gj_dailyCrown_001.png", x + 7, 14, 14);
        x += 18;
    }
    big(player, name, x, 14, .43f, 144 - x, first ? gold : ccWHITE, 0);
    button(menu, player, "dvs-profile", 72, 14, [account](auto) {
        if (account > 0) ProfilePage::create(account, false)->show();
        else dv::noProfile();
    });
    int attempts = number(record["attempts"]);
    label(cell, attempts > 0 ? std::to_string(attempts) : "-", 179, 14, 12, 61, ccWHITE);
    int rating = number(record["enjoyment"], -1);
    big(cell, rating >= 0 ? fmt::format("{}/10", rating) : "-", 240, 14, .36f, 50, ratingColor(rating));
    int progress = number(record["progress"], -1);
    big(cell, progress < 0 ? "-" : fmt::format("{}%", progress), 302, 14, .45f, 57, progress == 100 ? green : blue);
    auto video = record["youtube"].asString().unwrapOr("");
    if (video.starts_with("https://") || video.starts_with("http://")) {
        auto yt = CCSprite::createWithSpriteFrameName("gj_ytIcon_001.png");
        yt->setScale(17 / yt->getContentHeight());
        button(menu, yt, "dvs-video", 347, 14, [video](auto) { web::openLinkInBrowser(video); });
    }
}
