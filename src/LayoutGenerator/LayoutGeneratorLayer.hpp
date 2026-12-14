#pragma once

#include "../PoolObject/PoolEnums.hpp"
#include "../SpeedTimings/SpeedTimings.hpp"
#include <Geode/Geode.hpp>

using namespace geode::prelude;

class PlayerData;
class PlayerTrailData;
class PoolObject;

class LayoutGeneratorLayer : public CCLayer
{
public:
    static LayoutGeneratorLayer *create();

protected:
    bool m_isBuilding = false;

    float m_boundsCeil = 0.f;

    float m_boundsFloor = 0.f;

    bool m_canPlaceNextFrame = false;

    float m_elapsedTime = 0.f;

    // current time in the song, taken from the game's level time
    float m_songTime = 0.f;

    int m_fishId = 0;

    float m_gamemodePortalY = 0.f;

    int m_halfBeatCount = 0;

    // show a warning once per session when generating in platformer mode
    bool m_hasShownPlatformerWarning = false;

    bool m_hasTappedThisGamemode = false;

    bool m_isClickingLastFrame = false;

    const PoolObject *m_lastPlacedFish = nullptr;

    CCPoint m_lastPlacedFishPos;

    GameObject *m_lastPlacedJumpIndicator = nullptr;

    PoolState m_lastPlayerGamemode = PoolState::GAMEMODE_CUBE;

    CCPoint m_lastSpikeBottomPos;

    CCPoint m_lastSpikeTopPos;

    int m_placeAgainTimer = -1;

    std::unordered_set<int> m_placedObjectUniqueIds;

    // stores the player position to check if the playtest is paused
    // also has the benefit of not spamming objects in platformer
    CCPoint m_playerPosPauseCheck;

    std::vector<PlayerTrailData> m_playerTrail;

    PoolTap m_shouldTap = PoolTap::NO;

    int m_shouldTapTimer = -1;

    float m_tapBalance = 0.f;

    // custom speed changer timings (empty if disabled)
    bool m_useCustomSpeedTimings = false;

    std::vector<speed_timings::Timing> m_speedTimings;

    size_t m_speedTimingIndex = 0;

    // speed portal waiting to be placed, -1 if none
    int m_pendingSpeedObjectId = -1;

    int m_pendingSpeedState = 0;

    // frames to wait before retrying to place the pending speed portal
    int m_speedPortalCooldown = 0;

protected:
    bool init() override;

    void reset();

    // reads and parses the custom speed timings setting
    void loadSpeedTimings();

    // places the pending custom speed portal if possible, returns the placed fish
    const PoolObject *updateSpeedTimings(PlayerData *pd);

    // start building
    void buildStart();

    // stop building (via the EditorUI, which later calls playtestStopped)
    void buildStop();

    void update(float dt) override;

    // creates an object in the LevelEditorLayer and adds it to m_placedObjectUniqueIds
    GameObject *createObject(int key, CCPoint position);

    const PoolObject *fishLegally(PlayerData *pd, float dt, int excludeTags, int requireTap);

    void placeFish(PlayerData *pd, const PoolObject *fish, bool dedup = false, bool useLastY = false);

    void placeCreditText(std::string text, CCPoint pos);

    void placeDBlock(CCPoint pos);

    void placeDebugTrailBar(CCPoint pos);

    void placeDebugTrailClicking(CCPoint pos, bool isClicking);

    void placeJumpIndicator(CCPoint pos, int state);

    void placeLabel(std::string text, CCPoint pos);

    void placeSpikeBoundary(
        bool bottom,
        CCPoint bottomPos,
        bool top,
        CCPoint topPos,
        const PlayerTrailData &midTrail,
        float dedupDistance);

    void placeSpikeInBounds(CCPoint pos, const PlayerTrailData &trail, bool flipY);

    bool doesRectInterfereWithTrail(CCRect rect, float playerX, bool isBlock, bool isMini);

    void fillSpiderTrail(CCPoint pos);

    bool isOutOfBounds(float y, float height, bool hasUpperBound, float boundsCeil, float boundsFloor);

    bool isOutOfBounds(float y, float height, PlayerData *pd);

    bool isOutOfBounds(float y, float height, const PlayerTrailData &trail);

    GameObject *getObjectNearPoint(CCPoint point, float radius, int objectId = -1);

    CCRect getObjectRect(GameObject *obj);

public:
    bool getIsBuilding();

    void onBuildButton(CCObject *);

    void onSettingsButton(CCObject *);

    void onSpeedTimingsButton(CCObject *);

    void playtestStopped();
};
