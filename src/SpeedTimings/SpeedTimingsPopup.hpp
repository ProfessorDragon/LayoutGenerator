#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

#include "SpeedTimings.hpp"

using namespace geode::prelude;

// In-editor popup for choosing at which second the generator places a speed portal
class SpeedTimingsPopup : public geode::Popup {
   public:
    static SpeedTimingsPopup* create();

   protected:
    static constexpr int ROWS_PER_PAGE = 5;

    std::vector<speed_timings::Timing> m_timings;

    speed_timings::Speed m_selectedSpeed = speed_timings::Speed::X2;

    int m_page = 0;

    CCMenu* m_menu = nullptr;

    CCMenu* m_listMenu = nullptr;

    CCLabelBMFont* m_emptyLabel = nullptr;

    CCLabelBMFont* m_pageLabel = nullptr;

    geode::TextInput* m_timeInput = nullptr;

    std::vector<std::pair<speed_timings::Speed, CCMenuItemSpriteExtra*>> m_speedButtons;

    bool init();

    void load();

    void save();

    void rebuildList();

    void updateSpeedButtons();

    void onAdd();

    void onRemove(size_t index);

    void onClearAll();

    void onPage(int delta);
};

// sprite of the speed portal arrows, like in the editor's "Select Speed" popup
CCNode* createSpeedSprite(speed_timings::Speed speed);
