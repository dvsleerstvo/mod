#pragma once

#include <Geode/Geode.hpp>
#include <functional>

namespace dv {
    void openRankings(std::string region, bool mobile);
    void openRegion(const matjson::Value& row, bool mobile, std::function<void()> showPlayers);

    namespace rankings {
        std::string regionTitle(const std::string& code);
        void addFlag(cocos2d::CCNode* parent, const std::string& code, float x, float y, float height);
    }
}
