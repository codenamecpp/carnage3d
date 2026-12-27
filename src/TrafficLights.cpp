#include "stdafx.h"
#include "TrafficLights.h"
#include "GameMapManager.h"
#include "GameObjectsManager.h"
#include "Decoration.h"
#include "TimeManager.h"

TrafficLightsManager gTrafficLights;

const TrafficLightsManager::LightPhase TrafficLightsManager::Phases[] =
{
    {eLightColor_Green, 12},
    {eLightColor_Yellow, 5},
    {eLightColor_Red, 5},
    {eLightColor_Red, 12},
    {eLightColor_Red, 5},
    {eLightColor_Flash, 5},
};

static const int LightUpdateTicks = 8;
static const int JunctionStopUpdates = 3;
static const int LightHeight = 30; // pixels above floor of light block
static const int LineSearchBlocks = 9; // max distance to second line of junction with one line
static const int FixedArmsCount = 3; // position fixes change max 3 arms
static const int AxisX = 0;
static const int AxisY = 1;

static bool IsRoadBlock(const MapBlockInfo* mapBlock)
{
    // ground types after building are also road
    return (mapBlock->mGroundType == eGroundType_Road) || (mapBlock->mGroundType > eGroundType_Building);
}

static bool IsSameLane(const MapBlockInfo* mapBlock, const MapBlockInfo* otherBlock)
{
    return (mapBlock->mUpDirection == otherBlock->mUpDirection) && (mapBlock->mDownDirection == otherBlock->mDownDirection) &&
        (mapBlock->mLeftDirection == otherBlock->mLeftDirection) && (mapBlock->mRightDirection == otherBlock->mRightDirection);
}

void TrafficLightsManager::EnterWorld()
{
    mBlockLights.assign(MAP_DIMENSIONS * MAP_DIMENSIONS, -1);
    mJunctionsCount = 0;
    mLastPattern = 0;
    mUpdateTicks = 0;
    mIsFlashOn = false;
    mTicks.Reset();

    BuildJunctions();
}

void TrafficLightsManager::ClearWorld()
{
    mLights.clear();
    mArms.clear();
    mBlockLights.clear();
}

void TrafficLightsManager::UpdateFrame()
{
    mTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mTicks.NextTick())
    {
        if (++mUpdateTicks < LightUpdateTicks)
            continue;

        mUpdateTicks = 0;
        UpdateLights();
    }
}

void TrafficLightsManager::BuildJunctions()
{
    for (int mapy = 0; mapy < MAP_DIMENSIONS; ++mapy)
    {
        for (int mapx = 0; mapx < MAP_DIMENSIONS; ++mapx)
        {
            const int layer = GetLightLayer(mapx, mapy);
            if ((layer < 0) || IsJunctionBlock(mapx, mapy) || gGameMap.GetBlockInfo(mapx, mapy, layer)->mIsRailway)
                continue;

            AddJunction(glm::ivec2(mapx, mapy));
        }
    }
    gConsole.LogMessage(eLogMessage_Debug, "Traffic light junctions: %d, lights: %d", mJunctionsCount, (int) mLights.size());
}

void TrafficLightsManager::AddJunction(const glm::ivec2& startBlock)
{
    // arms are in flood fill order, start block is top left
    struct JunctionPattern
    {
        eJunctionShape mShape;
        int mArmsCount;
        eLineDirection mArms[4];
        eLightSide mSides[4];
    };
    static const JunctionPattern Patterns[] =
    {
        {eJunctionShape_VerticalLines, 1, {eLineDirection_Down}, {eLightSide_Left, eLightSide_Right}},
        {eJunctionShape_HorizontalLines, 1, {eLineDirection_Right}, {eLightSide_Top, eLightSide_Bottom}},
        {eJunctionShape_TopLeft, 2, {eLineDirection_Right, eLineDirection_Down}, {eLightSide_Top, eLightSide_Left}},
        {eJunctionShape_TopRight, 2, {eLineDirection_Right, eLineDirection_Down}, {eLightSide_Top, eLightSide_Right}},
        {eJunctionShape_BottomRight, 2, {eLineDirection_Down, eLineDirection_Left}, {eLightSide_Right, eLightSide_Bottom}},
        {eJunctionShape_BottomLeft, 2, {eLineDirection_Down, eLineDirection_Right}, {eLightSide_Left, eLightSide_Bottom}},
        {eJunctionShape_NoBottom, 3, {eLineDirection_Right, eLineDirection_Down, eLineDirection_Down}, {eLightSide_Top, eLightSide_Right, eLightSide_Left}},
        {eJunctionShape_NoLeft, 3, {eLineDirection_Right, eLineDirection_Down, eLineDirection_Left}, {eLightSide_Top, eLightSide_Right, eLightSide_Bottom}},
        {eJunctionShape_NoTop, 3, {eLineDirection_Down, eLineDirection_Right, eLineDirection_Up}, {eLightSide_Left, eLightSide_Bottom, eLightSide_Right}},
        {eJunctionShape_NoRight, 3, {eLineDirection_Right, eLineDirection_Down, eLineDirection_Right}, {eLightSide_Top, eLightSide_Left, eLightSide_Bottom}},
        {eJunctionShape_Cross, 4, {eLineDirection_Right, eLineDirection_Down, eLineDirection_Left, eLineDirection_Up}, {eLightSide_Top, eLightSide_Right, eLightSide_Bottom, eLightSide_Left}},
    };
    mBlockLights[startBlock.y * MAP_DIMENSIONS + startBlock.x] = (int) mLights.size();
    mArms.clear();
    const int startArmsCount = FloodJunction(startBlock);

    // first pattern with same arm directions
    int patternIndex = -1;
    for (int ipattern = 0; (ipattern < CountOf(Patterns)) && (patternIndex < 0); ++ipattern)
    {
        const JunctionPattern& pattern = Patterns[ipattern];
        if ((int) mArms.size() > pattern.mArmsCount)
            continue;

        patternIndex = ipattern;
        for (int iarm = 0; iarm < (int) mArms.size(); ++iarm)
        {
            if (mArms[iarm].mDirection != pattern.mArms[iarm])
            {
                patternIndex = -1;
                break;
            }
        }
    }

    // when no pattern matches, shape is top left and lights get sides of last pattern
    eJunctionShape shape = eJunctionShape_TopLeft;
    if (patternIndex >= 0)
    {
        // top and right lines have same arms as top and left lines, but only one arm is next to start block
        if ((Patterns[patternIndex].mShape == eJunctionShape_TopLeft) && (startArmsCount == 1))
        {
            ++patternIndex;
        }
        shape = Patterns[patternIndex].mShape;
        mLastPattern = patternIndex;
    }

    // junction with one line gets second line on its right or below it
    if ((shape == eJunctionShape_VerticalLines) || (shape == eJunctionShape_HorizontalLines))
    {
        const glm::ivec2 searchStep = GetLineStep((shape == eJunctionShape_VerticalLines) ? eLineDirection_Right : eLineDirection_Down);
        const glm::ivec2 floodOffset (-searchStep.y, -searchStep.x);
        for (int distance = 1; distance <= LineSearchBlocks; ++distance)
        {
            const glm::ivec2 searchBlock = startBlock + searchStep * distance;
            if (GetLightLayer(searchBlock.x, searchBlock.y) >= 0)
            {
                FloodJunction(searchBlock + floodOffset);
                break;
            }
        }
    }

    // move light positions to lane edge
    const int armsCount = (int) mArms.size();
    if (armsCount < FixedArmsCount)
    {
        mArms.resize(FixedArmsCount);
    }
    JunctionArm& arm0 = mArms[0];
    JunctionArm& arm1 = mArms[1];
    JunctionArm& arm2 = mArms[2];
    switch (shape)
    {
        case eJunctionShape_Cross:
        case eJunctionShape_NoLeft:
        case eJunctionShape_TopLeft:
        case eJunctionShape_TopRight:
            arm0.MoveBack(AxisX);
            arm1.MoveBack(AxisY);
        break;
        case eJunctionShape_NoBottom:
            arm0.MoveBack(AxisX);
            arm1.MoveBack(AxisY);
            arm2.MoveToRoadEnd(AxisY);
        break;
        case eJunctionShape_NoTop:
            arm0.MoveToRoadEnd(AxisY);
            arm1.MoveToRoadEnd(AxisX);
        break;
        case eJunctionShape_NoRight:
            arm0.MoveBack(AxisX);
            arm1.MoveToRoadEnd(AxisY);
            arm2.MoveToRoadEnd(AxisX);
        break;
        case eJunctionShape_BottomLeft:
            arm0.MoveBack(AxisY);
            arm1.MoveBack(AxisX);
        break;
        case eJunctionShape_BottomRight:
            arm0.MoveBack(AxisY);
            --arm1.mRoadStart.x;
        break;
        case eJunctionShape_VerticalLines:
            arm0.MoveBack(AxisY);
            arm1.MoveBack(AxisY);
        break;
        case eJunctionShape_HorizontalLines:
            arm0.MoveBack(AxisX);
            arm1.MoveBack(AxisX);
        break;
    }

    // one light for each arm, extra arms get top side
    const JunctionPattern& pattern = Patterns[mLastPattern];
    const bool isCycling = (shape != eJunctionShape_VerticalLines) && (shape != eJunctionShape_HorizontalLines);
    for (int iarm = 0; iarm < armsCount; ++iarm)
    {
        const JunctionArm& arm = mArms[iarm];
        const eLightSide side = (iarm < CountOf(pattern.mSides)) ? pattern.mSides[iarm] : eLightSide_Top;
        CreateLight(arm.mHasLaneChange ? arm.mLaneChange : arm.mRoadStart, side, isCycling);
    }
    ++mJunctionsCount;
}

int TrafficLightsManager::FloodJunction(const glm::ivec2& mapBlock)
{
    static const eLineDirection Directions[] =
    {
        eLineDirection_Right,
        eLineDirection_Down,
        eLineDirection_Left,
        eLineDirection_Up,
    };

    int armsCount = 0;
    for (eLineDirection direction: Directions)
    {
        const glm::ivec2 step = GetLineStep(direction);
        const glm::ivec2 nextBlock = mapBlock + step;
        if ((GetLightLayer(nextBlock.x, nextBlock.y) < 0) || IsJunctionBlock(nextBlock.x, nextBlock.y))
            continue;

        const int length = AddArm(direction, nextBlock);
        ++armsCount;
        FloodJunction(mapBlock + step * length);
    }
    return armsCount;
}

int TrafficLightsManager::AddArm(eLineDirection direction, const glm::ivec2& startBlock)
{
    const int lightIndex = (int) (mLights.size() + mArms.size());
    mArms.emplace_back();
    JunctionArm& arm = mArms.back();
    arm.mDirection = direction;

    const glm::ivec2 step = GetLineStep(direction);
    const MapBlockInfo* laneBlock = nullptr;
    bool isRoadEnded = false;
    int lastLayer = 0;
    int length = 0;
    for (glm::ivec2 mapBlock = startBlock;; mapBlock += step, ++length)
    {
        const int layer = GetLightLayer(mapBlock.x, mapBlock.y);
        if ((layer < 0) || IsJunctionBlock(mapBlock.x, mapBlock.y))
        {
            if (laneBlock && !isRoadEnded)
            {
                arm.mRoadEnd = glm::ivec3(mapBlock, lastLayer);
            }
            break;
        }

        lastLayer = layer;
        mBlockLights[mapBlock.y * MAP_DIMENSIONS + mapBlock.x] = lightIndex;

        const MapBlockInfo* blockInfo = gGameMap.GetBlockInfo(mapBlock, layer);
        if (IsRoadBlock(blockInfo))
        {
            if (laneBlock == nullptr)
            {
                arm.mRoadStart = glm::ivec3(mapBlock, layer);
            }
            else if (!IsSameLane(blockInfo, laneBlock))
            {
                arm.mHasLaneChange = true;
                arm.mLaneChange = glm::ivec3(mapBlock, layer);
            }
            laneBlock = blockInfo;
        }
        else if (laneBlock && !isRoadEnded)
        {
            isRoadEnded = true;
            arm.mRoadEnd = glm::ivec3(mapBlock, layer);
        }
    }
    return length;
}

void TrafficLightsManager::CreateLight(const glm::ivec3& lightBlock, eLightSide side, bool isCycling)
{
    // position in block is in pixels
    struct LightSideInfo
    {
        int mStartPhase;
        eLightColor mStartColor;
        int mPositionX;
        int mPositionY;
        int mDirection;
    };
    static const LightSideInfo SideInfo[] =
    {
        {0, eLightColor_Red, 63, 55, 512}, // eLightSide_Top
        {0, eLightColor_Red, 63, 8, 0}, // eLightSide_Bottom
        {3, eLightColor_Green, 55, 63, 768}, // eLightSide_Left
        {3, eLightColor_Green, 8, 63, 256}, // eLightSide_Right
    };
    const LightSideInfo& sideInfo = SideInfo[side];

    mLights.emplace_back();
    TrafficLight& light = mLights.back();
    light.mPhase = isCycling ? sideInfo.mStartPhase : 0;
    light.mJunction = mJunctionsCount;
    light.mIsCycling = isCycling;

    const glm::vec2 position = glm::vec2(lightBlock.x, lightBlock.y) + Convert::PixelsToMapUnits(glm::ivec2(sideInfo.mPositionX, sideInfo.mPositionY));
    const cxx::angle_t rotation = Convert::Fix16ToOrientation(sideInfo.mDirection);

    // light on slope is one block higher
    float lightHeight = lightBlock.z + Convert::PixelsToMapUnits(LightHeight);
    if (gGameMap.GetBlockInfo(lightBlock)->mSlopeType)
    {
        lightHeight += 1.0f;
    }

    GameObjectInfo lightInfo;
    lightInfo.mClassID = eGameObjectClass_Decoration;
    lightInfo.mAnimationData.SetFrames(gGameMap.mStyleData.GetSpriteIndex(eSpriteType_TrafficLight, eSpriteID_TrafficLight_Red), 4);
    light.mLight = gGameObjectsManager.CreateDecoration(Convert::MapUnitsToMeters(glm::vec3(position.x, lightHeight, position.y)), rotation, &lightInfo);
    light.mLight->ShowFrame(GetSpriteFrame(isCycling ? sideInfo.mStartColor : eLightColor_Green));

    GameObjectInfo shadowInfo;
    shadowInfo.mClassID = eGameObjectClass_Decoration;
    shadowInfo.mDrawOrder = eSpriteDrawOrder_GroundDecals;
    shadowInfo.mAnimationData.SetFrames(gGameMap.mStyleData.GetSpriteIndex(eSpriteType_TrafficLight, eSpriteID_TrafficLight_Shadow), 1);
    gGameObjectsManager.CreateDecoration(Convert::MapUnitsToMeters(glm::vec3(position.x, lightBlock.z, position.y)), rotation, &shadowInfo);
}

void TrafficLightsManager::UpdateLights()
{
    mIsFlashOn = !mIsFlashOn;
    for (TrafficLight& light: mLights)
    {
        light.mStopUpdates = std::max(light.mStopUpdates - 1, 0);
        if (light.mIsCycling && (++light.mPhaseUpdates >= Phases[light.mPhase].mUpdates))
        {
            light.mPhase = (light.mPhase + 1) % CountOf(Phases);
            light.mPhaseUpdates = 0;
        }
        light.mLight->ShowFrame(GetSpriteFrame(GetColor(light)));
    }
}

bool TrafficLightsManager::GetLight(int mapx, int mapy, int& junction, eLightColor& color) const
{
    if (mBlockLights.empty() || (mapx < 0) || (mapx >= MAP_DIMENSIONS) || (mapy < 0) || (mapy >= MAP_DIMENSIONS))
        return false;

    // block that is not in junction uses first light
    const int lightIndex = std::max(mBlockLights[mapy * MAP_DIMENSIONS + mapx], 0);
    if (lightIndex >= (int) mLights.size())
        return false;

    const TrafficLight& light = mLights[lightIndex];
    junction = light.mJunction;
    color = GetColor(light);
    return true;
}

void TrafficLightsManager::StopJunction(int mapx, int mapy)
{
    int junction = 0;
    eLightColor color;
    if (!GetLight(mapx, mapy, junction, color))
        return;

    for (TrafficLight& light: mLights)
    {
        if (light.mJunction == junction)
        {
            light.mStopUpdates = JunctionStopUpdates;
        }
    }
}

TrafficLightsManager::eLightColor TrafficLightsManager::GetColor(const TrafficLight& light)
{
    return (light.mStopUpdates > 0) ? eLightColor_Red : Phases[light.mPhase].mColor;
}

glm::ivec2 TrafficLightsManager::GetLineStep(eLineDirection direction)
{
    switch (direction)
    {
        case eLineDirection_Up: return glm::ivec2(0, -1);
        case eLineDirection_Down: return glm::ivec2(0, 1);
        case eLineDirection_Right: return glm::ivec2(1, 0);
        case eLineDirection_Left: return glm::ivec2(-1, 0);
    }
    return glm::ivec2(0);
}

int TrafficLightsManager::GetLightLayer(int mapx, int mapy) const
{
    if ((mapx < 0) || (mapx >= MAP_DIMENSIONS) || (mapy < 0) || (mapy >= MAP_DIMENSIONS))
        return -1;

    for (int layer = MAP_LAYERS_COUNT - 1; layer >= 0; --layer)
    {
        if (gGameMap.GetBlockInfo(mapx, mapy, layer)->mTrafficHint == eTrafficHint_TrafficLights)
            return layer;
    }
    return -1;
}

bool TrafficLightsManager::IsJunctionBlock(int mapx, int mapy) const
{
    return mBlockLights[mapy * MAP_DIMENSIONS + mapx] >= 0;
}

int TrafficLightsManager::GetSpriteFrame(eLightColor color) const
{
    switch (color)
    {
        case eLightColor_Red: return eSpriteID_TrafficLight_Red;
        case eLightColor_Yellow: return eSpriteID_TrafficLight_Yellow;
        case eLightColor_Flash: return mIsFlashOn ? eSpriteID_TrafficLight_Yellow : eSpriteID_TrafficLight_Off;
        case eLightColor_Green: break;
    }
    return eSpriteID_TrafficLight_Green;
}
