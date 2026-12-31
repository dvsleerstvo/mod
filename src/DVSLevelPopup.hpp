#pragma once

#include <Geode/Geode.hpp>
#include <Geode/binding/LevelManagerDelegate.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/utils/web.hpp>

using namespace geode::prelude;

class DVSLevelPopup : public Popup, public LevelManagerDelegate {
public:
    static DVSLevelPopup* create(int gdLevelId, bool mobile = false, bool fromProfile = false);

private:
    int m_gdLevelId = 0;
    bool m_mobile = false;
    TaskHolder<web::WebResponse> m_listener;
    Label* m_name = nullptr;
    Label* m_creator = nullptr;
    Label* m_rank = nullptr;
    Label* m_summary = nullptr;
    Label* m_status = nullptr;
    Label* m_requirement = nullptr;
    Label* m_points = nullptr;
    Label* m_rating = nullptr;
    CCNode* m_retry = nullptr;
    ScrollLayer* m_scroll = nullptr;

    ButtonSprite* m_pcTab = nullptr;
    ButtonSprite* m_mobileTab = nullptr;

    CCMenuItemSpriteExtra* m_openLevel = nullptr;
    LevelManagerDelegate* m_previousDelegate = nullptr;
    std::string m_searchKey;
    bool init(int gdLevelId, bool fromProfile);
    void openLevel();
    void endLookup();
    void lookupTimedOut(float);
    void onExit() override;
    void loadLevelsFinished(CCArray* levels, const char* key, int type) override;
    void loadLevelsFailed(const char* key, int type) override;
    ButtonSprite* makeTab(bool mobile);
    void loadLevelData();
    void updateUI(const matjson::Value& data);
    void addRecord(const matjson::Value& record, size_t index);
};
