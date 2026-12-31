#include "stdafx.h"
#include "Trains.h"
#include "AudioManager.h"
#include "CarnageGame.h"
#include "Decoration.h"
#include "GameMapManager.h"
#include "GameObjectHelpers.h"
#include "GameObjectsManager.h"
#include "Obstacle.h"
#include "Pedestrian.h"
#include "PhysicsBody.h"
#include "PhysicsManager.h"
#include "TimeManager.h"
#include "TrafficManager.h"
#include "Vehicle.h"

TrainsManager gTrains;

static const int TrainMaxSpeed = 60; // pixels per 10 ticks
static const int DriverMaxSpeed = 80; // player drives
static const int StationWaitTicks = 100;
static const int DoorsClosedFrame = 7;
static const int DoorsOpenFrame = 6;
static const int MaxPassengers = 15; // get off at one station
static const int PassengersExitTicks = 100;
static const float MotorSoundGain = 0.7f;
// pixels
static const int TrainStartDistance = 232; // from station to front wheels
static const int CarriageLength = 126;
static const int WheelsDistance = 86; // between front and rear wheels of carriage
static const int WheelsHeight = 4;
static const float DoorDistance = 17.5f; // from middle of carriage
static const int CarriageWidth = 48;
static const int PassengerDistance = 20; // from middle of carriage
static const int MaxEnterDistance = 84; // from pedestrian to carriage
static const int WheelsHitDistance = 23; // half size of box
static const int TrainsHitDistance = 56; // from wheels to middle or wheels of other train
static const int ShortTurnLength = 49;
static const int LongTurnLength = 150;

static const int LongTurnBlocks = 3;
static const float ShortTurnRadius = 0.5f; // map units
static const float LongTurnRadius = 1.5f; // map units

static bool IsRailway(const glm::ivec3& block)
{
    return gGameMap.IsInsideMap(block) && gGameMap.GetBlockInfo(block)->mIsRailway;
}

// @returns 1 for right side of carriage, -1 for left side
static float GetDoorSide(int doorIndex)
{
    return (doorIndex == 0) ? 1.0f : -1.0f;
}

static glm::vec3 GetPointBesideCarriage(Decoration* carriage, int doorIndex, int distancePixels)
{
    return carriage->mTransform.GetPoint(glm::vec3(0.0f, 0.0f, Convert::PixelsToMeters(distancePixels) * GetDoorSide(doorIndex)), eTransformSpace_World);
}

static bool HasPlatform(Decoration* carriage, int doorIndex)
{
    // platform is one block away from track
    const glm::vec3 position = GetPointBesideCarriage(carriage, doorIndex, PIXELS_PER_MAP_UNIT);
    return gGameMap.GetBlockAtPosition(position)->mGroundType == eGroundType_Pawement;
}

// Pedestrian cannot walk through a fence at platform edge
static bool IsFenceBesideCarriage(Decoration* carriage, int doorIndex)
{
    const int edgeDistance = PIXELS_PER_MAP_UNIT / 2;
    const glm::vec3 edge = GetPointBesideCarriage(carriage, doorIndex, edgeDistance);
    const glm::vec2 edgeExtents { Convert::PixelsToMeters(edgeDistance - PassengerDistance) };
    return gGameMap.IsFenceInBox(glm::vec2(edge.x, edge.z), edgeExtents, GameMapManager::GetLayerAtPosition(edge));
}

static bool CanLeaveCarriage(Decoration* carriage, int doorIndex)
{
    return HasPlatform(carriage, doorIndex) && !IsFenceBesideCarriage(carriage, doorIndex);
}

static glm::vec3 GetExitPosition(Decoration* carriage, int doorIndex)
{
    glm::vec3 position = GetPointBesideCarriage(carriage, doorIndex, PassengerDistance);
    position.y = gGameMap.GetHeightAtPosition(position);
    return position;
}

static cxx::angle_t GetExitDirection(Decoration* carriage, int doorIndex)
{
    return carriage->mTransform.mOrientation + cxx::angle_t::from_degrees(90.0f * GetDoorSide(doorIndex));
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
    mHasDestroyedTrain = false;
    mElectricBlocks.clear();
}

void TrainsManager::UpdateFrame()
{
    mTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mTicks.NextTick())
    {
        for (Train& currTrain: mTrains)
        {
            UpdateTrain(currTrain);
            PlaceCarriages(currTrain);
            UpdateMotorSound(currTrain);
        }
        for (Train& currTrain: mTrains)
        {
            HitObjects(currTrain);
            HitOtherTrains(currTrain);
        }
        for (Train& currTrain: mTrains)
        {
            if (currTrain.mIsWrecked)
            {
                DestroyTrain(currTrain);
            }
        }
        cxx::erase_elements_if(mTrains, [](const Train& train) { return train.mIsWrecked; });
    }

    for (const Train& currTrain: mTrains)
    {
        PlaceCarriages(currTrain);
    }
}

bool TrainsManager::EnterTrain(Pedestrian* pedestrian)
{
    Decoration* nearestCarriage = nullptr;
    float nearestDistance = Convert::PixelsToMeters(MaxEnterDistance);
    for (const Train& currTrain: mTrains)
    {
        if (currTrain.mSpeed > 0)
            continue;

        for (const TrainCarriage& currCarriage: currTrain.mCarriages)
        {
            glm::vec3 position = currCarriage.mBody->mTransform.GetPoint(pedestrian->mTransform.mPosition, eTransformSpace_Local);
            if (IsFenceBesideCarriage(currCarriage.mBody, (position.z > 0.0f) ? 0 : 1))
                continue;

            position = glm::abs(position);
            const glm::vec2 halfSize = Convert::PixelsToMeters(glm::ivec2(CarriageLength / 2, CarriageWidth / 2));
            const float distance = glm::length(glm::max(glm::vec2(position.x, position.z) - halfSize, 0.0f));
            if ((distance < nearestDistance) && (position.y < 0.5f * METERS_PER_MAP_UNIT))
            {
                nearestCarriage = currCarriage.mBody;
                nearestDistance = distance;
            }
        }
    }
    if (nearestCarriage)
    {
        pedestrian->EnterTrain(nearestCarriage);
    }
    return nearestCarriage != nullptr;
}

void TrainsManager::LeaveTrain(Pedestrian* pedestrian)
{
    const Train* train = FindTrain(pedestrian->mTrainCarriage);
    if (train->mSpeed > 0)
        return;

    Decoration* carriage = train->mCarriages[train->mExitCarriage].mBody;
    for (int idoor = 0; idoor < DoorsCount; ++idoor)
    {
        if (CanLeaveCarriage(carriage, idoor))
        {
            pedestrian->LeaveTrain(carriage, GetExitPosition(carriage, idoor));
            pedestrian->SetOrientation(GetExitDirection(carriage, idoor));
            break;
        }
    }
}

void TrainsManager::ControlTrain(Pedestrian* passenger, eInputAction action)
{
    Train* train = FindTrain(passenger->mTrainCarriage);
    if (action == eInputAction_Shoot)
    {
        if (train->mDriver)
        {
            StopDriving(passenger);
        }
        else
        {
            train->mDriver = passenger;
            train->mState = eTrainState_Brake;
            cxx_assert(train->mStationIndex >= 0);
            --mTracks[train->mTrackIndex].mStations[train->mStationIndex].mTrainsCount;
            train->mStationIndex = -1;
            if (HumanPlayer* player = passenger->GetHumanPlayer())
            {
                player->OnStealTrain();
            }
        }
    }

    const bool isForward = (action == eInputAction_Run) || (action == eInputAction_WalkForward);
    const bool isBackward = (action == eInputAction_WalkBackward);
    if ((train->mDriver == passenger) && (isForward || isBackward))
    {
        if (train->mState == eTrainState_WaitForDriver)
        {
            train->mIsReversed = isBackward;
        }
        train->mState = (train->mIsReversed == isBackward) ? eTrainState_Accelerate : eTrainState_Brake;
    }
}

void TrainsManager::StopDriving(Pedestrian* driver)
{
    for (Train& currTrain: mTrains)
    {
        if (currTrain.mDriver == driver)
        {
            currTrain.mDriver = nullptr;
            currTrain.mState = eTrainState_Brake;

            if (currTrain.mStationIndex < 0)
            {
                // force bind to station
                Track& track = mTracks[currTrain.mTrackIndex];
                BindToStation(currTrain, track);
            }
        }
    }
}

Decoration* TrainsManager::GetFirstCarriage(const Decoration* carriage)
{
    return FindTrain(carriage)->mCarriages[0].mBody;
}

bool TrainsManager::IsTrainStopped(const Decoration* carriage)
{
    return FindTrain(carriage)->mSpeed == 0;
}

int TrainsManager::GetTrainSpeed(const Decoration* carriage)
{
    return FindTrain(carriage)->mSpeed / 10;
}

bool TrainsManager::IsElectricRailway(const glm::vec3& position) const
{
    const glm::ivec3 mapBlock = Convert::MetersToMapUnits(position);
    const glm::ivec3 block(mapBlock.x, mapBlock.z, mapBlock.y);
    return IsRailway(block) && cxx::contains(mElectricBlocks, block);
}

TrainsManager::Train* TrainsManager::FindTrain(const Decoration* carriage)
{
    for (Train& currTrain: mTrains)
    {
        for (const TrainCarriage& currCarriage: currTrain.mCarriages)
        {
            if (currCarriage.mBody == carriage)
                return &currTrain;
        }
    }
    debug_assert(false);
    return nullptr;
}

int TrainsManager::FindLastStation(const Track& track, int distance)
{
    int lastStation = (int) track.mStations.size() - 1; // passed at end of previous circle
    for (int istation = 0; istation < (int) track.mStations.size(); ++istation)
    {
        if (track.mStations[istation].mDistance <= distance)
        {
            lastStation = istation;
        }
    }
    return lastStation;
}

void TrainsManager::AddTrack(std::vector<TrackBlock> blocks)
{
    auto firstStation = std::find_if(blocks.begin(), blocks.end(), [](const TrackBlock& block)
    {
        return IsStation(gGameMap.GetBlockInfo(block.mBlock)->mTrafficHint);
    });
    if (firstStation == blocks.end())
        return;

    std::rotate(blocks.begin(), firstStation, blocks.end()); // track must not start in turn

    Track track;
    bool hasTrains = false;
    const int blocksCount = (int) blocks.size();
    for (int iblock = 0; iblock < blocksCount;)
    {
        const TrackBlock& block = blocks[iblock];
        const MapBlockInfo* blockInfo = gGameMap.GetBlockInfo(block.mBlock);
        const eTrafficHint hint = blockInfo->mTrafficHint;
        if (IsStation(hint))
        {
            TrainStation station;
            station.mDistance = track.mLength;
            // track on road is for trams, trams do not drive
            if ((hint == eTrafficHint_TrainStationStart) && (blockInfo->mGroundType != eGroundType_Road))
            {
                AddTrain((int) mTracks.size(), (int) track.mStations.size(), track.mLength + TrainStartDistance, block.mDirection);
                station.mTrainsCount = 1;
                hasTrains = true;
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

    if (hasTrains)
    {
        for (const TrackBlock& block: blocks)
        {
            mElectricBlocks.push_back(block.mBlock);
        }
    }
}

void TrainsManager::AddTrain(int trackIndex, int stationIndex, int distance, const glm::ivec2& direction)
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
    train.mTrainID = (int) mTrains.size();
    train.mTrackIndex = trackIndex;
    train.mStationIndex = stationIndex;
    train.mDistance = distance;
    // these carriages depend on start direction
    const bool isRightOrDown = (direction.x > 0) || (direction.y > 0);
    train.mExitCarriage = isRightOrDown ? 2 : 1;
    train.mMotorCarriage = isRightOrDown ? 0 : (CarriagesCount - 1);
    train.mDoorsFrame = DoorsClosedFrame;
    for (int icarriage = 0; icarriage < CarriagesCount; ++icarriage)
    {
        const bool isFirst = (icarriage == 0);
        const bool isLast = (icarriage == CarriagesCount - 1);
        TrainCarriage& carriage = train.mCarriages[icarriage];
        carriage.mBody = create_sprite(isFirst ? eSpriteID_Train_FirstCarriage : eSpriteID_Train_Carriage, eSpriteDrawOrder_Car);
        carriage.mFrontWheels = create_sprite(isFirst ? eSpriteID_Train_FirstWheels : eSpriteID_Train_Wheels, eSpriteDrawOrder_MapObject);
        carriage.mRearWheels = create_sprite(isLast ? eSpriteID_Train_LastWheels : eSpriteID_Train_Wheels, eSpriteDrawOrder_MapObject);
        for (int idoor = 0; idoor < DoorsCount; ++idoor)
        {
            Decoration* door = gGameObjectsManager.CreateDecoration(glm::vec3(0.0f), cxx::angle_t(), &gGameMap.mStyleData.mObjects[GameObjectType_TrainDoors]);
            door->SetDrawOrder(eSpriteDrawOrder_CarRoof);
            door->ShowFrame(DoorsClosedFrame);
            carriage.mBody->AttachObject(door);
            door->SetTransform(glm::vec3(0.0f, 0.0f, Convert::PixelsToMeters(DoorDistance) * GetDoorSide(idoor)), cxx::angle_t());
            carriage.mDoors[idoor] = door;
        }
    }
    mTrains.push_back(train);
}

void TrainsManager::UpdateTrain(Train& train)
{
    Track& track = mTracks[train.mTrackIndex];
    switch (train.mState)
    {
        case eTrainState_OpenDoors:
            if (train.mDoorsFrame < DoorsOpenFrame)
            {
                MoveDoors(train, train.mDoorsFrame + 1);
            }
            else
            {
                train.mState = eTrainState_PassengersExit;
                train.mPassengersCount = gCarnageGame.mGameRand.generate_int(MaxPassengers);
                train.mPassengerDelay = 0;
                train.mWaitTicks = PassengersExitTicks;
            }
        break;
        case eTrainState_PassengersExit:
            if ((train.mPassengersCount > 0) && (train.mWaitTicks > 0))
            {
                --train.mWaitTicks;
                PassengersExit(train);
            }
            else
            {
                train.mState = eTrainState_WaitAtStation;
                train.mWaitTicks = StationWaitTicks;
            }
        break;
        case eTrainState_WaitAtStation:
            if (--train.mWaitTicks <= 0)
            {
                train.mState = eTrainState_CloseDoors;
                PlayDoorsSound(train);
            }
        break;
        case eTrainState_CloseDoors:
            if (CloseDoors(train))
            {
                train.mState = eTrainState_WaitForNextStation;
            }
        break;
        case eTrainState_WaitForNextStation:
        {
            const int nextStationIndex = (train.mStationIndex + 1) % (int) track.mStations.size();
            if (track.mStations[nextStationIndex].mTrainsCount == 0)
            {
                cxx_assert(train.mStationIndex >= 0);
                --track.mStations[train.mStationIndex].mTrainsCount;
                ++track.mStations[nextStationIndex].mTrainsCount;
                train.mStationIndex = nextStationIndex;
                train.mState = eTrainState_Accelerate;
            }
        }
        break;
        case eTrainState_Accelerate:
            train.mSpeed = std::min(train.mSpeed + 1, train.mDriver ? DriverMaxSpeed : TrainMaxSpeed);
        break;
        case eTrainState_Brake:
            if (train.mSpeed > 0)
            {
                --train.mSpeed;
            }
            else if (train.mDriver)
            {
                train.mState = eTrainState_WaitForDriver;
            }
            else
            {
                train.mIsReversed = false;
                BindToStation(train, track); // train can pass station while it brakes
                train.mState = eTrainState_OpenDoors;
                FindPlatforms(train);
                MoveDoors(train, 0);
                PlayDoorsSound(train);
            }
        break;
        case eTrainState_WaitForDriver:
        break;
    }

    if (train.mDriver)
    {
        CloseDoors(train); // driver does not wait for doors
    }

    train.mMoveDistance = (train.mIsReversed ? -train.mSpeed : train.mSpeed) / 10;
    train.mDistance = (train.mDistance + train.mMoveDistance + track.mLength) % track.mLength;
    if (!train.mDriver && (train.mState == eTrainState_Accelerate))
    {
        cxx_assert(train.mStationIndex >= 0);
        const int passedDistance = (train.mDistance - track.mStations[train.mStationIndex].mDistance + track.mLength) % track.mLength;
        if (passedDistance <= train.mMoveDistance)
        {
            train.mState = eTrainState_Brake;
        }
    }
}

void TrainsManager::FindPlatforms(Train& train)
{
    for (TrainCarriage& currCarriage: train.mCarriages)
    {
        for (int idoor = 0; idoor < DoorsCount; ++idoor)
        {
            currCarriage.mHasPlatform[idoor] = HasPlatform(currCarriage.mBody, idoor);
        }
    }
}

void TrainsManager::MoveDoors(Train& train, int frame)
{
    train.mDoorsFrame = frame;
    for (TrainCarriage& currCarriage: train.mCarriages)
    {
        for (int idoor = 0; idoor < DoorsCount; ++idoor)
        {
            if (currCarriage.mHasPlatform[idoor])
            {
                currCarriage.mDoors[idoor]->ShowFrame(frame);
            }
        }
    }
}

bool TrainsManager::CloseDoors(Train& train)
{
    if (train.mDoorsFrame != DoorsClosedFrame)
    {
        MoveDoors(train, (train.mDoorsFrame > 0) ? (train.mDoorsFrame - 1) : DoorsClosedFrame);
    }
    return train.mDoorsFrame == DoorsClosedFrame;
}

void TrainsManager::PlayDoorsSound(const Train& train)
{
    gAudioManager.StartPositionalSound(eSfxSampleType_Level, SfxLevel_TrainDoors, SfxFlags_RandomPitch, train.mCarriages[0].mBody->mTransform.mPosition);
}

void TrainsManager::UpdateMotorSound(const Train& train)
{
    Decoration* carriage = train.mCarriages[train.mMotorCarriage].mBody;
    if (train.mSpeed == 0)
    {
        carriage->StopGameObjectSounds();
        return;
    }

    // train is silent while player is far away, start sound again when it comes back
    if (!carriage->CheckGameObjectSoundPlaying(0) && !carriage->StartGameObjectSound(0, eSfxSampleType_Level, SfxLevel_TrainMotor, SfxFlags_Loop))
        return;

    const int sampleRate = (train.mSpeed + 60) * 100;
    const SfxSample* motorSample = gAudioManager.GetSound(eSfxSampleType_Level, SfxLevel_TrainMotor);
    carriage->SetGameObjectSoundPitch(0, (1.0f * sampleRate) / motorSample->GetSampleRate());
    carriage->SetGameObjectSoundGain(0, MotorSoundGain);
}

void TrainsManager::PassengersExit(Train& train)
{
    cxx::randomizer& random = gCarnageGame.mGameRand;
    for (const TrainCarriage& currCarriage: train.mCarriages)
    {
        if (--train.mPassengerDelay > 0)
            continue;

        train.mPassengerDelay = random.generate_int(4, 6);
        const int doorIndex = random.generate_int(DoorsCount - 1);
        if ((train.mPassengersCount > 0) && (random.generate_int(5) > 0) && CanLeaveCarriage(currCarriage.mBody, doorIndex))
        {
            gTrafficManager.GenerateTrafficPedestrian(GetExitPosition(currCarriage.mBody, doorIndex), GetExitDirection(currCarriage.mBody, doorIndex));
            --train.mPassengersCount;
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

int TrainsManager::GetTrainID(const Pedestrian* passenger)
{
    return passenger->IsTrainPassenger() ? FindTrain(passenger->mTrainCarriage)->mTrainID : -1;
}

void TrainsManager::WreckTrain(int trainID)
{
    for (Train& currTrain: mTrains)
    {
        if (currTrain.mTrainID == trainID)
        {
            currTrain.mIsWrecked = true;
        }
    }
}

bool TrainsManager::IsAnyTrainWrecked() const
{
    return mHasDestroyedTrain || cxx::contains_if(mTrains, [](const Train& train) { return train.mIsWrecked; });
}

bool TrainsManager::IsTrainAhead(const Pedestrian* pedestrian) const
{
    for (const Train& currTrain: mTrains)
    {
        for (const TrainCarriage& currCarriage: currTrain.mCarriages)
        {
            Transform& transform = currCarriage.mBody->mTransform;
            const glm::vec3 position = transform.GetPoint(pedestrian->mTransform.mPosition, eTransformSpace_Local);
            if ((std::fabs(position.x) > Convert::PixelsToMeters(CarriageLength / 2)) ||
                (std::fabs(position.y) > 0.5f * METERS_PER_MAP_UNIT) ||
                (std::fabs(position.z) > Convert::PixelsToMeters(CarriageWidth / 2)))
            {
                continue;
            }
            const glm::vec2 offset = transform.GetPosition2() - pedestrian->mTransform.GetPosition2();
            if (glm::dot(offset, pedestrian->mPhysicsBody->GetSignVector()) > 0.0f)
                return true;
        }
    }
    return false;
}

void TrainsManager::HitObjects(Train& train)
{
    const glm::vec2 extents { Convert::PixelsToMeters(WheelsHitDistance) };
    for (TrainCarriage& currCarriage: train.mCarriages)
    {
        for (const Decoration* currPart: {currCarriage.mFrontWheels, currCarriage.mBody, currCarriage.mRearWheels})
        {
            const int speed = train.mSpeed / 10;
            if ((currPart == currCarriage.mBody) && (speed > 0))
                continue; // moving train hits with wheels only

            PhysicsQueryResult queryResult;
            gPhysics.QueryObjectsWithinBox(currPart->mTransform.mPosition, extents, queryResult, (CollisionGroup) (CollisionGroup_Car | CollisionGroup_Obstacle));
            for (int icurr = 0; icurr < queryResult.mElementsCount; ++icurr)
            {
                GameObject* gameObject = queryResult.mElements[icurr].mPhysicsObject->mGameObject;
                if (Vehicle* car = ToVehicle(gameObject))
                {
                    HitCar(train, currCarriage, car, currPart->mTransform.GetPosition2());
                }

                Obstacle* obstacle = ToObstacle(gameObject);
                if (obstacle && (speed > 1))
                {
                    const int direction = Convert::OrientationToFix16(currCarriage.mBody->mTransform.mOrientation);
                    obstacle->Kick(speed + 4, train.mIsReversed ? (direction + FIX16_HALF_TURN) : direction);
                }
            }
        }
    }
}

void TrainsManager::HitCar(Train& train, TrainCarriage& carriage, Vehicle* car, const glm::vec2& hitPoint)
{
    if (train.mSpeed < 10)
    {
        const glm::vec2 offset = car->mPhysicsBody->GetPosition2() - hitPoint;
        if (glm::dot(car->mPhysicsBody->GetLinearVelocity(), offset) < 0.0f)
        {
            car->mPhysicsBody->SetLinearVelocity(glm::normalize(offset) * Convert::PixelsPerTickToMetersPerSecond(1.0f));
        }
        return;
    }

    car->HandleTrainHit(hitPoint);
    const eVehicleClass carClass = car->mCarInfo->mClassID;
    if (carClass == eVehicleClass_StandardCar)
    {
        train.mSpeed /= 2;
    }
    const bool isHeavyCar = (carClass == eVehicleClass_FrontOfJuggernaut) || (carClass == eVehicleClass_BackOfJuggernaut) || car->IsRailCar();
    if (isHeavyCar && (--carriage.mHitsToWreck < 0))
    {
        train.mIsWrecked = true;
    }
}

void TrainsManager::HitOtherTrains(Train& train)
{
    const float maxDistance = Convert::PixelsToMeters(TrainsHitDistance);
    for (Train& otherTrain: mTrains)
    {
        if (&otherTrain == &train)
            continue;

        for (const TrainCarriage& currCarriage: train.mCarriages)
        for (const TrainCarriage& otherCarriage: otherTrain.mCarriages)
        for (const Decoration* otherPart: {otherCarriage.mFrontWheels, otherCarriage.mBody, otherCarriage.mRearWheels})
        for (const Decoration* currWheels: {currCarriage.mFrontWheels, currCarriage.mRearWheels})
        {
            const glm::vec3 offset = glm::abs(otherPart->mTransform.mPosition - currWheels->mTransform.mPosition);
            if ((offset.x < maxDistance) && (offset.y < 0.5f * METERS_PER_MAP_UNIT) && (offset.z < maxDistance))
            {
                train.mIsWrecked = true;
                otherTrain.mIsWrecked = true;
            }
        }
    }
}

void TrainsManager::DestroyTrain(Train& train)
{
    mHasDestroyedTrain = true;

    DamageInfo damageInfo;
    damageInfo.SetExplosionDamage(nullptr);
    for (const TrainCarriage& currCarriage: train.mCarriages)
    {
        for (Pedestrian* currPedestrian: gGameObjectsManager.mPedestriansList)
        {
            if (currPedestrian->mTrainCarriage != currCarriage.mBody)
                continue;

            if (currPedestrian->IsInvincible())
            {
                // player slides out from under side of wreck
                const int doorIndex = IsFenceBesideCarriage(currCarriage.mBody, 0) ? 1 : 0;
                currPedestrian->PutOnFoot();
                currPedestrian->SetOrientation(GetExitDirection(currCarriage.mBody, doorIndex));
            }
            else
            {
                currPedestrian->DieFromDamage(damageInfo);
            }
        }

        currCarriage.mBody->StopGameObjectSounds();

        const Transform& transform = currCarriage.mBody->mTransform;
        Vehicle* wreck = gGameObjectsManager.CreateVehicle(transform.mPosition, transform.mOrientation, eVehicle_Train);
        wreck->mPhysicsBody->SetLinearVelocity(transform.GetDirectionVector() * Convert::PixelsPerTickToMetersPerSecond((float) train.mMoveDistance));
        wreck->ReceiveDamage(damageInfo);

        for (Decoration* currPart: {currCarriage.mBody, currCarriage.mFrontWheels, currCarriage.mRearWheels, currCarriage.mDoors[0], currCarriage.mDoors[1]})
        {
            currPart->MarkForDeletion();
        }
    }

    // free station last, train gets a station when its driver dies
    cxx_assert(train.mStationIndex >= 0);
    --mTracks[train.mTrackIndex].mStations[train.mStationIndex].mTrainsCount;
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

void TrainsManager::BindToStation(Train& train, Track& track)
{
    if (train.mStationIndex >= 0)
    {
        --track.mStations[train.mStationIndex].mTrainsCount;
    }
    train.mStationIndex = FindLastStation(track, train.mDistance);
    cxx_assert(train.mStationIndex >= 0);
    ++track.mStations[train.mStationIndex].mTrainsCount;
}
