#include "DVSLevelPopup.hpp"
#include "DVListLayer.hpp"
#include "DVText.hpp"
#include <Geode/binding/ProfilePage.hpp>

namespace {
    using dv::label;
    using dv::tr;
    constexpr ccColor3B ink{16, 21, 33}, card{32, 41, 60}, white{240, 244, 255};
    constexpr ccColor3B muted{164, 179, 205}, gold{255, 202, 87}, mint{91, 231, 183}, blue{116, 196, 255};
    constexpr float rowHeight = 26.f;

    NineSlice* panel(CCNode* parent, float x, float y, float w, float h, ccColor3B color, float radius = 5.f) {
        auto bg = NineSlice::create("dv-panel.png"_spr);
        bg->setScaleMultiplier(radius / 8.f);
        bg->setContentSize({w, h});
        bg->setColor(color);
        bg->setPosition({x, y});
        parent->addChild(bg);
        return bg;
    }

    CCSprite* icon(CCNode* parent, const char* file, float x, float y, float size, ccColor3B color) {
        auto sprite = CCSprite::create(file);
        sprite->setScale(size / sprite->getContentHeight());
        sprite->setColor(color);
        sprite->setPosition({x, y});
        parent->addChild(sprite);
        return sprite;
    }

    CCMenuItemSpriteExtra* button(CCMenu* menu, const char* id, float x, float y, float w, float h, auto callback) {
        auto node = CCNode::create();
        node->setContentSize({w, h});
        auto btn = CCMenuItemExt::createSpriteExtra(node, std::move(callback));
        btn->setID(id);
        btn->setPosition({x, y});
        menu->addChild(btn);
        return btn;
    }

    Label* metric(CCNode* parent, float x, const char* caption, ccColor3B color) {
        panel(parent, x, 203, 124, 44, card, 7);
        label(parent, caption, x, 193, 9.5f, 115, muted);
        return label(parent, "—", x, 210, 17, 114, color);
    }

    // Decimal fields from the API can be JSON strings as well as numbers.
    double number(const matjson::Value& value, double fallback = 0) {
        if (value.isNumber()) return value.asDouble().unwrapOr(fallback);
        if (value.isString()) {
            auto text = value.asString().unwrapOr("");
            return numFromString<double>(text).unwrapOr(fallback);
        }
        return fallback;
    }

    std::string decimal(double value) {
        if (value < 0) return "—";
        auto text = fmt::format("{:.1f}", value);
        if (dv::russian()) std::replace(text.begin(), text.end(), '.', ',');
        return text;
    }

    ccColor3B ratingColor(double rating) {
        if (rating < 0) return muted;
        if (rating < 5) return {255, 135, 135};
        return rating < 7.5 ? gold : mint;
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
    if (!Popup::init(414, 284, "dv-panel.png"_spr)) return false;
    m_gdLevelId = gdLevelId;
    setID("DVSLevelPopup");
    setOpacity(160);
    m_bgSprite->setColor({60, 73, 99});
    m_bgSprite->setScaleMultiplier(1.5f);
    panel(m_mainLayer, 207, 142, 412, 282, ink, 11);

    auto close = CCNode::create();
    close->setContentSize({24, 24});
    panel(close, 12, 12, 23, 23, card, 6);
    icon(close, "dv-close.png"_spr, 12, 12, 16, white);
    setCloseButtonSpr(close);
    m_closeBtn->setLayoutOptions(nullptr);
    m_closeBtn->setPosition({389, 258});

    panel(m_mainLayer, 42, 256, 56, 32, {58, 48, 34}, 7);
    icon(m_mainLayer, "top.png"_spr, 27, 256, 19, ccWHITE);
    m_rank = label(m_mainLayer, "—", 51, 256, 13, 30, gold);
    m_name = label(m_mainLayer, tr("Загрузка...", "Loading..."), 80, 264, 17, 158, white, 0);
    m_name->setID("dvs-level-name");
    m_creator = label(m_mainLayer, "", 80, 247, 9.5f, 160, muted, 0);
    m_pcTab = makeTab(false);
    m_mobileTab = makeTab(true);

    m_requirement = metric(m_mainLayer, 76, tr("Порог зачёта", "Required progress"), blue);
    m_points = metric(m_mainLayer, 207, tr("Очки за 100%", "Completion points"), gold);
    m_rating = metric(m_mainLayer, 338, tr("Средняя оценка", "Enjoyment"), mint);

    label(m_mainLayer, tr("Рекорды", "Records"), 15, 166, 13, 110, white, 0);
    m_summary = label(m_mainLayer, "", 399, 166, 10, 268, muted, 1);
    label(m_mainLayer, tr("Игрок", "Player"), 22, 148, 9, 110, muted, 0);
    label(m_mainLayer, tr("Попытки", "Attempts"), 203, 148, 9, 65, muted);
    label(m_mainLayer, tr("Оценка", "Rating"), 267, 148, 9, 52, muted);
    label(m_mainLayer, tr("Прогресс", "Progress"), 330, 148, 9, 58, muted);
    m_scroll = ScrollLayer::create({386, 102});
    m_scroll->setID("dvs-records");
    m_scroll->setPosition({207, 89});
    m_mainLayer->addChild(m_scroll);
    m_status = label(m_mainLayer, "", 207, 90, 12, 370, muted);
    m_retry = button(m_buttonMenu, "dvs-retry", 207, 70, 90, 22, [this](auto) { loadLevelData(); });
    panel(m_retry, 45, 11, 90, 22, card);
    label(m_retry, tr("Повторить", "Retry"), 45, 11, 11, 82, gold);

    auto copy = button(m_buttonMenu, "dvs-copy-id", 73, 20, 118, 24, [this](auto btn) {
        bool ok = clipboard::write(std::to_string(m_gdLevelId));
        auto text = static_cast<Label*>(btn->getChildByID("id-text"));
        text->setText(ok ? tr("ID скопирован", "ID copied") : tr("Ошибка", "Copy failed"));
        text->stopAllActions();
        text->runAction(CCSequence::create(CCDelayTime::create(1.4f), CallFuncExt::create([text, id = m_gdLevelId] {
            text->setText(fmt::format("ID {}", id));
        }), nullptr));
    });
    icon(copy, "dv-copy.png"_spr, 8, 12, 13, muted);
    label(copy, fmt::format("ID {}", gdLevelId), 20, 12, 10, 96, muted, 0)->setID("id-text");
    auto site = button(m_buttonMenu, "dvs-website", 344, 20, 112, 23, [this](auto) {
        web::openLinkInBrowser(fmt::format("{}/level/{}/{}", BASE_URL, m_gdLevelId, m_mobile ? "mobile" : "pc"));
    });
    panel(site, 56, 11.5f, 112, 23, {55, 47, 35}, 6);
    label(site, tr("Открыть на сайте", "View on website"), 48, 11.5f, 10, 86, gold);
    icon(site, "dv-external.png"_spr, 99, 11.5f, 11, gold);
    loadLevelData();
    return true;
}

DVSLevelPopup::Tab DVSLevelPopup::makeTab(bool mobile) {
    float width = mobile ? 76.f : 48.f;
    auto tab = button(m_buttonMenu, mobile ? "dvs-mobile" : "dvs-pc", mobile ? 334 : 269, 258, width, 24,
        [this, mobile](auto) {
            if (m_mobile == mobile) return;
            m_mobile = mobile;
            loadLevelData();
        });
    return {
        panel(tab, width / 2, 12, width, 24, card, 6),
        icon(tab, mobile ? "dv-phone.png"_spr : "dv-pc.png"_spr, 12, 12, 13, white),
        label(tab, mobile ? tr("Телефон", "Mobile") : tr("ПК", "PC"), width / 2 + 7, 12, 10, width - 23, white)
    };
}

void DVSLevelPopup::Tab::select(bool active) {
    bg->setColor(active ? gold : card);
    icon->setColor(active ? ink : muted);
    text->setColor(active ? ink : muted);
}

void DVSLevelPopup::loadLevelData() {
    m_pcTab.select(!m_mobile);
    m_mobileTab.select(m_mobile);
    m_scroll->m_contentLayer->removeAllChildren();
    m_scroll->setVisible(false);
    for (auto field : {m_rank, m_requirement, m_points, m_rating}) field->setText("—");
    m_rating->setColor(muted);
    m_summary->setText("");
    m_retry->setVisible(false);
    m_status->setVisible(true);
    m_status->setPositionY(90);
    m_status->setText(tr("Загрузка рекордов...", "Loading records..."));
    auto url = fmt::format("{}/api/v2/levels/{}/?device={}", BASE_URL, m_gdLevelId, m_mobile ? "Mobile" : "PC");
    m_listener.spawn(web::WebRequest().get(url), [this](web::WebResponse res) {
        auto data = res.json();
        if (res.ok() && data.isOk() && data.unwrap().isObject() && data.unwrap()["name"].isString()) {
            updateUI(data.unwrap());
            return;
        }
        if (m_creator->getText().empty()) m_name->setText(fmt::format("ID {}", m_gdLevelId));
        m_status->setPositionY(102);
        m_status->setText(res.code() == 404 ? tr("Уровень не найден", "Level not found")
            : tr("Не удалось загрузить данные", "Could not load level data"));
        m_retry->setVisible(true);
    });
}

void DVSLevelPopup::updateUI(const matjson::Value& data) {
    m_name->setText(data["name"].asString().unwrapOr("—"));
    m_creator->setText(fmt::format("{}: {}  •  {}: {}", tr("Автор", "By"), data["creator"].asString().unwrapOr("—"),
        tr("Проверил", "Verifier"), data["verifier"].asString().unwrapOr("—")));
    int rank = number(data["rank"]);
    if (rank > 0) m_rank->setText(fmt::format("#{}", rank));

    auto const& records = data["victors"];
    size_t total = records.isArray() ? records.size() : 0;
    size_t clears = 0;
    for (size_t i = 0; i < total; ++i) {
        if (number(records[i]["progress"]) == 100) ++clears;
    }
    if (rank > 0 || clears > 0) {
        int req = number(data[m_mobile ? "list_percentage_mobile" : "list_percentage_pc"]);
        if (req > 0) m_requirement->setText(fmt::format("{}%", req));
        m_points->setText(decimal(number(data[m_mobile ? "completion_points_mobile" : "completion_points_pc"], -1)));
        double rating = number(data["average_enjoyment"], -1);
        m_rating->setText(rating < 0 ? "—" : decimal(rating) + " / 10");
        m_rating->setColor(ratingColor(rating));
        m_summary->setText(fmt::format("{}: {}   •   {}: {}", tr("Прохождения", "Completions"), clears,
            tr("Прогресс", "Progress"), total - clears));
    } else {
        m_summary->setText(tr("Пока нет прохождений", "No completions yet"));
    }
    m_status->setVisible(!total);
    m_status->setText(m_mobile ? tr("На телефоне пока нет рекордов", "No mobile records yet")
                               : tr("На ПК пока нет рекордов", "No PC records yet"));
    if (!total) return;
    m_scroll->setVisible(true);
    m_scroll->m_contentLayer->setContentHeight(std::max(102.f, total * rowHeight - 2.f));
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
    cell->setContentSize({386, 24});
    auto content = m_scroll->m_contentLayer;
    cell->setPosition({0, content->getContentHeight() - index * rowHeight - 24});
    content->addChild(cell);
    panel(cell, 193, 12, 386, 24, first ? ccColor3B{57, 48, 35} : ccColor3B{27, 35, 52});
    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    cell->addChild(menu);
    auto profile = button(menu, "dvs-profile", 77, 12, 154, 24, [account](auto) {
        if (account > 0) ProfilePage::create(account, false)->show();
        else dv::noProfile();
    });
    float x = 8;
    if (!flag.empty()) {
        auto sprite = CCSprite::create(flag.c_str());
        sprite->setScale(std::min(17.f / sprite->getContentWidth(), 11.f / sprite->getContentHeight()));
        sprite->setPosition({16, 12});
        profile->addChild(sprite);
        x += 22;
    }
    if (first) {
        icon(profile, "dv-crown.png"_spr, x + 7, 12, 15, gold);
        x += 17;
    }
    label(profile, name, x, 12, 11, 154 - x, first ? gold : white, 0);
    int attempts = number(record["attempts"]);
    label(cell, attempts > 0 ? std::to_string(attempts) : "—", 189, 12, 10, 63, muted);
    int rating = number(record["enjoyment"], -1);
    label(cell, rating >= 0 ? fmt::format("{}/10", rating) : "—", 253, 12, 10, 54, ratingColor(rating));
    int progress = number(record["progress"], -1);
    label(cell, progress < 0 ? "—" : fmt::format("{}%", progress), 316, 12, 11, 54, progress == 100 ? mint : blue);
    auto video = record["youtube"].asString().unwrapOr("");
    if (video.starts_with("https://") || video.starts_with("http://")) {
        auto play = button(menu, "dvs-video", 368, 12, 30, 24, [video](auto) { web::openLinkInBrowser(video); });
        panel(play, 15, 12, 21, 15, {70, 39, 52}, 4);
        icon(play, "dv-play.png"_spr, 15, 12, 11, {255, 132, 145});
    }
}
