#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <functional>
#include "DVListLayer.hpp"

using namespace geode::prelude;

class DVSRegionSelectPopup : public geode::Popup {
public:
    static DVSRegionSelectPopup* create(const std::string& currentRegion, std::function<void(const std::string&)> onSelect);

protected:
    std::string m_currentRegion;
    std::function<void(const std::string&)> m_onSelect;

    bool init(const std::string& currentRegion, std::function<void(const std::string&)> onSelect);
    void createRegionCell(CCMenu* menu, const DVRegionInfo& region, CCPoint position, float width);
};
