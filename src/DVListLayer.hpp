#pragma once

#include <Geode/Geode.hpp>
#include <Geode/binding/CustomListView.hpp>
#include <Geode/binding/GameLevelManager.hpp>
#include <Geode/binding/GJListLayer.hpp>
#include <Geode/binding/GJSearchObject.hpp>
#include <Geode/binding/LoadingCircle.hpp>
#include <Geode/binding/SetIDPopup.hpp>
#include <Geode/utils/web.hpp>

using namespace geode::prelude;

// Global URL for the mod
static constexpr auto BASE_URL = "https://dvsleerstvo.ru";

inline bool hasCyrillic(const std::string& str) {
    for (unsigned char c : str) {
        if (c >= 0xD0 && c <= 0xDF) return true;
    }
    return false;
}

inline std::string getRegionFlagSprite(const std::string& regionCode) {
    if (regionCode == "PK") return "Flag_of_Primorsky_Krai.png"_spr;
    if (regionCode == "KHK") return "Flag_of_Khabarovsk_Krai.png"_spr;
    if (regionCode == "AO") return "Flag_of_Amur_Oblast.png"_spr;
    if (regionCode == "KK") return "Flag_of_Kamchatka_Krai.png"_spr;
    if (regionCode == "SO") return "Flag_of_Sakhalin_Oblast.png"_spr;
    if (regionCode == "MO") return "Flag_of_Magadan_Oblast.png"_spr;
    if (regionCode == "RB") return "Flag_of_Buryatia.png"_spr;
    if (regionCode == "ZK") return "Flag_of_Zabaykalsky_Krai.png"_spr;
    if (regionCode == "JAO") return "Flag_of_the_Jewish_Autonomous_Oblast.png"_spr;
    if (regionCode == "CHAO") return "Flag_of_Chukotka.png"_spr;
    if (regionCode == "RSYA") return "Flag_of_Sakha.png"_spr;
    return "";
}

struct DVRegionInfo {
    std::string code;
    std::string name;
    std::string flagSprite;
};

inline const std::vector<DVRegionInfo>& getDVRegions() {
    static const std::vector<DVRegionInfo> regions = {
        { "", "All Regions", "" },
        { "PK", "Primorsky Krai", "Flag_of_Primorsky_Krai.png"_spr },
        { "KHK", "Khabarovsk Krai", "Flag_of_Khabarovsk_Krai.png"_spr },
        { "AO", "Amur Oblast", "Flag_of_Amur_Oblast.png"_spr },
        { "RSYA", "Sakha (Yakutia)", "Flag_of_Sakha.png"_spr },
        { "RB", "Buryatia", "Flag_of_Buryatia.png"_spr },
        { "ZK", "Zabaykalsky Krai", "Flag_of_Zabaykalsky_Krai.png"_spr },
        { "KK", "Kamchatka Krai", "Flag_of_Kamchatka_Krai.png"_spr },
        { "SO", "Sakhalin Oblast", "Flag_of_Sakhalin_Oblast.png"_spr },
        { "MO", "Magadan Oblast", "Flag_of_Magadan_Oblast.png"_spr },
        { "JAO", "Jewish AO", "Flag_of_the_Jewish_Autonomous_Oblast.png"_spr },
        { "CHAO", "Chukotka AO", "Flag_of_Chukotka.png"_spr },
    };
    return regions;
}

struct DVSListLevel {
    int id;
    int levelID;
    std::string name;
    int placement;

    bool contains(std::string query) const {
        auto lowerName = string::toLower(this->name);
        auto lowerQuery = string::toLower(query);

        if (lowerName.find(lowerQuery) != std::string::npos) return true;
        else if (std::to_string(this->levelID) == query) return true;
        else return false;
    }
};

class DVSListLayer : public cocos2d::CCLayer, SetIDPopupDelegate, LevelManagerDelegate {
public:
    static DVSListLayer* create();
    static cocos2d::CCScene* scene();

    void loadList();
    void keyDown(cocos2d::enumKeyCodes, double d) override;
    void keyBackClicked() override;

    ~DVSListLayer() override;

protected:
    TaskHolder<web::WebResponse> m_listener;
    GJListLayer* m_levelList;
    cocos2d::CCMenu* m_searchBarMenu;
    geode::TextInput* m_searchBar;
    cocos2d::CCLabelBMFont* m_levelsCountLabel;
    cocos2d::CCLabelBMFont* m_pageLabel;
    CCMenuItemSpriteExtra* m_pageButton;
    CCMenuItemSpriteExtra* m_backButton;
    CCMenuItemSpriteExtra* m_leftButton;
    CCMenuItemSpriteExtra* m_rightButton;
    CCMenuItemSpriteExtra* m_regionButton;
    LoadingCircle* m_loadingCircle;

    size_t m_page = 0;
    size_t m_lvlsPerPage = 10;
    std::string m_query;
    std::string m_selectedRegion = "";
    std::vector<int> m_searchResults;
    std::vector<DVSListLevel> m_levelsCache;

    bool init() override;
    void failure(int code);
    void populateList(const std::string& query);
    void search();
    void page(size_t page);
    void setupPageInfo(gd::string, const char*) override;
    void showLoading();
    void onRegionSelect(cocos2d::CCObject* sender);
    void updateRegionButton();
    cocos2d::CCNode* createRegionButtonSprite();

    void loadLevelsFinished(cocos2d::CCArray* levels, const char* key, int) override;
    virtual void loadLevelsFailed(char const* key) override;
    void setIDPopupClosed(SetIDPopup*, int) override;
};
