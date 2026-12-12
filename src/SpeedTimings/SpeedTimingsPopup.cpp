#include "SpeedTimingsPopup.hpp"

#include <Geode/ui/Notification.hpp>

static const speed_timings::Speed ALL_SPEEDS[] = {
    speed_timings::Speed::SLOW, speed_timings::Speed::NORMAL, speed_timings::Speed::X2,
    speed_timings::Speed::X3, speed_timings::Speed::X4};

CCNode* createSpeedSprite(speed_timings::Speed speed) {
    const char* frame = "boost_02_001.png";
    switch (speed) {
        case speed_timings::Speed::SLOW: frame = "boost_01_001.png"; break;
        case speed_timings::Speed::NORMAL: frame = "boost_02_001.png"; break;
        case speed_timings::Speed::X2: frame = "boost_03_001.png"; break;
        case speed_timings::Speed::X3: frame = "boost_04_001.png"; break;
        case speed_timings::Speed::X4: frame = "boost_05_001.png"; break;
    }
    if (auto spr = CCSprite::createWithSpriteFrameName(frame)) return spr;
    // fallback if the sprite isn't loaded
    return CCLabelBMFont::create(speed_timings::toString(speed), "bigFont.fnt");
}

static void fitNode(CCNode* node, float maxWidth, float maxHeight) {
    auto size = node->getContentSize();
    if (size.width <= 0.f || size.height <= 0.f) return;
    node->setScale(std::min(maxWidth / size.width, maxHeight / size.height));
}

SpeedTimingsPopup* SpeedTimingsPopup::create() {
    auto ret = new SpeedTimingsPopup();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool SpeedTimingsPopup::init() {
    const CCSize size{380.f, 280.f};
    if (!Popup::init(size.width, size.height)) return false;
    setTitle("Speed Timings");

    load();

    // one menu covering the whole popup, children are positioned in popup coordinates
    m_menu = CCMenu::create();
    m_menu->ignoreAnchorPointForPosition(false);
    m_menu->setContentSize(size);
    m_mainLayer->addChildAtPosition(m_menu, Anchor::Center);

    // list of timings
    auto listBg = NineSlice::create("square02b_001.png", {0, 0, 80, 80});
    listBg->setColor({0, 0, 0});
    listBg->setOpacity(75);
    listBg->setContentSize({340.f, 125.f});
    listBg->setPosition({size.width / 2.f, 175.f});
    m_menu->addChild(listBg);

    m_listMenu = CCMenu::create();
    m_listMenu->ignoreAnchorPointForPosition(false);
    m_listMenu->setContentSize({340.f, 125.f});
    m_listMenu->setPosition({size.width / 2.f, 175.f});
    m_menu->addChild(m_listMenu);

    m_emptyLabel = CCLabelBMFont::create("No timings yet.\nThe generator will place\nspeed portals at random.",
                                         "bigFont.fnt");
    m_emptyLabel->setAlignment(kCCTextAlignmentCenter);
    m_emptyLabel->setScale(.4f);
    m_emptyLabel->setPosition({size.width / 2.f, 175.f});
    m_menu->addChild(m_emptyLabel);

    // page arrows
    auto prevSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    prevSpr->setScale(.5f);
    auto prevBtn = geode::cocos::CCMenuItemExt::createSpriteExtra(prevSpr, [this](auto) { onPage(-1); });
    prevBtn->setPosition({12.f, 175.f});
    m_menu->addChild(prevBtn);

    auto nextSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    nextSpr->setFlipX(true);
    nextSpr->setScale(.5f);
    auto nextBtn = geode::cocos::CCMenuItemExt::createSpriteExtra(nextSpr, [this](auto) { onPage(1); });
    nextBtn->setPosition({size.width - 12.f, 175.f});
    m_menu->addChild(nextBtn);

    m_pageLabel = CCLabelBMFont::create("", "goldFont.fnt");
    m_pageLabel->setScale(.4f);
    m_pageLabel->setPosition({size.width / 2.f, 105.f});
    m_menu->addChild(m_pageLabel);

    // time input
    auto timeLabel = CCLabelBMFont::create("Second:", "goldFont.fnt");
    timeLabel->setScale(.55f);
    timeLabel->setPosition({52.f, 78.f});
    m_menu->addChild(timeLabel);

    m_timeInput = geode::TextInput::create(80.f, "15.5");
    m_timeInput->setFilter("0123456789.:");
    m_timeInput->setPosition({130.f, 78.f});
    m_menu->addChild(m_timeInput);

    // speed selection, same look as the editor's speed popup
    float x = 200.f;
    for (auto speed : ALL_SPEEDS) {
        auto spr = createSpeedSprite(speed);
        fitNode(spr, 28.f, 26.f);
        auto btn = geode::cocos::CCMenuItemExt::createSpriteExtra(spr, [this, speed](auto) {
            m_selectedSpeed = speed;
            updateSpeedButtons();
        });
        btn->setPosition({x, 78.f});
        m_menu->addChild(btn);
        m_speedButtons.push_back({speed, btn});
        x += 36.f;
    }
    updateSpeedButtons();

    // add / clear buttons
    auto addBtn = geode::cocos::CCMenuItemExt::createSpriteExtra(ButtonSprite::create("Add", "goldFont.fnt", "GJ_button_01.png", .8f),
                                                   [this](auto) { onAdd(); });
    addBtn->setPosition({size.width / 2.f + 50.f, 30.f});
    m_menu->addChild(addBtn);

    auto clearBtn = geode::cocos::CCMenuItemExt::createSpriteExtra(
        ButtonSprite::create("Clear all", "goldFont.fnt", "GJ_button_06.png", .8f),
        [this](auto) { onClearAll(); });
    clearBtn->setPosition({size.width / 2.f - 60.f, 30.f});
    m_menu->addChild(clearBtn);

    rebuildList();
    return true;
}

void SpeedTimingsPopup::load() {
    auto result = speed_timings::parse(Mod::get()->getSettingValue<std::string>("speed-timings"));
    m_timings = result.timings;
}

void SpeedTimingsPopup::save() {
    std::stable_sort(m_timings.begin(), m_timings.end(),
                     [](auto& a, auto& b) { return a.time < b.time; });
    Mod::get()->setSettingValue<std::string>("speed-timings", speed_timings::serialize(m_timings));
}

void SpeedTimingsPopup::updateSpeedButtons() {
    for (auto& [speed, btn] : m_speedButtons) {
        bool selected = speed == m_selectedSpeed;
        if (auto rgba = typeinfo_cast<CCRGBAProtocol*>(btn->getNormalImage())) {
            rgba->setColor(selected ? ccColor3B{255, 255, 255} : ccColor3B{110, 110, 110});
        }
        btn->setScale(selected ? 1.15f : 1.f);
        btn->m_baseScale = btn->getScale();
    }
}

void SpeedTimingsPopup::rebuildList() {
    m_listMenu->removeAllChildren();

    int pageCount = std::max(1, ((int)m_timings.size() + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE);
    m_page = std::clamp(m_page, 0, pageCount - 1);
    m_pageLabel->setString(fmt::format("Page {}/{}", m_page + 1, pageCount).c_str());
    m_pageLabel->setVisible(pageCount > 1);
    m_emptyLabel->setVisible(m_timings.empty());

    const float rowHeight = 24.f;
    const float top = 125.f - 14.f;
    for (int i = 0; i < ROWS_PER_PAGE; i++) {
        size_t index = (size_t)(m_page * ROWS_PER_PAGE + i);
        if (index >= m_timings.size()) break;
        auto& timing = m_timings[index];
        float y = top - i * rowHeight;

        int total = (int)(timing.time * 100.f + .5f);
        auto text = fmt::format("{}:{:02}.{:02}  ({} sec)", total / 6000, (total / 100) % 60,
                                total % 100, speed_timings::formatTime(timing.time));
        auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
        label->setScale(.4f);
        label->setAnchorPoint({0.f, .5f});
        label->setPosition({15.f, y});
        m_listMenu->addChild(label);

        auto spr = createSpeedSprite(timing.speed);
        fitNode(spr, 26.f, 20.f);
        spr->setPosition({250.f, y});
        m_listMenu->addChild(spr);

        auto removeSpr = CCSprite::createWithSpriteFrameName("GJ_deleteIcon_001.png");
        removeSpr->setScale(.55f);
        auto removeBtn = geode::cocos::CCMenuItemExt::createSpriteExtra(
            removeSpr, [this, index](auto) { onRemove(index); });
        removeBtn->setPosition({315.f, y});
        m_listMenu->addChild(removeBtn);
    }
}

void SpeedTimingsPopup::onAdd() {
    float time;
    if (!speed_timings::parseTime(speed_timings::trim(std::string(m_timeInput->getString())), time)) {
        Notification::create("Enter a second, e.g. 15.5 or 1:05", NotificationIcon::Error)->show();
        return;
    }

    // replace a timing at the same second
    std::erase_if(m_timings, [time](auto& t) { return std::abs(t.time - time) < .005f; });
    m_timings.push_back({time, m_selectedSpeed});
    save();

    // jump to the page with the new timing
    for (size_t i = 0; i < m_timings.size(); i++) {
        if (m_timings[i].time == time) m_page = (int)i / ROWS_PER_PAGE;
    }
    m_timeInput->setString("");
    rebuildList();
}

void SpeedTimingsPopup::onRemove(size_t index) {
    if (index >= m_timings.size()) return;
    m_timings.erase(m_timings.begin() + index);
    save();
    rebuildList();
}

void SpeedTimingsPopup::onClearAll() {
    if (m_timings.empty()) return;
    geode::createQuickPopup("Clear all", "Remove all speed timings?", "Cancel", "Clear",
                            [this](FLAlertLayer*, bool clear) {
                                if (!clear) return;
                                m_timings.clear();
                                save();
                                rebuildList();
                            });
}

void SpeedTimingsPopup::onPage(int delta) {
    m_page += delta;
    rebuildList();
}
