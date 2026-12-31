#include "DVRankings.hpp"
#include "DVRankingResponse.hpp"
#include "DVPopupUI.hpp"
#include "DVSPlayerPopup.hpp"
#include "DVSRegionSelectPopup.hpp"
#include <Geode/binding/GJUserScore.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/SimplePlayer.hpp>
#include <Geode/ui/TextInput.hpp>
#include <unordered_set>

using namespace geode::prelude;
using namespace dv::popup;
using namespace dv::rankings;

namespace dv::rankings {
    std::string regionTitle(const std::string& code) {
        for (auto const& r : getDVRegions()) {
            if (r.code == code) return dv::russian() ? r.russianName : r.name;
        }
        return code;
    }

    void addFlag(CCNode* parent, const std::string& code, float x, float y, float height) {
        auto path = getRegionFlagSprite(code);
        if (path.empty()) return;
        auto flag = CCSprite::create(path.c_str());
        if (!flag) return;
        flag->setScale(std::min(height / flag->getContentHeight(), 1.65f * height / flag->getContentWidth()));
        addRegionFlag(parent, flag, {x, y});
    }

}

namespace {
    constexpr float width = 392, step = 27, viewport = 7 * step;
    constexpr float pointsX = 205, top6X = 262, hardestX = 340;

    std::string top6Text(std::optional<double> average) {
        if (!average) return "-";
        auto text = fmt::format("{:.2f}", *average);
        while (text.back() == '0') text.pop_back();
        if (text.back() == '.') text.pop_back();
        if (dv::russian()) std::replace(text.begin(), text.end(), '.', ',');
        return text;
    }

    class RankingsPopup : public Popup {
        bool m_mobile = false, m_ready = false, m_regions = false;
        bool m_top6 = false, m_reverse = false;
        std::string m_region;
        TaskHolder<web::WebResponse> m_request;
        std::vector<Player> m_players;
        struct CubeSlot {
            size_t row;
            int account;
            CCNode* title;
        };
        std::vector<CubeSlot> m_cubeSlots;
        std::unordered_set<int> m_requested;
        ScrollLayer* m_list = nullptr;
        TextInput* m_search = nullptr;
        Label *m_status = nullptr, *m_nameHeader = nullptr, *m_regionTitle = nullptr;
        Label *m_regionPoints = nullptr, *m_hardestHeader = nullptr;
        CCMenuItemSpriteExtra *m_pointsButton = nullptr, *m_top6Button = nullptr;
        CCSprite* m_sortArrow = nullptr;
        ButtonSprite *m_playerTab = nullptr, *m_regionTab = nullptr;
        ButtonSprite *m_filter = nullptr, *m_pc = nullptr, *m_phone = nullptr;
        CCMenuItemSpriteExtra *m_retry = nullptr, *m_filterButton = nullptr;

        void clearRows() {
            unschedule(schedule_selector(RankingsPopup::updateCubes));
            m_cubeSlots.clear();
            m_list->m_contentLayer->removeAllChildren();
        }

        // Read GD's own profile cache without taking over the active profile page's delegate.
        void updateCubes(float) {
            auto manager = GameLevelManager::get();
            auto game = GameManager::get();
            float top = m_list->getScrollFromTop();
            bool requested = false;
            for (auto& slot : m_cubeSlots) {
                if (!slot.title || (slot.row + 1) * step <= top || slot.row * step >= top + viewport) continue;
                auto score = manager->userInfoForAccountID(slot.account);
                if (!score) {
                    if (!requested && !manager->m_userInfoDelegate && m_requested.insert(slot.account).second) {
                        manager->getGJUserInfo(slot.account);
                        requested = true;
                    }
                    continue;
                }
                if (score->m_accountID != slot.account || score->m_playerCube <= 0 ||
                    score->m_playerCube > game->countForType(IconType::Cube)) continue;
                auto cube = SimplePlayer::create(score->m_playerCube);
                if (!cube) continue;
                cube->setID(fmt::format("dvs-rank-cube-{}-{}", slot.account, score->m_playerCube));
                cube->setColors(game->colorForIdx(score->m_color1), game->colorForIdx(score->m_color2));
                if (score->m_glowEnabled) cube->setGlowOutline(game->colorForIdx(
                    score->m_color3 >= 0 ? score->m_color3 : score->m_color2));
                else cube->disableGlowOutline();
                cube->setScale(.52f);
                cube->setPosition({11, 12});
                slot.title->addChild(cube);
                slot.title = nullptr;
            }
        }

        void updateSortArrow() {
            m_sortArrow->setPosition({14 + (m_top6 ? top6X : pointsX) + 21, 213});
            m_sortArrow->setRotation(m_top6 != m_reverse ? 90.f : -90.f);
        }

        void sortPlayers(bool top6) {
            m_search->unfocus();
            bool changed = m_top6 != top6;
            m_top6 = top6;
            m_reverse = !changed && !m_reverse;
            updateSortArrow();
            if (changed) load(m_mobile);
            else render();
        }

        void selectTab(bool regions) {
            m_regions = regions;
            m_playerTab->updateBGImage(regions ? "GJ_button_04.png" : "GJ_button_01.png");
            m_regionTab->updateBGImage(regions ? "GJ_button_01.png" : "GJ_button_04.png");
            m_search->unfocus();
            m_search->setEnabled(!regions);
            m_search->setVisible(!regions);
            m_filterButton->setVisible(!regions);
            m_regionTitle->setVisible(regions);
            m_regionPoints->setVisible(regions);
            m_pointsButton->setVisible(!regions);
            m_top6Button->setVisible(!regions);
            m_sortArrow->setVisible(!regions);
            m_nameHeader->setPositionX(regions ? 129 : 116);
            m_hardestHeader->setPositionX(regions ? 344 : 14 + hardestX);
            m_nameHeader->setText(regions ? tr("Регион", "Region") : tr("Игрок", "Player"));
            load(m_mobile);
        }

        void load(bool mobile) {
            m_search->unfocus();
            m_mobile = mobile;
            m_ready = false;
            m_players.clear();
            m_pc->updateBGImage(mobile ? "GJ_button_04.png" : "GJ_button_01.png");
            m_phone->updateBGImage(mobile ? "GJ_button_01.png" : "GJ_button_04.png");
            clearRows();
            m_list->setVisible(false);
            m_status->setVisible(true);
            m_status->setText(tr("Загрузка...", "Loading..."));
            m_retry->setVisible(false);
            auto path = m_regions ? "v2/regional-leaderboard" : "v3/users";
            auto url = fmt::format("{}/api/{}/?device={}", BASE_URL, path, mobile ? "Mobile" : "PC");
            if (!m_regions && m_top6) url += "&sort=top6";
            // TaskHolder cancels the previous callback on replacement and destruction.
            m_request.spawn(web::WebRequest().get(url), [this](web::WebResponse res) {
                auto json = res.json();
                if (!res.ok() || !json.isOk() || !json.unwrap().isArray()) return error();
                auto const& rows = json.unwrap();
                if (m_regions) return renderRegions(rows);
                for (size_t i = 0; i < rows.size(); ++i) {
                    auto player = readPlayer(rows[i], m_mobile);
                    if (!player) return error();
                    if (player->score > 0) m_players.push_back(std::move(*player));
                }
                m_ready = true;
                render();
            });
        }

        void error() {
            m_status->setText(tr("Не удалось загрузить рейтинг", "Could not load rankings"));
            m_retry->setVisible(true);
        }

        void prepare(size_t count) {
            clearRows();
            m_list->m_contentLayer->setContentHeight(std::max(viewport, count * step));
            m_status->setText(tr("Ничего не найдено", "No results"));
            m_status->setVisible(count == 0);
            m_list->setVisible(count > 0);
        }

        void renderRegions(const matjson::Value& rows) {
            for (size_t i = 0; i < rows.size(); ++i) {
                auto const& r = rows[i];
                if (!r.isObject() || r["region_code"].asString().unwrapOr("").empty() ||
                    !positiveId(r["rank"]) || !(r["total_score"].asDouble().unwrapOr(-1) >= 0)) return error();
            }
            prepare(rows.size());
            for (size_t i = 0; i < rows.size(); ++i) {
                auto const& r = rows[i];
                auto code = r["region_code"].asString().unwrapOr("");
                auto menu = row(i, positiveId(r["rank"]), number(r["total_score"]), hardestName(r["hardest_name"]));
                auto title = CCNode::create();
                title->setContentSize({167, 24});
                addFlag(title, code, 16, 12, 17);
                big(title, regionTitle(code), 36, 12, .43f, 130, ccWHITE, 0);
                button(menu, title, ("dvs-region-" + code).c_str(), 115, 13, [this, r, code](auto) {
                    dv::openRegion(r, m_mobile, [weak = WeakRef(this), code] {
                        if (auto self = weak.lock()) {
                            self->m_region = code;
                            self->m_search->setString("");
                            self->m_filter->setString(regionTitle(code).c_str());
                            self->selectTab(false);
                        }
                    });
                });
            }
            m_list->scrollToTop();
        }

        void render() {
            m_filter->setString(regionTitle(m_region).c_str());
            if (!m_ready || m_regions) return;
            auto rows = filterPlayers(m_players, m_region, m_search->getString(), m_top6, m_reverse);
            prepare(rows.size());
            for (size_t i = 0; i < rows.size(); ++i) {
                auto const& p = rows[i];
                auto title = CCNode::create();
                title->setContentSize({143, 24});
                if (p.account > 0) m_cubeSlots.push_back({i, p.account, title});
                addFlag(title, p.region, 36, 12, 14);
                big(title, p.name, 53, 12, .43f, 89, ccWHITE, 0);
                auto menu = row(i, p.rank, p.score, p.hardest, p.top6);
                auto id = fmt::format("dvs-rank-user-{}", p.id);
                button(menu, title, id.c_str(), 103, 13, [this, p, mobile = m_mobile](auto) {
                    m_search->unfocus();
                    auto info = matjson::makeObject({{"id", p.id}, {"username", p.name},
                        {"gd_account_id", p.account}, {"region", p.region}});
                    dv::openPlayer(info, mobile);
                });
            }
            m_list->scrollToTop();
            if (!m_cubeSlots.empty()) {
                updateCubes(0);
                schedule(schedule_selector(RankingsPopup::updateCubes), .25f);
            }
        }

        CCMenu* row(size_t i, int rank, double score, const std::string& hardest,
                    std::optional<double> top6 = std::nullopt) {
            auto content = m_list->m_contentLayer;
            auto color = i % 2 ? ccColor4B{161,88,44,255} : ccColor4B{194,114,62,255};
            auto bg = CCLayerColor::create(color, width, step - 1);
            bg->setPosition({0, content->getContentHeight() - (i + 1) * step + 1});
            content->addChild(bg);
            big(bg, std::to_string(rank), 15, 13, .47f, 27, rank <= 3 ? gold : ccWHITE);
            big(bg, decimal(score), m_regions ? 234 : pointsX, 13, .42f, m_regions ? 65 : 54, green);
            if (!m_regions) big(bg, top6Text(top6), top6X, 13, .4f, 51, blue);
            big(bg, hardest.empty() ? "-" : hardest, m_regions ? 330 : hardestX, 13, .39f, m_regions ? 115 : 96);
            auto menu = CCMenu::create();
            menu->setPosition({0, 0});
            bg->addChild(menu);
            return menu;
        }

    public:
        bool init(std::string region, bool mobile) {
            if (!Popup::init(420, 292)) return false;
            setID("DVRankingsPopup");
            m_closeBtn->setScaleMultiplier(1.02f);
            m_region = std::move(region);
            m_mobile = mobile;
            m_playerTab = caption(tr("Игроки", "Players"), 115);
            m_regionTab = caption(tr("Регионы", "Regions"), 115);
            button(m_buttonMenu, m_playerTab, "dvs-rank-players", 77, 267, [this](auto) { if (m_regions) selectTab(false); });
            button(m_buttonMenu, m_regionTab, "dvs-rank-regions", 183, 267, [this](auto) { if (!m_regions) selectTab(true); });
            m_pc = caption(tr("ПК", "PC"), 56);
            m_phone = caption(tr("Мобайл", "Mobile"), 100);
            button(m_buttonMenu, m_pc, "dvs-rank-pc", 285, 267, [this](auto) { if (m_mobile) load(false); });
            button(m_buttonMenu, m_phone, "dvs-rank-mobile", 358, 267, [this](auto) { if (!m_mobile) load(true); });
            m_regionTitle = big(m_mainLayer, tr("Рейтинг регионов", "Region Rankings"), 210, 237, .57f, 365, gold);
            m_search = TextInput::create(320.f, tr("Ник игрока", "Search player"), "bigFont-ru.fnt"_spr);
            m_search->setID("dvs-rank-search");
            m_search->setScale(.75f);
            m_search->setPosition({134, 237});
            m_search->setFontScale(dv::bigScale(.53f));
            m_search->setPlaceholderScale(dv::bigScale(.48f));
            m_search->setCommonFilter(CommonFilter::Text);
            m_search->setMaxCharCount(35);
            m_search->setCallback([this](auto const&) { render(); });
            m_mainLayer->addChild(m_search);
            m_filter = caption(regionTitle(m_region).c_str(), 178, "GJ_button_02.png");
            m_filterButton = button(m_buttonMenu, m_filter, "dvs-rank-filter", 334, 237, [this](auto) {
                m_search->unfocus();
                auto picker = DVSRegionSelectPopup::create(m_region, [this](auto const& code) {
                    m_region = code;
                    render();
                });
                if (picker) picker->show();
            });
            auto panel = NineSlice::create("GJ_square02.png");
            panel->setContentSize({width + 9, viewport + 24});
            panel->setPosition({210, 116});
            panel->setColor(ccBLACK);
            panel->setOpacity(90);
            m_mainLayer->addChild(panel);
            big(m_mainLayer, tr("Место", "Rank"), 31, 213, .32f, 32, gold);
            m_nameHeader = big(m_mainLayer, tr("Игрок", "Player"), 129, 213, .36f, 145, gold);
            m_regionPoints = big(m_mainLayer, tr("Очки", "Points"), 248, 213, .36f, 65, gold);
            m_hardestHeader = big(m_mainLayer, tr("Хардест", "Hardest"), 344, 213, .36f, 115, gold);
            auto sortButton = [this](const char* text, const char* id, float x, bool top6) {
                auto title = CCNode::create();
                title->setContentSize({55, 18});
                big(title, text, 26, 9, .36f, 35, gold);
                return button(m_buttonMenu, title, id, 14 + x, 213, [this, top6](auto) { sortPlayers(top6); });
            };
            m_pointsButton = sortButton(tr("Очки", "Points"), "dvs-rank-points", pointsX, false);
            m_top6Button = sortButton(tr("ТОП 6", "Top 6"), "dvs-rank-top6", top6X, true);
            m_sortArrow = icon(m_mainLayer, "GJ_arrow_03_001.png", 0, 0, 9);
            updateSortArrow();
            m_list = ScrollLayer::create({width, viewport});
            m_list->setStealingTouches(true);
            m_list->setPosition({210, 14 + viewport / 2});
            m_mainLayer->addChild(m_list);
            m_status = big(m_mainLayer, "", 210, 125, .45f, 370);
            m_retry = button(m_buttonMenu, caption(tr("Повторить", "Retry"), 120), "dvs-rank-retry", 210, 89,
                [this](auto) { load(m_mobile); });
            selectTab(false);
            return true;
        }
    };
}

void dv::openRankings(std::string region, bool mobile) {
    auto popup = new RankingsPopup();
    if (!popup->init(std::move(region), mobile)) {
        delete popup;
        return;
    }
    popup->autorelease();
    popup->show();
}
