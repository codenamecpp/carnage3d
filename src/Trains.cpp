#include "stdafx.h"
#include "Trains.h"
#include "Decoration.h"
#include "GameMapManager.h"
#include "GameObjectsManager.h"
#include "TimeManager.h"

TrainsManager gTrains;

static const int TrainMaxSpeed = 60; // pixels per 10 ticks
static const int StationWaitTicks = 100;
// pixels
static const int TrainStartDistance = 232; // from station to front wheels
static const int CarriageLength = 126;
static const int WheelsDistance = 86; // between front and rear wheels of carriage
static const int WheelsHeight = 4;
static const int ShortTurnLength = 49;
static const int LongTurnLength = 150;

static const int LongTurnBlocks = 3;
static const float ShortTurnRadius = 0.5f; // map units
static const float LongTurnRadius = 1.5f; // map units

static const MapBlockInfo* GetBlockInfo(const glm::ivec3& block)
{
    return gGameMap.GetBlockInfo(block.x, block.y, block.z);
}

static bool IsRailway(const glm::ivec3& block)
{
    return gGameMap.IsInsideMap(block) && GetBlockInfo(block)->mIsRailway;
}

static bool IsStation(eTrafficHint hint)
{
    return (hint == eTrafficHint_TrainStationStart) || (hint == eTrafficHint_TrainStationEnd);
}

// Get track height near edge of block, map units
// Height is rounded to slope step, which is 1/8 of block
static float GetTrackHeight(const glm::vec2& position, int layer)
{
    const float groundHeight = gGameMap.GetGroundHeight(Convert::MapUnitsToMeters(position), layer, false);
    return std::round(Convert::MetersToMapUnits(groundHeight) * 8.0f) / 8.0f;
}

// Straight block is first choice, next block can be one layer up or down
static bool MoveToNextBlock(glm::ivec3& block, glm::ivec2& direction)
{
    const glm::ivec2 side(-direction.y, direction.x);
    for (const glm::ivec2& nextDirection: {direction, side, -side})
    {
        for (int nextLayer: {block.z, block.z - 1, block.z + 1})
        {
            const glm::ivec3 nextBlock(glm::ivec2(block) + nextDirection, nextLayer);
            if (IsRailway(nextBlock))
            {
                block = nextBlock;
                direction = nextDirection;
                return true;
            }
        }
    }
    return false;
}

void TrainsManager::EnterWorld()
{
    mTicks.Reset();

    std::vector<glm::ivec3> knownBlocks;
    for (int mapy = 0; mapy < MAP_DIMENSIONS; ++mapy)
    for (int mapx = 0; mapx < MAP_DIMENSIONS; ++mapx)
    for (int layer = MAP_LAYERS_COUNT - 1; layer >= 0; --layer)
    {
        const glm::ivec3 startBlock(mapx, mapy, layer);
        if (!IsRailway(startBlock) || cxx::contains(knownBlocks, startBlock))
            continue;

        std::vector<TrackBlock> blocks;
        glm::ivec3 block = startBlock;
        glm::ivec2 direction(1, 0);
        while (cxx::push_back_if_unique(knownBlocks, block))
        {
            if (MoveToNextBlock(block, direction))
            {
                blocks.push_back({block, direction});
            }
        }
        if (block == startBlock)
        {
            AddTrack(blocks);
        }
    }
}

void TrainsManager::ClearWorld()
{
    mTracks.clear();
    mTrains.clear();
}

void TrainsManager::UpdateFrame()
{
    mTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mTicks.NextTick())
    {
        for (Train& currTrain: mTrains)
        {
            UpdateTrain(currTrain);
        }
    }

    for (const Train& currTrain: mTrains)
    {
        PlaceCarriages(currTrain);
    }
}

void TrainsManager::AddTrack(std::vector<TrackBlock> blocks)
{
    auto firstStation = std::find_if(blocks.begin(), blocks.end(), [](const TrackBlock& block)
    {
        return IsStation(GetBlockInfo(block.mBlock)->mTrafficHint);
    });
    if (firstStation == blocks.end())
        return;

    std::rotate(blocks.begin(), firstStation, blocks.end()); // track must not start in turn

    Track track;
    const int blocksCount = (int) blocks.size();
    for (int iblock = 0; iblock < blocksCount;)
    {
        const TrackBlock& block = blocks[iblock];
        const MapBlockInfo* blockInfo = GetBlockInfo(block.mBlock);
        const eTrafficHint hint = blockInfo->mTrafficHint;
        if (IsStation(hint))
        {
            TrainStation station;
            station.mDistance = track.mLength;
            // track on road is for trams, trams do not drive
            if ((hint == eTrafficHint_TrainStationStart) && (blockInfo->mGroundType != eGroundType_Road))
            {
                AddTrain((int) mTracks.size(), (int) track.mStations.size(), track.mLength + TrainStartDistance);
                station.mTrainsCount = 1;
            }
            track.mStations.push_back(station);
        }

        TrackPart part;
        part.mDirection = block.mDirection;
        part.mPosition = glm::vec2(block.mBlock) + 0.5f - part.mDirection * 0.5f;
        part.mDistance = track.mLength;
        part.mLength = PIXELS_PER_MAP_UNIT;

        // direction changes at next block, or at last block of long turn
        const bool isLongTurn = (hint == eTrafficHint_TrainTurnStart) || (hint == eTrafficHint_TrainTurnEnd);
        const glm::ivec2& endDirection = blocks[(iblock + (isLongTurn ? 2 : 1)) % blocksCount].mDirection;
        if (endDirection != block.mDirection)
        {
            part.mTurnDirection = endDirection;
            part.mTurnRadius = isLongTurn ? LongTurnRadius : ShortTurnRadius;
            part.mLength = isLongTurn ? LongTurnLength : ShortTurnLength;
        }
        part.mStartHeight = GetTrackHeight(part.mPosition + part.mDirection * 0.01f, block.mBlock.z);
        part.mEndHeight = GetTrackHeight(part.mPosition + part.mDirection * 0.99f, block.mBlock.z);
        track.mParts.push_back(part);
        track.mLength += part.mLength;
        iblock += isLongTurn ? LongTurnBlocks : 1;
    }
    mTracks.push_back(track);
}

void TrainsManager::AddTrain(int trackIndex, int stationIndex, int distance)
{
    auto create_sprite = [](int spriteID, eSpriteDrawOrder drawOrder)
    {
        GameObjectInfo objectInfo;
        objectInfo.mClassID = eGameObjectClass_Decoration;
        objectInfo.mDrawOrder = drawOrder;
        objectInfo.mAnimationData.SetFrames(gGameMap.mStyleData.GetSpriteIndex(eSpriteType_Train, spriteID), 1);
        return gGameObjectsManager.CreateDecoration(glm::vec3(0.0f), cxx::angle_t(), &objectInfo);
    };

    Train train;
    train.mTrackIndex = trackIndex;
    train.mStationIndex = stationIndex;
    train.mDistance = distance;
    for (int icarriage = 0; icarriage < CarriagesCount; ++icarriage)
    {
        const bool isFirst = (icarriage == 0);
        const bool isLast = (icarriage == CarriagesCount - 1);
        TrainCarriage& carriage = train.mCarriages[icarriage];
        carriage.mBody = create_sprite(isFirst ? eSpriteID_Train_FirstCarriage : eSpriteID_Train_Carriage, eSpriteDrawOrder_Car);
        carriage.mFrontWheels = create_sprite(isFirst ? eSpriteID_Train_FirstWheels : eSpriteID_Train_Wheels, eSpriteDrawOrder_MapObject);
        carriage.mRearWheels = create_sprite(isLast ? eSpriteID_Train_LastWheels : eSpriteID_Train_Wheels, eSpriteDrawOrder_MapObject);
    }
    mTrains.push_back(train);
}

void TrainsManager::UpdateTrain(Train& train)
{
    Track& track = mTracks[train.mTrackIndex];
    switch (train.mState)
    {
        case eTrainState_WaitAtStation:
            if (--train.mWaitTicks <= 0)
            {
                train.mState = eTrainState_WaitForNextStation;
            }
        break;
        case eTrainState_WaitForNextStation:
        {
            const int nextStationIndex = (train.mStationIndex + 1) % (int) track.mStations.size();
            if (track.mStations[nextStationIndex].mTrainsCount == 0)
            {
                --track.mStations[train.mStationIndex].mTrainsCount;
                ++track.mStations[nextStationIndex].mTrainsCount;
                train.mStationIndex = nextStationIndex;
                train.mState = eTrainState_Accelerate;
            }
        }
        break;
        case eTrainState_Accelerate:
            train.mSpeed = std::min(train.mSpeed + 1, TrainMaxSpeed);
        break;
        case eTrainState_Brake:
            if (train.mSpeed > 0)
            {
                --train.mSpeed;
            }
            else
            {
                train.mState = eTrainState_WaitAtStation;
                train.mWaitTicks = StationWaitTicks;
            }
        break;
    }

    train.mMoveDistance = train.mSpeed / 10;
    train.mDistance = (train.mDistance + train.mMoveDistance) % track.mLength;
    if (train.mState == eTrainState_Accelerate)
    {
        const int passedDistance = (train.mDistance - track.mStations[train.mStationIndex].mDistance + track.mLength) % track.mLength;
        if (passedDistance <= train.mMoveDistance)
        {
            train.mState = eTrainState_Brake;
        }
    }
}

void TrainsManager::PlaceCarriages(const Train& train)
{
    const Track& track = mTracks[train.mTrackIndex];
    float distance = train.mDistance - train.mMoveDistance * (1.0f - mTicks.GetTickFraction()); // smooth movement between ticks
    for (const TrainCarriage& currCarriage: train.mCarriages)
    {
        glm::vec2 frontDirection, rearDirection;
        const glm::vec3 frontPosition = GetTrackPosition(track, distance, frontDirection);
        const glm::vec3 rearPosition = GetTrackPosition(track, distance - WheelsDistance, rearDirection);

        currCarriage.mFrontWheels->SetPosition(frontPosition);
        currCarriage.mFrontWheels->SetOrientation(frontDirection);
        currCarriage.mRearWheels->SetPosition(rearPosition);
        currCarriage.mRearWheels->SetOrientation(rearDirection);

        // carriage is always drawn over its wheels
        const float onePixel = Convert::PixelsToMeters(1);
        currCarriage.mBody->SetMinSortHeight(std::max(currCarriage.mFrontWheels->GetSortHeight(), currCarriage.mRearWheels->GetSortHeight()) + onePixel);
        currCarriage.mBody->SetPosition((frontPosition + rearPosition) * 0.5f + glm::vec3(0.0f, onePixel, 0.0f));
        currCarriage.mBody->SetOrientation(glm::vec2(frontPosition.x - rearPosition.x, frontPosition.z - rearPosition.z));
        distance -= CarriageLength;
    }
}

glm::vec3 TrainsManager::GetTrackPosition(const Track& track, float distance, glm::vec2& direction)
{
    distance = cxx::repeat(distance, (float) track.mLength);
    auto nextPart = std::upper_bound(track.mParts.begin(), track.mParts.end(), distance, [](float value, const TrackPart& part)
    {
        return value < part.mDistance;
    });
    const TrackPart& part = *std::prev(nextPart);
    const float partProgress = (distance - part.mDistance) / part.mLength;

    glm::vec2 position = part.mPosition;
    direction = part.mDirection;
    if (part.mTurnRadius > 0.0f)
    {
        const float angle = partProgress * glm::half_pi<float>();
        position += (part.mDirection * std::sin(angle) + part.mTurnDirection * (1.0f - std::cos(angle))) * part.mTurnRadius;
        direction = part.mDirection * std::cos(angle) + part.mTurnDirection * std::sin(angle);
    }
    else
    {
        position += part.mDirection * partProgress;
    }
    const float height = glm::mix(part.mStartHeight, part.mEndHeight, partProgress) + Convert::PixelsToMapUnits(WheelsHeight);
    return Convert::MapUnitsToMeters(glm::vec3(position.x, height, position.y));
}
