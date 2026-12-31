#include "DVRankings.hpp"
#include "DVRankingResponse.hpp"
#include "DVListLayer.hpp"
#include "DVPopupUI.hpp"
#include <set>

using namespace geode::prelude;
using namespace dv::popup;
using namespace dv::rankings;

namespace {
    class RegionPopup : public Popup {
        TaskHolder<web::WebResponse> m_request;
        Label *m_count = nullptr, *m_leader = nullptr, *m_status = nullptr;
        CCMenuItemSpriteExtra* m_retry = nullptr;
        std::string m_code;
        bool m_mobile = false;

        void load() {
            m_retry->setVisible(false);
            m_status->setText(tr("Загрузка...", "Loading..."));
            auto url = fmt::format("{}/api/v2/region/{}/", BASE_URL, m_code);
            m_request.spawn(web::WebRequest().get(url), [this](web::WebResponse res) {
                auto json = res.json();
                if (res.ok() && json.isOk() && json.unwrap().isObject() && display(json.unwrap())) return;
                m_retry->setVisible(true);
                m_status->setText(tr("Не удалось загрузить регион", "Could not load region"));
            });
        }

        bool display(const matjson::Value& data) {
            auto const& users = data["players"];
            auto const& records = data[m_mobile ? "victors_on_mobile" : "victors_on_pc"];
            if (data["region_code"].asString().unwrapOr("") != m_code || !users.isArray() || !records.isArray()) return false;
            auto summary = regionSummary(users, m_mobile);
            if (!summary) return false;
            m_count->setText(std::to_string(summary->count));
            m_leader->setText(summary->leader);
            std::set<int> levels;
            for (size_t i = 0; i < records.size() && levels.size() < 5; ++i) {
                auto const& record = records[i];
                if (!record.isObject() || positiveId(record["progress"]) != 100) continue;
                auto const& level = record["level_detail"];
                int id = positiveId(record["level"]);
                if (id <= 0 || !level.isObject() || !levels.insert(id).second) continue;
                auto bg = CCLayerColor::create(levels.size() % 2 ? ccColor4B{194,114,62,255} : ccColor4B{161,88,44,255}, 370, 21);
                bg->setPosition({20, 156.f - 22.f * levels.size()});
                m_mainLayer->addChild(bg);
                big(bg, std::to_string(levels.size()), 14, 10.5f, .4f, 20, gold);
                big(bg, level["name"].asString().unwrapOr("-"), 30, 10.5f, .42f, 185, ccWHITE, 0);
                big(bg, record["username_detail"]["username"].asString().unwrapOr("-"), 360, 10.5f, .39f, 136, blue, 1);
            }
            m_status->setVisible(levels.empty());
            m_status->setText(tr("Пока нет прохождений", "No completions yet"));
            return true;
        }

        Label* metric(float x, const char* text, const std::string& value, ccColor3B color) {
            big(m_mainLayer, text, x, 226, .32f, 112, gold);
            return big(m_mainLayer, value, x, 209, .46f, 114, color);
        }

    public:
        bool init(const matjson::Value& row, bool mobile, std::function<void()> showPlayers) {
            if (!Popup::init(410, 292)) return false;
            setID("DVRegionPopup");
            m_closeBtn->setScaleMultiplier(1.02f);
            m_code = row["region_code"].asString().unwrapOr("");
            m_mobile = mobile;
            addFlag(m_mainLayer, m_code, 46, 262, 24);
            big(m_mainLayer, regionTitle(m_code), 221, 269, .64f, 291);
            big(m_mainLayer, mobile ? tr("Мобайл", "Mobile") : tr("ПК", "PC"), 221, 249, .38f, 100, blue);
            for (auto [y, height] : {std::pair{218.f, 41.f}, std::pair{99.f, 119.f}}) {
                auto panel = NineSlice::create("GJ_square02.png");
                panel->setContentSize({382, height});
                panel->setPosition({205, y});
                panel->setColor(ccBLACK);
                panel->setOpacity(90);
                m_mainLayer->addChild(panel);
            }
            metric(80, tr("Место", "Rank"), std::to_string(positiveId(row["rank"])), gold);
            metric(205, tr("Очки", "Points"), decimal(number(row["total_score"])), green);
            m_count = metric(330, tr("Игроков", "Players"), "-", blue);
            big(m_mainLayer, tr("Лидер", "Leader"), 20, 187, .38f, 75, gold, 0);
            m_leader = big(m_mainLayer, "-", 391, 187, .42f, 280, ccWHITE, 1);
            big(m_mainLayer, tr("Хардест", "Hardest"), 20, 169, .38f, 75, gold, 0);
            big(m_mainLayer, hardestName(row["hardest_name"]), 391, 169, .42f, 280, ccWHITE, 1);
            m_status = big(m_mainLayer, "", 205, 110, .46f, 350);
            m_retry = button(m_buttonMenu, caption(tr("Повторить", "Retry"), 112), "dvs-region-retry", 205, 76,
                [this](auto) { load(); });
            button(m_buttonMenu, caption(tr("Игроки региона", "Region Players"), 182), "dvs-region-players", 205, 22,
                [this, showPlayers = std::move(showPlayers)](auto) {
                    showPlayers();
                    onClose(nullptr);
                });
            load();
            return true;
        }
    };
}

void dv::openRegion(const matjson::Value& row, bool mobile, std::function<void()> showPlayers) {
    auto popup = new RegionPopup();
    if (!popup->init(row, mobile, std::move(showPlayers))) {
        delete popup;
        return;
    }
    popup->autorelease();
    popup->show();
}
