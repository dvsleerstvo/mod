#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/binding/LoadingCircle.hpp>
#include <Geode/utils/web.hpp>
#include "DVListLayer.hpp"

using namespace geode::prelude;

class DVSLevelPopup : public geode::Popup {
public:
    static DVSLevelPopup* create(int gdLevelId);

protected:
    int m_gdLevelId = 0;
    std::string m_device = "PC";
    std::string m_cachedName = "";
    std::string m_cachedCreator = "";
    std::string m_cachedVerifier = "";
    TaskHolder<web::WebResponse> m_listener;
    
    LoadingCircle* m_loadingCircle = nullptr;
    ScrollLayer* m_scrollLayer = nullptr;
    CCScale9Sprite* m_scrollBg = nullptr;
    CCScale9Sprite* m_infoBarBg = nullptr;
    
    CCNode* m_titleContainer = nullptr;
    CCSprite* m_trophySprite = nullptr;
    CCLabelBMFont* m_rankLabel = nullptr;
    CCLabelBMFont* m_titleLabel = nullptr;
    CCLabelBMFont* m_creatorLabel = nullptr;
    CCLabelBMFont* m_statusLabel = nullptr;
    
    CCNode* m_statsContainer = nullptr;
    CCLabelBMFont* m_reqLabel = nullptr;
    CCLabelBMFont* m_pointsLabel = nullptr;
    CCNode* m_enjoymentNode = nullptr;
    CCSprite* m_enjoymentStar = nullptr;
    CCLabelBMFont* m_enjoymentLabel = nullptr;
    CCLabelBMFont* m_emptyVictorsLabel = nullptr;
    
    CCMenuItemToggler* m_deviceToggler = nullptr;

    bool init(int gdLevelId);
    void loadLevelData();
    void updateUI(const matjson::Value& data);
    void populateVictors(const matjson::Value& victorsArray);
    void createVictorCell(const matjson::Value& victor);

    void onDeviceToggle(CCObject* sender);
    void onWebClick(CCObject* sender);
    void onPlayerClick(CCObject* sender);
    void onVideoClick(CCObject* sender);
};
