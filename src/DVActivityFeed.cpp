#include "DVActivityFeed.hpp"
#include "DVListLayer.hpp"
#include "DVPopupUI.hpp"
#include "DVRankingResponse.hpp"
#include "DVSLevelPopup.hpp"
#include "DVSPlayerPopup.hpp"

using namespace geode::prelude;
using namespace dv::popup;

namespace {
    constexpr float width = 392, step = 27, viewport = 7 * step;
    constexpr float playerX = 49, levelX = 156, progressX = 238, deviceX = 291, dateX = 342, videoX = 379;

    struct Filter {
        const char* value = "all";
        ButtonSprite* selected = nullptr;
    };

    class ActivityFeedPopup : public Popup {
        Filter m_device, m_result;
        TaskHolder<web::WebResponse> m_request;
        ScrollLayer* m_list = nullptr;
        Label* m_status = nullptr;
        CCMenuItemSpriteExtra* m_retry = nullptr;

        void addFilter(Filter& group, const char* value, const char* text, const char* id, float x, int size) {
            auto image = caption(text, size, group.selected ? "GJ_button_04.png" : "GJ_button_01.png");
            if (!group.selected) group.selected = image;
            // ButtonSprite resets its parent's hitbox to the unscaled size on a background swap.
            auto area = CCNode::create();
            area->setContentSize(image->getScaledContentSize());
            image->setPosition(area->getContentSize() / 2);
            area->addChild(image);
            button(m_buttonMenu, area, id, x, 237, [this, &group, image, value](auto) {
                if (group.selected == image) return;
                group.selected->updateBGImage("GJ_button_04.png");
                group.selected = image;
                group.value = value;
                image->updateBGImage("GJ_button_01.png");
                load();
            });
        }

        void error() {
            m_status->setText(tr("Не удалось загрузить ленту", "Could not load feed"));
            m_retry->setVisible(true);
        }

        void load() {
            m_list->m_contentLayer->removeAllChildren();
            m_list->setVisible(false);
            m_retry->setVisible(false);
            m_status->setVisible(true);
            m_status->setText(tr("Загрузка...", "Loading..."));
            auto url = fmt::format("{}/api/v3/activity-feed/?device={}&type={}&limit=20",
                                   BASE_URL, m_device.value, m_result.value);
            m_request.spawn(web::WebRequest().get(url), [this](web::WebResponse res) {
                if (!res.ok()) return error();
                auto json = res.json();
                if (!json.isOk() || !json.unwrap().isArray()) return error();
                auto const& rows = json.unwrap();
                if (!rows.size()) {
                    m_status->setText(tr("Нет событий", "No events"));
                    return;
                }
                m_list->m_contentLayer->setContentHeight(std::max(viewport, rows.size() * step));
                for (size_t i = 0; i < rows.size(); ++i) {
                    if (!addRow(rows[i], i)) return error();
                }
                m_status->setVisible(false);
                m_list->setVisible(true);
                m_list->scrollToTop();
            });
        }

        bool addRow(const matjson::Value& event, size_t i) {
            auto const& user = event["user"];
            auto const& level = event["level"];
            auto player = user["username"].asString().unwrapOr("");
            auto name = level["name"].asString().unwrapOr("");
            int levelID = dv::rankings::positiveId(level["level_id"]);
            auto percent = event["progress"].asInt().unwrapOr(-1);
            auto device = event["device"].asString().unwrapOr("");
            if (!dv::rankings::positiveId(user["id"]) || player.empty() || name.empty() ||
                percent < 0 || percent > 100 || (device != "PC" && device != "Mobile")) return false;
            bool mobile = device == "Mobile";
            auto stamp = event["created_at"].asString().unwrapOr("");
            auto date = stamp.size() >= 10 ? stamp.substr(8, 2) + "." + stamp.substr(5, 2) : "-";
            auto content = m_list->m_contentLayer;
            auto color = i % 2 ? ccColor4B{161,88,44,255} : ccColor4B{194,114,62,255};
            auto row = CCLayerColor::create(color, width, step - 1);
            row->setPosition({0, content->getContentHeight() - (i + 1) * step + 1});
            content->addChild(row);
            auto menu = CCMenu::create();
            menu->setPosition({0, 0});
            row->addChild(menu);
            auto link = [menu](std::string text, float x, float w, std::string id, auto callback) {
                auto area = CCNode::create();
                area->setContentSize({w, 24});
                big(area, text, w / 2, 12, .43f, w - 5);
                button(menu, area, id.c_str(), x, 13, callback);
            };
            link(player, playerX, 94, fmt::format("dvs-feed-user-{}", i),
                [user, mobile](auto) { dv::openPlayer(user, mobile); });
            if (levelID) {
                link(name, levelX, 114, fmt::format("dvs-feed-level-{}", i), [levelID, mobile](auto) {
                    if (auto popup = DVSLevelPopup::create(levelID, mobile)) popup->show();
                });
            } else {
                big(row, name, levelX, 13, .43f, 109);
            }
            big(row, fmt::format("{}%", percent), progressX, 13, .45f, 44, percent == 100 ? green : gold);
            big(row, mobile ? tr("Мобайл", "Mobile") : tr("ПК", "PC"), deviceX, 13, .38f, 56, blue);
            big(row, date, dateX, 13, .37f, 41);
            videoButton(menu, event["video"], fmt::format("dvs-feed-video-{}", i).c_str(), videoX, 13);
            return true;
        }

    public:
        bool init() {
            if (!Popup::init(420, 292)) return false;
            setID("DVActivityFeedPopup");
            m_closeBtn->setScaleMultiplier(1.02f);
            big(m_mainLayer, tr("Лента событий", "Activity Feed"), 210, 268, .68f, 350, gold);
            addFilter(m_device, "all", tr("Все", "All"), "dvs-feed-all-devices", 38, 47);
            addFilter(m_device, "pc", tr("ПК", "PC"), "dvs-feed-pc", 88, 42);
            addFilter(m_device, "mobile", tr("Мобайл", "Mobile"), "dvs-feed-mobile", 152, 86);
            addFilter(m_result, "all", tr("Все", "All"), "dvs-feed-all-results", 232, 47);
            addFilter(m_result, "100", "100%", "dvs-feed-clears", 287, 57);
            addFilter(m_result, "record", tr("Прогресс", "Progress"), "dvs-feed-progress", 363, 98);
            auto panel = NineSlice::create("GJ_square02.png");
            panel->setContentSize({width + 9, viewport + 24});
            panel->setPosition({210, 116});
            panel->setColor(ccBLACK);
            panel->setOpacity(90);
            m_mainLayer->addChild(panel);
            big(m_mainLayer, tr("Игрок", "Player"), 14 + playerX, 213, .36f, 100, gold);
            big(m_mainLayer, tr("Уровень", "Level"), 14 + levelX, 213, .36f, 120, gold);
            big(m_mainLayer, "%", 14 + progressX, 213, .36f, 44, gold);
            big(m_mainLayer, tr("Девайс", "Device"), 14 + deviceX, 213, .36f, 56, gold);
            big(m_mainLayer, tr("Дата", "Date"), 14 + dateX, 213, .36f, 41, gold);
            m_list = ScrollLayer::create({width, viewport});
            m_list->setStealingTouches(true);
            m_list->setPosition({210, 14 + viewport / 2});
            m_mainLayer->addChild(m_list);
            m_status = big(m_mainLayer, "", 210, 125, .45f, 370);
            m_retry = button(m_buttonMenu, caption(tr("Повторить", "Retry"), 120), "dvs-feed-retry", 210, 89,
                [this](auto) { load(); });
            load();
            return true;
        }
    };
}

void dv::openActivityFeed() {
    auto popup = new ActivityFeedPopup();
    if (!popup->init()) {
        delete popup;
        return;
    }
    popup->autorelease();
    popup->show();
}
