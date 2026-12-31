#include "DVListLayer.hpp"
#include "DVPopupUI.hpp"
#include "DVSLevelPopup.hpp"
#include "DVSPlayerPopup.hpp"
#include <Geode/modify/ProfilePage.hpp>

using namespace geode::prelude;
using namespace dv::popup;

namespace {
    std::string place(int rank) {
        return rank > 0 ? std::to_string(rank) : "-";
    }

    void trophy(CCNode* parent, float x, float y, float height) {
        auto image = CCSprite::create("top.png"_spr);
        image->setScale(height / image->getContentHeight());
        image->setPosition({x, y});
        parent->addChild(image);
    }

    std::string regionName(const std::string& code) {
        for (auto const& region : getDVRegions()) {
            if (!code.empty() && code == region.code) return dv::russian() ? region.russianName : region.name;
        }
        return code.empty() ? tr("Регион не указан", "No region") : code;
    }
}

class DVSPlayerPopup : public Popup {
    int m_userID = 0;
    int m_accountID = 0;
    bool m_mobile = false;
    matjson::Value m_profile = nullptr;
    TaskHolder<web::WebResponse> m_request;
    TaskHolder<web::WebResponse> m_leaderboard;
    Label *m_rank = nullptr, *m_points = nullptr, *m_localRank = nullptr, *m_firsts = nullptr;
    Label *m_hardest = nullptr, *m_status = nullptr;
    Label *m_attemptsHeader = nullptr, *m_ratingHeader = nullptr, *m_progressHeader = nullptr;
    static constexpr float progressWidth = 62.f;
    ButtonSprite *m_pc = nullptr, *m_phone = nullptr, *m_clears = nullptr, *m_partials = nullptr;
    CCMenuItemSpriteExtra* m_retry = nullptr;
    ScrollLayer* m_scroll = nullptr;
    int m_regionPlaces[2] = {};

    void panel(float y, float height) {
        auto bg = NineSlice::create("GJ_square02.png");
        bg->setContentSize({382, height});
        bg->setPosition({205, y});
        bg->setColor(ccBLACK);
        bg->setOpacity(90);
        m_mainLayer->addChild(bg);
    }

    Label* metric(float x, const char* frame, const char* title, ccColor3B color, float iconOffset = 43.f) {
        icon(m_mainLayer, frame, x - iconOffset, 220, 19);
        big(m_mainLayer, title, x + 12, 228, .31f, 85);
        return big(m_mainLayer, "-", x + 12, 212, .46f, 87, color);
    }

    bool init(const matjson::Value& info, int accountID, bool mobile) {
        if (!Popup::init(410, 292)) return false;
        setID("DVSPlayerPopup");
        m_closeBtn->setScaleMultiplier(1.02f);
        m_userID = number(info["id"]);
        m_accountID = accountID;
        m_mobile = mobile;
        trophy(m_mainLayer, 32, 265, 28);
        m_rank = Label::create("-", "goldFont.fnt");
        m_rank->setPosition({66, 265});
        m_rank->setLimitLabelWidth(36, .74f, .15f);
        m_mainLayer->addChild(m_rank);
        big(m_mainLayer, info["username"].asString().unwrapOr("DV"), 205, 270, .76f, 224)->setID("dvs-player-name");
        auto region = info["region"].asString().unwrapOr("");
        label(m_mainLayer, regionName(region), 205, 250, 13, 233, {255, 240, 165});
        auto path = getRegionFlagSprite(region);
        if (!path.empty()) {
            if (auto flag = CCSprite::create(path.c_str())) {
                flag->setScale(std::min(36.f / flag->getContentWidth(), 23.f / flag->getContentHeight()));
                addRegionFlag(m_mainLayer, flag, {370, 265});
            }
        }
        panel(220, 39);
        m_points = metric(80, "GJ_pointsIcon_001.png", tr("Очки", "Points"), gold);
        m_localRank = metric(205, "GJ_completesIcon_001.png", tr("В регионе", "Region rank"), blue);
        m_firsts = metric(330, "gj_dailyCrown_001.png", tr("Первым виктором", "First clears"), green, 53.f);
        big(m_mainLayer, tr("Хардест", "Hardest"), 19, 189, .4f, 85, gold, 0);
        m_hardest = big(m_mainLayer, "-", 391, 189, .45f, 275, ccWHITE, 1);

        m_clears = caption(tr("Прохождения", "Completions"), 205);
        m_partials = caption(tr("Прогресс", "Progress"), 205);
        button(m_buttonMenu, m_clears, "dvs-player-clears", 112, 165, [this](auto) { showRecords(false); });
        button(m_buttonMenu, m_partials, "dvs-player-progress", 298, 165, [this](auto) { showRecords(true); });
        panel(93, 112);
        big(m_mainLayer, tr("Уровень", "Level"), 30, 138, .33f, 135, gold, 0);
        m_attemptsHeader = big(m_mainLayer, tr("Попытки", "Attempts"), 199 + progressWidth, 138, .32f, 65, gold);
        m_ratingHeader = big(m_mainLayer, tr("Оценка", "Rating"), 260 + progressWidth, 138, .32f, 52, gold);
        m_progressHeader = big(m_mainLayer, tr("Прогресс", "Progress"), 322, 138, .32f, 65, gold);
        m_progressHeader->setVisible(false);
        m_scroll = ScrollLayer::create({listWidth, 3 * rowHeight});
        m_scroll->setID("dvs-player-records");
        m_scroll->setPosition({205, 85});
        m_mainLayer->addChild(m_scroll);
        m_status = big(m_mainLayer, "", 205, 85, .45f, 345);
        m_retry = button(m_buttonMenu, caption(tr("Повторить", "Retry"), 110), "dvs-player-retry", 205, 68,
            [this](auto) { load(); });
        m_pc = caption(tr("ПК", "PC"), 56);
        m_phone = caption(tr("Мобайл", "Mobile"), 100);
        button(m_buttonMenu, m_pc, "dvs-player-pc", 44, 20, [this](auto) { selectDevice(false); });
        button(m_buttonMenu, m_phone, "dvs-player-mobile", 120, 20, [this](auto) { selectDevice(true); });
        if (accountID > 0) {
            button(m_buttonMenu, caption(tr("Профиль GD", "GD Profile"), 128, "GJ_button_02.png"), "dvs-player-gd", 227, 20,
                [accountID](auto) {
                    if (auto profile = ProfilePage::create(accountID, false)) profile->show();
                });
        }
        button(m_buttonMenu, caption(tr("На сайт", "Website"), 108, "GJ_button_02.png"), "dvs-player-site", 343, 20,
            [this](auto) { web::openLinkInBrowser(fmt::format("{}/user/{}", BASE_URL, m_userID)); });
        selectDevice(mobile);
        load();
        return true;
    }

    void load() {
        m_retry->setVisible(false);
        m_status->setPositionY(85);
        m_status->setText(tr("Загрузка профиля...", "Loading profile..."));
        auto url = fmt::format("{}/api/v2/users/{}/", BASE_URL, m_userID);
        m_request.spawn(web::WebRequest().get(url), [this](web::WebResponse res) {
            auto json = res.json();
            if (res.ok() && json.isOk() && json.unwrap().isObject()) {
                auto const& data = json.unwrap();
                if (number(data["id"]) == m_userID && number(data["gd_account_id"]) == m_accountID
                    && data["victors_on_pc"].isArray() && data["progress_on_pc"].isArray()
                    && data["victors_on_mobile"].isArray() && data["progress_on_mobile"].isArray()) {
                    m_profile = std::move(json).unwrap();
                    selectDevice(m_mobile);
                    return;
                }
            }
            m_status->setPositionY(102);
            m_status->setText(tr("Не удалось загрузить профиль", "Could not load profile"));
            m_retry->setVisible(true);
        });
    }

    void regionRank(double score) {
        auto region = m_profile["region"].asString().unwrapOr("");
        m_localRank->setText(place(m_regionPlaces[m_mobile]));
        if (region.empty() || score <= 0 || m_regionPlaces[m_mobile]) return;
        auto url = fmt::format("{}/api/v3/users/?device={}", BASE_URL, m_mobile ? "Mobile" : "PC");
        m_leaderboard.spawn(web::WebRequest().get(url), [this, region, score, mobile = m_mobile](web::WebResponse res) {
            auto json = res.json();
            if (!res.ok() || !json.isOk() || !json.unwrap().isArray()) return;
            auto const& players = json.unwrap();
            int rank = 1;
            bool found = false;
            for (size_t i = 0; i < players.size(); ++i) {
                auto const& player = players[i];
                if (player["region"].asString().unwrapOr("") != region) continue;
                if (number(player["id"]) == m_userID) found = true;
                else if (number(player[mobile ? "score_mobile" : "score_pc"]) > score) ++rank;
            }
            if (!found) return;
            m_regionPlaces[mobile] = rank;
            if (mobile == m_mobile) m_localRank->setText(place(rank));
        });
    }

    void selectDevice(bool mobile) {
        m_mobile = mobile;
        m_pc->updateBGImage(mobile ? "GJ_button_04.png" : "GJ_button_01.png");
        m_phone->updateBGImage(mobile ? "GJ_button_01.png" : "GJ_button_04.png");
        if (!m_profile.isObject()) return;
        auto const& clears = m_profile[mobile ? "victors_on_mobile" : "victors_on_pc"];
        auto const& progress = m_profile[mobile ? "progress_on_mobile" : "progress_on_pc"];
        m_rank->setText(place(number(m_profile[mobile ? "rank_mobile" : "rank_pc"])));
        double score = number(m_profile[mobile ? "score_mobile" : "score_pc"], -1);
        m_points->setText(decimal(score));
        regionRank(score);
        int firsts = 0;
        for (size_t i = 0; i < clears.size(); ++i) {
            if (clears[i]["is_first_victor"].asBool().unwrapOr(false)) ++firsts;
        }
        m_firsts->setText(std::to_string(firsts));
        auto hardest = m_profile[mobile ? "hardest_mobile_name" : "hardest_pc_name"].asString().unwrapOr("");
        if (hardest.empty() && clears.size()) hardest = clears[0]["level_detail"]["name"].asString().unwrapOr("");
        if (hardest.empty()) hardest = "-";
        m_hardest->setText(hardest);
        m_clears->setString(fmt::format("{} ({})", tr("Прохождения", "Completions"), clears.size()).c_str());
        m_partials->setString(fmt::format("{} ({})", tr("Прогресс", "Progress"), progress.size()).c_str());
        showRecords(!clears.size() && progress.size());
    }

    void showRecords(bool progress) {
        if (!m_profile.isObject()) return;
        m_clears->updateBGImage(progress ? "GJ_button_04.png" : "GJ_button_01.png");
        m_partials->updateBGImage(progress ? "GJ_button_01.png" : "GJ_button_04.png");
        float shift = progress ? 0.f : progressWidth;
        m_attemptsHeader->setPositionX(199 + shift);
        m_ratingHeader->setPositionX(260 + shift);
        m_progressHeader->setVisible(progress);
        auto const& rows = m_profile[progress ? (m_mobile ? "progress_on_mobile" : "progress_on_pc")
                                             : (m_mobile ? "victors_on_mobile" : "victors_on_pc")];
        auto content = m_scroll->m_contentLayer;
        content->removeAllChildren();
        m_status->setVisible(!rows.size());
        m_status->setText(progress ? tr("Пока нет прогрессов", "No progress yet") : tr("Пока нет прохождений", "No completions yet"));
        m_scroll->setVisible(rows.size() > 0);
        content->setContentHeight(std::max(3 * rowHeight, rows.size() * rowHeight));
        for (size_t i = 0; i < rows.size(); ++i) addRow(rows[i], i, progress);
        m_scroll->scrollToTop();
    }

    void addRow(const matjson::Value& record, size_t index, bool progress) {
        auto content = m_scroll->m_contentLayer;
        auto row = CCLayerColor::create(index % 2 ? ccColor4B{161,88,44,255} : ccColor4B{194,114,62,255}, listWidth, rowHeight - 1);
        row->setPosition({0, content->getContentHeight() - (index + 1) * rowHeight + 1});
        content->addChild(row);
        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        row->addChild(menu);
        auto const& level = record["level_detail"];
        int levelID = number(level["level_id"]);
        auto title = CCNode::create();
        float shift = progress ? 0.f : progressWidth;
        title->setContentSize({145 + shift, 26});
        bool first = record["is_first_victor"].asBool().unwrapOr(false);
        if (first) icon(title, "gj_dailyCrown_001.png", 13, 13, 14);
        big(title, level["name"].asString().unwrapOr("-"), first ? 24 : 9, 13, .43f, (first ? 120 : 135) + shift, first ? gold : ccWHITE, 0);
        auto link = button(menu, title, "dvs-player-level", title->getContentWidth() / 2, 13.5f, [levelID, mobile = m_mobile](auto) {
            if (auto popup = DVSLevelPopup::create(levelID, mobile, true)) popup->show();
        });
        link->setEnabled(levelID > 0);
        int attempts = number(record["attempts"]);
        label(row, attempts > 0 ? std::to_string(attempts) : "-", 179 + shift, 13.5f, 12, 61, ccWHITE);
        int rating = number(record["enjoyment"], -1);
        big(row, rating >= 0 ? fmt::format("{}/10", rating) : "-", 240 + shift, 13.5f, .36f, 50, ratingColor(rating));
        if (progress) {
            int percent = number(record["progress"], -1);
            big(row, percent < 0 ? "-" : fmt::format("{}%", percent), 302, 13.5f, .45f, 57, blue);
        }
        videoButton(menu, record["youtube"], "dvs-player-video", 347, 13.5f);
    }

public:
    static void open(const matjson::Value& info, int accountID, bool mobile) {
        auto popup = new DVSPlayerPopup();
        if (!popup->init(info, accountID, mobile)) {
            delete popup;
            return;
        }
        popup->autorelease();
        popup->show();
    }
};

void dv::openPlayer(const matjson::Value& info, bool mobile) {
    DVSPlayerPopup::open(info, number(info["gd_account_id"]), mobile);
}

class $modify(DVSProfilePage, ProfilePage) {
    struct Fields {
        TaskHolder<web::WebResponse> lookup;
    };

    void hideCoveredHint() {
        if (auto hint = m_mainLayer->getChildByID("my-stuff-hint")) hint->setVisible(false);
    }

    void loadPageFromUserInfo(GJUserScore* score) {
        ProfilePage::loadPageFromUserInfo(score);
        if (m_mainLayer->getChildByID("dvs-profile-menu")) hideCoveredHint();
    }

    bool init(int accountID, bool ownProfile) {
        if (!ProfilePage::init(accountID, ownProfile)) return false;
        if (m_accountID <= 0) return true;
        auto url = fmt::format("{}/api/v2/users/by_gd_id/?id={}", BASE_URL, m_accountID);
        m_fields->lookup.spawn(web::WebRequest().get(url), [this, id = m_accountID](web::WebResponse res) {
            auto json = res.json();
            if (!res.ok() || !json.isOk() || !json.unwrap().isObject() || id != m_accountID) return;
            auto const& info = json.unwrap();
            if (number(info["id"]) <= 0 || !info["username"].isString()) return;
            int pcRank = number(info["rank_pc"]);
            int mobileRank = number(info["rank_mobile"]);
            bool mobile = pcRank <= 0 && (mobileRank > 0 || info["has_mobile"].asBool().unwrapOr(false));
            auto menu = CCMenu::create();
            menu->setPosition({0, 0});
            menu->setID("dvs-profile-menu");
            m_mainLayer->addChild(menu, 10);
            hideCoveredHint();
            auto badge = rankBadge(pcRank, mobileRank);
            badge->setScale(.70f);
            auto center = CCDirector::get()->getWinSize() / 2;
            button(menu, badge, "dvs-player-btn", center.width + 139, center.height + 123,
                [info, id, mobile](auto) { DVSPlayerPopup::open(info, id, mobile); });
        });
        return true;
    }
};
