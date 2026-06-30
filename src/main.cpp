#include "DVListLayer.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/LevelSearchLayer.hpp>

using namespace geode::prelude;

// ==========================================
// Rank Indicator (Level Info Layer)
// ==========================================
class $modify(MyLevelInfoLayer, LevelInfoLayer) {
  struct Fields {
    TaskHolder<web::WebResponse> m_listener;
    int m_realDbPlace = 0;
    int m_gdLevelId = 0;
  };

  bool init(GJGameLevel *level, bool challenge) {
    if (!LevelInfoLayer::init(level, challenge))
      return false;

    m_fields->m_gdLevelId = level->m_levelID.value();

    auto trophy = CCSprite::create("top.png"_spr);
    trophy->setScale(0.45f);

    auto label = CCLabelBMFont::create("...", "goldFont.fnt");
    label->setScale(0.5f);
    label->setID("dvs-rank-label");

    auto btnContainer = CCNode::create();
    btnContainer->setID("dvs-btn-container");
    btnContainer->addChild(trophy);
    btnContainer->addChild(label);

    btnContainer->setLayout(RowLayout::create()
                                ->setGap(0.f)
                                ->setAutoScale(false)
                                ->setAutoGrowAxis(true)
                                ->setAxisAlignment(AxisAlignment::Center)
                                ->setCrossAxisAlignment(AxisAlignment::Center));
    btnContainer->updateLayout();

    auto btn = CCMenuItemSpriteExtra::create(
        btnContainer, this, menu_selector(MyLevelInfoLayer::onDVlistClick));
    btn->setID("dvs-btn");
    btn->setEnabled(false);

    auto winSize = CCDirector::get()->getWinSize();
    btn->setPosition(
        {winSize.width / 2.0f - 2.0f, winSize.height / 2.0f + 97.5f});

    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    menu->setID("dvs-list-menu");
    menu->addChild(btn);

    this->addChild(menu);

    std::string url =
        fmt::format("{}/api/level/{}", BASE_URL, m_fields->m_gdLevelId);

    m_fields->m_listener.spawn(
        web::WebRequest().get(url), [this](web::WebResponse res) {
          bool found = false;

          if (res.ok()) {
            auto jsonRes = res.json();
            if (jsonRes.isOk() && jsonRes.unwrap().isObject()) {
              auto jsonVal = jsonRes.unwrap();
              if (jsonVal.contains("success") &&
                  jsonVal["success"].asBool().unwrapOr(false)) {
                int displayPlace = jsonVal.contains("place")
                                       ? jsonVal["place"].asInt().unwrapOr(0)
                                       : 0;
                m_fields->m_realDbPlace =
                    jsonVal.contains("real_db_place")
                        ? jsonVal["real_db_place"].asInt().unwrapOr(0)
                        : 0;

                if (displayPlace > 0) {
                  found = true;
                  if (auto menu = this->getChildByID("dvs-list-menu")) {
                    if (auto btn = static_cast<CCMenuItemSpriteExtra *>(
                            menu->getChildByID("dvs-btn"))) {
                      if (auto container =
                              btn->getChildByID("dvs-btn-container")) {
                        if (auto lbl = static_cast<CCLabelBMFont *>(
                                container->getChildByID("dvs-rank-label"))) {
                          lbl->setString(
                              fmt::format("{}", displayPlace).c_str());
                          container->updateLayout();
                        }
                      }
                      btn->setEnabled(true);
                    }
                  }
                }
              }
            }
          }

          if (!found) {
            if (auto menu = this->getChildByID("dvs-list-menu")) {
              menu->removeFromParent();
            }
          }
        });

    return true;
  }

  void onDVlistClick(CCObject *sender) {
    if (m_fields->m_realDbPlace > 0) {
      std::string levelUrl =
          fmt::format("{}/level/{}/pc", BASE_URL, m_fields->m_gdLevelId);
      web::openLinkInBrowser(levelUrl);
    }
  }
};

// ==========================================
// Global List Button (Search Layer)
// ==========================================
class $modify(MyLevelSearchLayer, LevelSearchLayer) {
  bool init(int type) {
    if (!LevelSearchLayer::init(type))
      return false;

    if (auto filterMenu = this->getChildByID("other-filter-menu")) {
      auto dvsListSpr = CircleButtonSprite::createWithSprite("top.png"_spr);
      dvsListSpr->getTopNode()->setScale(1.1f);
      dvsListSpr->setScale(0.8f);

      auto dvsListBtn = CCMenuItemSpriteExtra::create(
          dvsListSpr, this, menu_selector(MyLevelSearchLayer::onDVSListBtn));
      dvsListBtn->setID("dvs-list-button");

      filterMenu->addChild(dvsListBtn);
      filterMenu->updateLayout();
    }

    return true;
  }

  void onDVSListBtn(CCObject *sender) {
    CCDirector::get()->pushScene(
        CCTransitionFade::create(0.5f, DVSListLayer::scene()));
  }
};
