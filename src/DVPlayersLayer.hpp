#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/binding/LoadingCircle.hpp>
#include <Geode/utils/web.hpp>
#include "DVListLayer.hpp" // Нужно для BASE_URL

using namespace geode::prelude;

class DVSPlayersLayer : public cocos2d::CCLayer {
public:
    static DVSPlayersLayer* create();
    static cocos2d::CCScene* scene();

    void keyBackClicked() override;

protected:
    bool init() override;
    void loadPlayers();
    void createPlayerCell(const std::string& name, int rank, double score, bool isOnline, const std::string& activity, int accountID, const std::string& lastActive);

    void onBack(cocos2d::CCObject*);
    void onRefresh(cocos2d::CCObject*);
    void onPlayerClick(cocos2d::CCObject* sender);

    TaskHolder<web::WebResponse> m_listener;
    ScrollLayer* m_scrollLayer;
    LoadingCircle* m_loadingCircle;
};