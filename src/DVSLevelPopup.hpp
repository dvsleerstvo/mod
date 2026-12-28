#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/utils/web.hpp>

using namespace geode::prelude;

class DVSLevelPopup : public Popup {
public:
    static DVSLevelPopup* create(int gdLevelId);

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

    bool init(int gdLevelId);
    ButtonSprite* makeTab(bool mobile);
    void loadLevelData();
    void updateUI(const matjson::Value& data);
    void addRecord(const matjson::Value& record, size_t index);
};
