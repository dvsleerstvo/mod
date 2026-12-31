#include "DVListLayer.hpp"
#include "DVPopupUI.hpp"
#include "DVSLevelPopup.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/LevelSearchLayer.hpp>

using namespace geode::prelude;

class $modify(MyLevelInfoLayer, LevelInfoLayer) {
  struct Fields {
    TaskHolder<web::WebResponse> m_listener;
    TaskHolder<web::WebResponse> m_mobileLookup;
    int m_gdLevelId = 0;
  };

  bool init(GJGameLevel *level, bool challenge) {
    if (!LevelInfoLayer::init(level, challenge))
      return false;

    m_fields->m_gdLevelId = level->m_levelID.value();
    if (m_fields->m_gdLevelId <= 0) return true;

    auto url = fmt::format("{}/api/level/{}/", BASE_URL, m_fields->m_gdLevelId);
    m_fields->m_listener.spawn(web::WebRequest().get(url), [this](web::WebResponse res) {
      if (!res.ok()) return;
      auto json = res.json();
      if (!json || !json.unwrap().isObject()) return;
      auto const& data = json.unwrap();
      if (!data["success"].asBool().unwrapOr(false) ||
          data["level_id"].asInt().unwrapOr(0) != m_fields->m_gdLevelId) return;

      // Only the PC rank is clear-based here. real_db_place is a catalog position.
      int pcRank = data["place"].asInt().unwrapOr(0);
      if (pcRank > 0) showDVBadge(pcRank, 0);
      checkMobileClears(pcRank);
    });
    return true;
  }

  void checkMobileClears(int pcRank) {
    auto url = fmt::format("{}/api/v2/levels/{}/?device=Mobile", BASE_URL, m_fields->m_gdLevelId);
    m_fields->m_mobileLookup.spawn(web::WebRequest().get(url), [this, pcRank](web::WebResponse res) {
      if (!res.ok()) return;
      auto json = res.json();
      if (!json || !json.unwrap().isObject()) return;
      auto const& data = json.unwrap();
      if (data["level_id"].asInt().unwrapOr(0) != m_fields->m_gdLevelId) return;
      auto const& records = data["victors"];
      if (!records.isArray()) return;
      for (size_t i = 0; i < records.size(); ++i) {
        if (records[i]["progress"].asInt().unwrapOr(0) == 100) {
          int mobileRank = data["rank"].asInt().unwrapOr(0);
          if (mobileRank > 0 || pcRank <= 0) showDVBadge(pcRank, mobileRank);
          return;
        }
      }
    });
  }

  void showDVBadge(int pcRank, int mobileRank) {
    auto badge = dv::popup::rankBadge(pcRank, mobileRank);
    badge->setScale(.62f);
    badge->setAnchorPoint({.5f, .5f});
    badge->setPosition({32.25f, 9.f});
    if (auto existing = getChildByIDRecursive("dvs-btn-container")) {
      existing->removeAllChildren();
      existing->addChild(badge);
      return;
    }
    auto btnContainer = CCNode::create();
    btnContainer->setID("dvs-btn-container");
    btnContainer->setContentSize({64.5f, 18.f});
    btnContainer->addChild(badge);

    auto btn = CCMenuItemExt::createSpriteExtra(btnContainer, [id = m_fields->m_gdLevelId, mobile = pcRank <= 0](auto) {
      if (auto popup = DVSLevelPopup::create(id, mobile)) popup->show();
    });
    btn->setID("dvs-btn");
    btn->m_scaleMultiplier = 1.02f;

    auto winSize = CCDirector::get()->getWinSize();
    btn->setPosition(
        {winSize.width / 2.0f - 2.0f, winSize.height / 2.0f + 97.5f});

    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    menu->setID("dvs-list-menu");
    menu->addChild(btn);

    this->addChild(menu);
  }
};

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
