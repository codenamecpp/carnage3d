#include "stdafx.h"
#include "TrafficManager.h"
#include "DebugRenderer.h"
#include "CarnageGame.h"
#include "TimeManager.h"
#include "AiManager.h"
#include "GameCheatsWindow.h"
#include "AiCharacterController.h"
#include "GameMapHelpers.h"
#include "AudioManager.h"
#include "PhysicsManager.h"
#include "GameObjectHelpers.h"

TrafficManager gTrafficManager;

static const int PedSpawnFacingCycle = 10;
static const int PedSpawnFacingAway = 8; // from this facing cycle value a new pedestrian faces away from view
static const int CarSpawnSideCycle = 5;
static const int ServiceCarDistance = 5; // blocks, no new car this far ahead of ambulance or other service car
static const int MaxCarsLessForWantedLevel[GAME_MAX_WANTED_LEVEL + 1] = { 0, 1, 3, 4, 5 };

struct ShoutInfo
{
    SfxSampleIndex mFirstVoice;
    int mVoicesCount;
    int mMinShoutsToSkip;
    int mMaxShoutsToSkip;
};

static const ShoutInfo gShouts[eShoutType_COUNT] =
{
    {SfxVoice_Shout, 21, 5, 10},
    {SfxVoice_FleeCar, 9, 3, 3},
    {SfxVoice_FleePedestrian, 8, 4, 4},
};

// get rect of map blocks on screen, in map units
static Rect GetOnScreenMapRect(const GameCamera& view)
{
    glm::ivec2 minBlock = glm::ivec2(Convert::MetersToMapUnits(view.mOnScreenMapArea.mMin));
    glm::ivec2 maxBlock = glm::ivec2(Convert::MetersToMapUnits(view.mOnScreenMapArea.mMax)) + 1;
    return Rect(minBlock.x, minBlock.y, maxBlock.x - minBlock.x, maxBlock.y - minBlock.y);
}

static bool IsNearMapEdge(const glm::vec2& position)
{
    const float minPosition = gGameParams.mTrafficMapEdgeDistance;
    const float maxPosition = Convert::MapUnitsToMeters(MAP_DIMENSIONS) - gGameParams.mTrafficMapEdgeDistance;
    return (position.x <= minPosition) || (position.y <= minPosition) || (position.x >= maxPosition) || (position.y >= maxPosition);
}

static void MoveToAreaSide(glm::ivec2& point, const cxx::aabbox2d_t& area, int side)
{
    switch (side)
    {
        case FIX16_SOUTH: point.y = (int) area.mMax.y; break;
        case FIX16_EAST: point.x = (int) area.mMax.x; break;
        case FIX16_NORTH: point.y = (int) area.mMin.y; break;
        case FIX16_WEST: point.x = (int) area.mMin.x; break;
    }
}

static void UpdateOffscreenTicks(Pedestrian* pedestrian)
{
    const glm::vec2 position = pedestrian->mTransform.GetPosition2();
    const bool isOnScreen = gCarnageGame.IsWithinPlayerView(position, false) && !IsNearMapEdge(position);
    pedestrian->mOffscreenTicks = isOnScreen ? 0 : (pedestrian->mOffscreenTicks + 1);
}

static bool IsPedOffscreen(const Pedestrian* pedestrian)
{
    return (pedestrian->mOffscreenTicks >= gGameParams.mTrafficOffscreenTicks) || IsNearMapEdge(pedestrian->mTransform.GetPosition2());
}

static bool IsFreeTrafficCar(const Vehicle* car)
{
    if (car->IsMarkedForDeletion() || !car->IsTrafficFlag() || car->IsBurn())
        return false;

    // a car without a traffic driver stays on the map
    Pedestrian* carDriver = car->GetCarDriver();
    if ((carDriver == nullptr) || !carDriver->IsTrafficFlag())
        return false;

    return !gCarnageGame.IsWithinPlayerView(car->mTransform.GetPosition2(), true) && IsPedOffscreen(carDriver);
}

static VehicleInfo* FindVehicleInfo(eVehicleModel modelID)
{
    for (VehicleInfo& vehicleInfo: gGameMap.mStyleData.mVehicles)
    {
        if (vehicleInfo.mModelID == modelID)
            return &vehicleInfo;
    }
    return nullptr;
}

// get top non-air block at map position
// @returns nullptr if all layers are air
static const MapBlockInfo* GetTopMapBlock(int mapx, int mapy, int& outLayer)
{
    for (outLayer = (MAP_LAYERS_COUNT - 1); outLayer >= 0; --outLayer)
    {
        const MapBlockInfo* mapBlock = gGameMap.GetBlockInfo(mapx, mapy, outLayer);
        if (mapBlock->mGroundType != eGroundType_Air)
            return mapBlock;
    }
    return nullptr;
}

TrafficManager::TrafficManager()
{
}

void TrafficManager::StartupTraffic()
{   
    mGenPedsSinceHareKrishnas = 0;
    mIsPedSpawned = false;
    mPedSpawnPlayer = 0;
    mPedSpawnSide = 0;
    mPedSpawnFacing = 0;
    mPedSpawnOffset = gGameParams.mTrafficGenPedsMinOffset;
    std::fill(std::begin(mCarSpawnSide), std::end(mCarSpawnSide), 0);
    mTicks.Reset();

    mCarModels.clear();
    mNextCarModel = 0;
    if (const GameCityInfo* cityInfo = gCarnageGame.GetCurrentCity())
    {
        for (eVehicleModel modelID: cityInfo->mTrafficCarModels)
        {
            VehicleInfo* model = FindVehicleInfo(modelID);
            if (model == nullptr)
            {
                gConsole.LogMessage(eLogMessage_Warning, "Traffic car model '%s' is not in style data", cxx::enum_to_string(modelID));
                continue;
            }
            mCarModels.push_back(model);
        }
        gCarnageGame.mGameRand.shuffle(mCarModels);
    }
}

void TrafficManager::CleanupTraffic()
{
    for (Vehicle* currCar: gGameObjectsManager.mVehiclesList)
    {
        TryRemoveTrafficCar(currCar);
    }

    for (Pedestrian* currPedestrian: gGameObjectsManager.mPedestriansList)
    {
        TryRemoveTrafficPed(currPedestrian);
    }

    mHareKrishnasGroup.clear();

    if (mShoutEmitter)
    {
        gAudioManager.DestroyEmitter(mShoutEmitter);
        mShoutEmitter = nullptr;
    }
}

void TrafficManager::TryShout(eShoutType shoutType, const glm::vec3& position)
{
    // places far from view do not use up calls to skip
    if (!gCarnageGame.IsWithinPlayerView(glm::vec2(position.x, position.z), true))
        return;

    if (mShoutEmitter && mShoutEmitter->IsPlaying(0))
        return;

    if (mShoutsToSkip[shoutType] > 0)
    {
        --mShoutsToSkip[shoutType];
        return;
    }

    const ShoutInfo& shout = gShouts[shoutType];
    cxx::randomizer& random = gCarnageGame.mGameRand;
    SfxSample* sfxSample = gAudioManager.GetSound(eSfxSampleType_Voice, shout.mFirstVoice + random.generate_int(shout.mVoicesCount - 1));
    if (sfxSample == nullptr)
        return;

    if (mShoutEmitter == nullptr)
    {
        mShoutEmitter = gAudioManager.CreateEmitter(nullptr, position);
    }
    else
    {
        mShoutEmitter->UpdateEmitterParams(position);
    }
    if (mShoutEmitter->StartSound(0, sfxSample, SfxFlags_RandomPitch))
    {
        mShoutEmitter->SetIgnoreDistance(0, true);
        mShoutsToSkip[shoutType] = random.generate_int(shout.mMinShoutsToSkip, shout.mMaxShoutsToSkip);
    }
}

void TrafficManager::UpdateFrame()
{
    UpdateHareKrishnasGroup();

    mTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mTicks.NextTick())
    {
        RemoveOffscreenTraffic();
        SpawnPeds();
        SpawnCars();
    }
}

void TrafficManager::UpdateHareKrishnasGroup()
{
    if (mHareKrishnasGroup.empty())
        return;

    Pedestrian* leader = mHareKrishnasGroup[0];
    if (leader == nullptr || leader->IsMarkedForDeletion() || leader->IsDead())
    {
        if (leader)
        {
            leader->StopGameObjectSound(ePedSfxChannelIndex_Chant);
        }

        // when leader dies followers leave the line and run away
        for (size_t imember = 1; leader && leader->IsDead() && (imember < mHareKrishnasGroup.size()); ++imember)
        {
            Pedestrian* follower = mHareKrishnasGroup[imember];
            AiCharacterController* controller = AiManager::GetAiController(follower);
            if (controller && !follower->IsDead())
            {
                // followers keep the line, but alone they react on threats
                controller->ChangeAiFlags(PedestrianAiFlags_None, PedestrianAiFlags_IgnoreThreats);
                controller->StartPanic(gCarnageGame.mHumanPlayers[0]->mCharacter);
            }
        }
        mHareKrishnasGroup.clear();
        return;
    }

    // remove dead followers
    size_t firstChangedMember = mHareKrishnasGroup.size();
    for (size_t imember = mHareKrishnasGroup.size() - 1; imember > 0; --imember)
    {
        Pedestrian* follower = mHareKrishnasGroup[imember];
        if (follower && !follower->IsMarkedForDeletion() && !follower->IsDead())
            continue;

        // chant stops for good when any group member dies
        if (follower && follower->IsDead())
        {
            mIsHareKrishnasChanting = false;
        }
        mHareKrishnasGroup.erase(mHareKrishnasGroup.begin() + imember);
        firstChangedMember = imember;
    }

    // followers behind dead follower move up in the line
    for (size_t imember = firstChangedMember; imember < mHareKrishnasGroup.size(); ++imember)
    {
        if (AiCharacterController* controller = AiManager::GetAiController(mHareKrishnasGroup[imember]))
        {
            controller->FollowPedestrian(mHareKrishnasGroup[imember - 1]);
        }
    }

    if (!mIsHareKrishnasChanting)
    {
        leader->StopGameObjectSound(ePedSfxChannelIndex_Chant);
    }
    else if (!leader->CheckGameObjectSoundPlaying(ePedSfxChannelIndex_Chant))
    {
        leader->StartGameObjectSound(ePedSfxChannelIndex_Chant, eSfxSampleType_Level, SfxLevel_HareKrishnasChant, SfxFlags_None);
    }
}

void TrafficManager::RemoveHareKrishnasGroup()
{
    for (size_t imember = 0; imember < mHareKrishnasGroup.size(); ++imember)
    {
        Pedestrian* member = mHareKrishnasGroup[imember];
        if (member == nullptr)
            continue;

        member->StopGameObjectSound(ePedSfxChannelIndex_Chant);
        TryRemoveTrafficPed(member);
    }
    mHareKrishnasGroup.clear();
}

void TrafficManager::DebugDraw(DebugRenderer& debugRender, GameCamera& view)
{
    if (gGameCheatsWindow.mEnableDrawTrafficLanes)
    {
        DebugDrawTrafficLanes(debugRender, view);
    }
}

void TrafficManager::DebugDrawTrafficLanes(DebugRenderer& debugRender, GameCamera& view)
{
    const float DrawLiftHeight = 0.05f; // meters, keep lines above road surface
    const float ArrowHeadLength = 0.2f; // map units
    const float ArrowHeadWidth = 0.12f; // map units

    // same order as block direction flags: up, down, left, right
    static const glm::vec2 Directions[] = { {0.0f, -1.0f}, {0.0f, 1.0f}, {-1.0f, 0.0f}, {1.0f, 0.0f} };

    Rect onScreenRect = GetOnScreenMapRect(view);
    int minx = glm::max(onScreenRect.x, 0);
    int miny = glm::max(onScreenRect.y, 0);
    int maxx = glm::min(onScreenRect.x + onScreenRect.w, MAP_DIMENSIONS);
    int maxy = glm::min(onScreenRect.y + onScreenRect.h, MAP_DIMENSIONS);

    for (int iy = miny; iy < maxy; ++iy)
    for (int ix = minx; ix < maxx; ++ix)
    {
        int layer = 0;
        const MapBlockInfo* mapBlock = GetTopMapBlock(ix, iy, layer);
        if (mapBlock == nullptr || mapBlock->mGroundType != eGroundType_Road)
            continue;

        // get world point on road surface, local point is in range [0, 1] within block
        auto GetSurfacePoint = [&](const glm::vec2& local)
        {
            float height = (float) layer;
            if (mapBlock->mSlopeType)
            {
                height += GameMapHelpers::GetSlopeHeight(mapBlock->mSlopeType, local.x, local.y);
            }
            glm::vec3 point = Convert::MapUnitsToMeters(glm::vec3(ix + local.x, height, iy + local.y));
            point.y += DrawLiftHeight;
            return point;
        };

        const glm::vec2 center (0.5f);
        const glm::vec3 centerPoint = GetSurfacePoint(center);

        // mark traffic lights
        if (mapBlock->mTrafficHint == eTrafficHint_TrafficLights)
        {
            debugRender.DrawCube(centerPoint, glm::vec3(0.15f), Color32_Red, false);
        }

        const bool hasDirection[] =
        {
            mapBlock->mUpDirection, mapBlock->mDownDirection, mapBlock->mLeftDirection, mapBlock->mRightDirection
        };
        int directionsCount = mapBlock->GetDirectionsCount();

        // railway - gray, junction - yellow, single lane - green
        Color32 lineColor = mapBlock->mIsRailway ? Color32_Gray : (directionsCount > 1) ? Color32_Yellow : Color32_Green;

        for (int idir = 0; idir < 4; ++idir)
        {
            if (!hasDirection[idir])
                continue;

            // draw line through block from edge to edge, with arrow head at block center
            const glm::vec2& dir = Directions[idir];
            const glm::vec2 side (-dir.y, dir.x);
            const glm::vec2 headBase = center - dir * ArrowHeadLength;

            debugRender.DrawLine(GetSurfacePoint(center - dir * 0.5f), GetSurfacePoint(center + dir * 0.5f), lineColor, false);
            debugRender.DrawLine(centerPoint, GetSurfacePoint(headBase + side * ArrowHeadWidth), lineColor, false);
            debugRender.DrawLine(centerPoint, GetSurfacePoint(headBase - side * ArrowHeadWidth), lineColor, false);
        }
    }
}

void TrafficManager::SpawnPeds()
{
    if (!gGameCheatsWindow.mEnableTrafficPedsGeneration || (CountTrafficPedestrians() >= gGameParams.mTrafficGenMaxPeds))
        return;

    SpawnPed();
    if (!mIsPedSpawned)
    {
        SpawnPed();
    }
}

int TrafficManager::GetPedSpawnSide(const Pedestrian* character)
{
    static const int SideCycle[] = { FIX16_WEST, FIX16_EAST, FIX16_SOUTH, FIX16_NORTH };

    const float speed = character->IsCarPassenger() ? 0.0f : glm::length(character->mPhysicsBody->GetLinearVelocity());
    if ((int) Convert::MetersPerSecondToPixelsPerTick(speed) > 0)
        return Convert::SnapFix16ToAxis(Convert::OrientationToFix16(character->mTransform.mOrientation));

    const int side = SideCycle[mPedSpawnSide];
    mPedSpawnSide = (mPedSpawnSide + 1) % CountOf(SideCycle);
    return side;
}

glm::ivec2 TrafficManager::GetPedSpawnPoint(const HumanPlayer* humanPlayer, int side)
{
    const cxx::aabbox2d_t spawnArea = GetViewArea(humanPlayer->mViewCamera, gGameParams.mTrafficGenPedsViewDistance);
    const glm::ivec2 areaMin (spawnArea.mMin);
    const glm::ivec2 areaMax (spawnArea.mMax);

    cxx::randomizer& random = gCarnageGame.mGameRand;
    glm::ivec2 point (random.generate_int(areaMin.x, areaMax.x), random.generate_int(areaMin.y, areaMax.y));
    MoveToAreaSide(point, spawnArea, side);
    point = (point & ~(PIXELS_PER_MAP_UNIT - 1)) + mPedSpawnOffset;
    if (++mPedSpawnOffset > gGameParams.mTrafficGenPedsMaxOffset)
    {
        mPedSpawnOffset = gGameParams.mTrafficGenPedsMinOffset;
    }
    return point;
}

void TrafficManager::SpawnPed()
{
    HumanPlayer* humanPlayer = nullptr;
    for (int iplayer = 0; (iplayer < GAME_MAX_PLAYERS) && (humanPlayer == nullptr); ++iplayer)
    {
        mPedSpawnPlayer = (mPedSpawnPlayer + 1) % GAME_MAX_PLAYERS;
        humanPlayer = gCarnageGame.mHumanPlayers[mPedSpawnPlayer];
    }
    if ((humanPlayer == nullptr) || (humanPlayer->mCharacter == nullptr))
        return;

    const Pedestrian* character = humanPlayer->mCharacter;
    const int side = GetPedSpawnSide(character);
    const glm::ivec2 point = GetPedSpawnPoint(humanPlayer, side);
    mPedSpawnFacing = (mPedSpawnFacing + 1) % PedSpawnFacingCycle;

    const glm::vec2 position2 = Convert::PixelsToMeters(point);
    if (IsNearMapEdge(position2) || IsNearPlayerView(point, gGameParams.mTrafficGenPedsViewDistance))
        return;

    glm::vec3 position (position2.x, character->mTransform.mPosition.y, position2.y);
    position.y = gGameMap.GetHeightAtPosition(position, false);
    const MapBlockInfo* blockInfo = gGameMap.GetBlockAtPosition(position);
    if (blockInfo->mSlopeType || (blockInfo->mGroundType != eGroundType_Pawement))
        return;

    PhysicsQueryResult queryResult;
    gPhysics.QueryObjectsWithinBox(position2, glm::vec2(0.0f), queryResult, CollisionGroup_Pedestrian | CollisionGroup_Car | CollisionGroup_Obstacle);
    if (!queryResult.IsNull())
        return;

    // facing into view, or away from view
    const cxx::angle_t heading = Convert::Fix16ToOrientation((mPedSpawnFacing < PedSpawnFacingAway) ? (side + FIX16_HALF_TURN) : side);
    if (mHareKrishnasGroup.empty() && (++mGenPedsSinceHareKrishnas >= gGameParams.mTrafficGenHareKrishnasPedsInterval))
    {
        GenerateHareKrishnas(position, heading);
    }
    else
    {
        GenerateTrafficPedestrian(position, heading);
    }
    mIsPedSpawned = true;
}

void TrafficManager::RemoveOffscreenTraffic()
{
    for (Pedestrian* pedestrian: gGameObjectsManager.mPedestriansList)
    {
        if (pedestrian->IsMarkedForDeletion() || !pedestrian->IsTrafficFlag())
            continue;

        UpdateOffscreenTicks(pedestrian);

        // a passenger goes away with its car
        if (pedestrian->IsCarPassenger())
        {
            if ((pedestrian->mOffscreenTicks >= gGameParams.mTrafficCarsOffscreenTicks) && IsFreeTrafficCar(pedestrian->mCurrentCar))
            {
                TryRemoveTrafficCar(pedestrian->mCurrentCar);
            }
            continue;
        }

        if (pedestrian->IsDead())
        {
            // police bodies stay on the map
            if ((pedestrian->mOffscreenTicks > gGameParams.mTrafficPedsBodyOffscreenTicks) &&
                (pedestrian->mPedestrianTypeID != ePedestrianType_Police))
            {
                TryRemoveTrafficPed(pedestrian);
            }
            continue;
        }

        if (pedestrian->IsDies() || pedestrian->IsBurn() || !IsPedOffscreen(pedestrian))
            continue;

        if (cxx::contains(mHareKrishnasGroup, pedestrian))
            continue;

        AiCharacterController* controller = AiManager::GetAiController(pedestrian);
        const ePedestrianAiMode aiMode = controller ? controller->GetAiMode() : ePedestrianAiMode_None;
        if ((aiMode == ePedestrianAiMode_Panic) || (aiMode == ePedestrianAiMode_FollowTarget))
            continue;

        if (TryRemoveTrafficPed(pedestrian))
        {
            mIsPedSpawned = false;
        }
    }
}

int TrafficManager::CountTrafficPedestrians() const
{
    int counter = 0;
    for (Pedestrian* pedestrian: gGameObjectsManager.mPedestriansList)
    {
        if (!pedestrian->IsTrafficFlag() || pedestrian->IsMarkedForDeletion() || pedestrian->IsCarPassenger())
            continue;

        ++counter;
    }
    return counter;
}

int TrafficManager::CountTrafficCars() const
{
    int counter = 0;
    for (Vehicle* currVehicle: gGameObjectsManager.mVehiclesList)
    {
        if (currVehicle->IsMarkedForDeletion() || !currVehicle->IsTrafficFlag())
            continue;

        ++counter;
    }
    return counter;
}

int TrafficManager::CountCarsNearView(const GameCamera& view) const
{
    const cxx::aabbox2d_t countArea = GetViewArea(view, gGameParams.mTrafficGenCarsCountDistance);

    int carsCounter = 0;
    for (Vehicle* car: gGameObjectsManager.mVehiclesList)
    {
        if (!car->IsTrafficFlag() || car->IsMarkedForDeletion())
            continue;

        Pedestrian* carDriver = car->GetCarDriver();
        if ((carDriver == nullptr) || !carDriver->IsTrafficFlag())
            continue;

        const glm::vec2 position = car->mTransform.GetPosition2();
        if (!gCarnageGame.IsWithinPlayerView(position, true))
            continue;

        const glm::ivec2 point = Convert::MetersToPixels(position);
        if (countArea.contains(glm::vec2(point)))
        {
            ++carsCounter;
        }
    }
    return carsCounter;
}

void TrafficManager::SpawnCars()
{
    if (!gGameCheatsWindow.mEnableTrafficCarsGeneration || mCarModels.empty())
        return;

    for (int iplayer = 0; iplayer < GAME_MAX_PLAYERS; ++iplayer)
    {
        HumanPlayer* humanPlayer = gCarnageGame.mHumanPlayers[iplayer];
        if ((humanPlayer == nullptr) || (humanPlayer->mCharacter == nullptr))
            continue;

        const int maxCars = gGameParams.mTrafficGenMaxCars - MaxCarsLessForWantedLevel[humanPlayer->GetWantedLevel()];
        if (CountCarsNearView(humanPlayer->mViewCamera) < maxCars)
        {
            SpawnCar(iplayer);
        }
    }
}

void TrafficManager::SpawnCar(int playerIndex)
{
    Vehicle* freeCar = nullptr;
    if (CountTrafficCars() >= gGameParams.mTrafficCarsPoolSize)
    {
        freeCar = GetFreeTrafficCar();
        if (freeCar == nullptr)
            return;
    }

    // each try takes next model, because a long car can have no place here
    VehicleInfo* model = mCarModels[mNextCarModel];
    mNextCarModel = (mNextCarModel + 1) % (int) mCarModels.size();

    const HumanPlayer* humanPlayer = gCarnageGame.mHumanPlayers[playerIndex];
    const int wantedLevel = humanPlayer->GetWantedLevel();
    const GameObject* playerObject = humanPlayer->mCharacter->GetControlledCar();
    if (playerObject == nullptr)
    {
        playerObject = humanPlayer->mCharacter;
    }
    const int frontSide = Convert::SnapFix16ToAxis(Convert::OrientationToFix16(playerObject->mTransform.mOrientation));

    // a car drives into view from one of these sides, or on the last step away from view in front of player
    static const int SideCycle[] = { FIX16_NORTH, FIX16_SOUTH, FIX16_WEST, FIX16_EAST };
    static const int AwayMaxWantedLevel[CarSpawnSideCycle] = { 3, 2, 1, GAME_MAX_WANTED_LEVEL, 2 }; // for each first step

    const int firstStep = (mCarSpawnSide[playerIndex] + 1) % CarSpawnSideCycle;
    mCarSpawnSide[playerIndex] = firstStep;
    for (int istep = 0; istep < CarSpawnSideCycle; ++istep)
    {
        const int step = (firstStep + istep) % CarSpawnSideCycle;
        const bool isAway = (step == CountOf(SideCycle));
        const int viewSide = isAway ? frontSide : SideCycle[step];
        const int laneSide = isAway ? frontSide : Convert::WrapFix16(viewSide + FIX16_HALF_TURN);

        // no cars come from behind a wanted player
        const bool isSkipped = isAway ? (wantedLevel > AwayMaxWantedLevel[firstStep]) : ((wantedLevel > 0) && (laneSide == frontSide));
        glm::vec3 position;
        if (isSkipped || !FindCarSpawnPosition(humanPlayer->mViewCamera, viewSide, laneSide, *model, position))
            continue;

        if (freeCar)
        {
            TryRemoveTrafficCar(freeCar);
        }
        CreateTrafficCar(position, Convert::Fix16ToOrientation(laneSide), model);
        return;
    }
}

bool TrafficManager::FindCarSpawnPosition(const GameCamera& view, int viewSide, int laneSide, const VehicleInfo& model, glm::vec3& outPosition) const
{
    const int viewDistance = gGameParams.mTrafficGenCarsViewDistance;
    const cxx::aabbox2d_t spawnArea = GetViewArea(view, viewDistance);

    // scan blocks along view side, without view corners
    const int scanAxis = ((viewSide == FIX16_WEST) || (viewSide == FIX16_EAST)) ? 1 : 0;
    const int scanEnd = (int) spawnArea.mMax[scanAxis] - (viewDistance * 2);
    glm::ivec2 point = glm::ivec2(spawnArea.mMin) + (viewDistance * 2);
    MoveToAreaSide(point, spawnArea, viewSide);
    for (; point[scanAxis] < scanEnd; point[scanAxis] += PIXELS_PER_MAP_UNIT)
    {
        if (IsNearMapEdge(Convert::PixelsToMeters(point)))
            return false;

        if (IsCarSpawnBlock(point / PIXELS_PER_MAP_UNIT, laneSide, model, outPosition))
            return true;
    }
    return false;
}

bool TrafficManager::IsCarSpawnBlock(const glm::ivec2& mapBlock, int laneSide, const VehicleInfo& model, glm::vec3& outPosition) const
{
    int layer = 0;
    const MapBlockInfo* blockInfo = GetTopMapBlock(mapBlock.x, mapBlock.y, layer);
    if ((blockInfo == nullptr) || (blockInfo->mGroundType != eGroundType_Road) || (blockInfo->GetDirectionsCount() != 1))
        return false;

    if (Convert::OrientationToFix16(GameMapHelpers::GetRoadHeading(blockInfo)) != laneSide)
        return false;

    const int carWidth = Convert::MetersToPixels(model.mDimensions.x);
    const int carLength = Convert::MetersToPixels(model.mDimensions.z);
    if (carLength > gGameParams.mTrafficGenCarsMaxShortLength)
    {
        for (int iy = -1; iy <= 1; ++iy)
        for (int ix = -1; ix <= 1; ++ix)
        {
            if (gGameMap.GetBlockInfo(mapBlock.x + ix, mapBlock.y + iy, layer)->mGroundType != eGroundType_Road)
                return false;
        }
    }

    const glm::ivec2 carCenter = (mapBlock * PIXELS_PER_MAP_UNIT) + (PIXELS_PER_MAP_UNIT / 2);
    const int carHalfSize = std::max(carWidth, carLength) / 2;
    if (IsNearPlayerView(carCenter, carHalfSize - 1)) // car can touch edge of view
        return false;

    glm::vec2 extents = Convert::PixelsToMeters(glm::ivec2(carWidth / 2, carLength / 2) + gGameParams.mTrafficGenCarsClearance);
    if ((laneSide == FIX16_WEST) || (laneSide == FIX16_EAST))
    {
        std::swap(extents.x, extents.y);
    }
    outPosition = Convert::MapBlockToMeters(glm::ivec3(mapBlock, layer));
    outPosition.y = gGameMap.GetHeightAtPosition(outPosition);

    PhysicsQueryResult queryResult;
    gPhysics.QueryObjectsWithinBox(outPosition, extents, queryResult, CollisionGroup_Car | CollisionGroup_Pedestrian | CollisionGroup_Obstacle);
    return queryResult.IsNull() && !IsServiceCarBehind(outPosition, laneSide);
}

bool TrafficManager::IsServiceCarBehind(const glm::vec3& position, int laneSide) const
{
    const glm::vec2 laneOffset = Convert::FixedToMeters(Convert::Fix16ToVector(laneSide) * (ServiceCarDistance * PIXELS_PER_MAP_UNIT / 2));
    const glm::vec2 extents = glm::abs(laneOffset) + Convert::PixelsToMeters(1);
    PhysicsQueryResult queryResult;
    gPhysics.QueryObjectsWithinBox(position - glm::vec3(laneOffset.x, 0.0f, laneOffset.y), extents, queryResult, CollisionGroup_Car);
    for (int ielement = 0; ielement < queryResult.mElementsCount; ++ielement)
    {
        const Vehicle* car = ToVehicle(queryResult.mElements[ielement].mPhysicsObject->mGameObject);
        if (!car->IsTrafficFlag() && car->GetCarDriver())
            return true;
    }
    return false;
}

Vehicle* TrafficManager::GetFreeTrafficCar() const
{
    for (Vehicle* car: gGameObjectsManager.mVehiclesList)
    {
        if (IsFreeTrafficCar(car))
            return car;
    }
    return nullptr;
}

Vehicle* TrafficManager::CreateTrafficCar(const glm::vec3& position, cxx::angle_t heading, VehicleInfo* model)
{
    Vehicle* vehicle = gGameObjectsManager.CreateVehicle(position, heading, model);
    debug_assert(vehicle);
    if (vehicle)
    {
        vehicle->mObjectFlags = (vehicle->mObjectFlags | GameObjectFlags_Traffic);

        Pedestrian* carDriver = GenerateRandomTrafficCarDriver(vehicle);
        debug_assert(carDriver);
    }

    return vehicle;
}

Pedestrian* TrafficManager::GenerateRandomTrafficPedestrian(int posx, int posy, int posz)
{
    cxx::randomizer& random = gCarnageGame.mGameRand;

    // generate pedestrian
    glm::vec2 positionOffset(
        Convert::MapUnitsToMeters(random.generate_float() - 0.5f),
        Convert::MapUnitsToMeters(random.generate_float() - 0.5f)
    );
    cxx::angle_t pedestrianHeading(360.0f * random.generate_float(), cxx::angle_t::units::degrees);
    glm::vec3 pedestrianPosition = Convert::MapBlockToMeters(glm::ivec3(posx, posz, posy));
    pedestrianPosition.x += positionOffset.x;
    pedestrianPosition.z += positionOffset.y;
    // fix height
    pedestrianPosition.y = gGameMap.GetHeightAtPosition(pedestrianPosition);
    return GenerateTrafficPedestrian(pedestrianPosition, pedestrianHeading);
}

Pedestrian* TrafficManager::GenerateTrafficPedestrian(const glm::vec3& position, cxx::angle_t heading, ePedestrianType pedestrianType)
{
    Pedestrian* pedestrian = gGameObjectsManager.CreatePedestrian(position, heading, pedestrianType);
    debug_assert(pedestrian);
    if (pedestrian)
    {
        pedestrian->mObjectFlags = (pedestrian->mObjectFlags | GameObjectFlags_Traffic);

        AiCharacterController* controller = gAiManager.CreateAiController(pedestrian);
        debug_assert(controller);
    }
    return pedestrian;
}

Pedestrian* TrafficManager::GenerateHareKrishnas(const glm::vec3& position, cxx::angle_t heading)
{
    // only one group lives at once, old group from cheats goes away
    RemoveHareKrishnasGroup();
    mGenPedsSinceHareKrishnas = 0;
    mIsHareKrishnasChanting = true;

    Pedestrian* characterLeader = nullptr;
    Pedestrian* characterPrev = nullptr;
    for (int i = 0; i < gGameParams.mTrafficHareKrishnasGroupSize; ++i)
    {
        Pedestrian* character = gGameObjectsManager.CreatePedestrian(position, heading, ePedestrianType_HareKrishnasGang);
        debug_assert(character);
        mHareKrishnasGroup.push_back(character);

        character->mObjectFlags = (character->mObjectFlags | GameObjectFlags_Traffic);
        AiCharacterController* controller = gAiManager.CreateAiController(character);
        debug_assert(controller);
        if (controller && characterLeader == nullptr)
        {
            controller->ChangeAiFlags(PedestrianAiFlags_FollowHumanCharacter, PedestrianAiFlags_None);
            characterLeader = character;
        }
        if (controller && characterPrev)
        {
            // followers only keep the line, only leader reacts on threats
            controller->ChangeAiFlags(PedestrianAiFlags_IgnoreThreats, PedestrianAiFlags_None);
            controller->FollowPedestrian(characterPrev);
        }
        characterPrev = character;
    }
    return characterLeader;
}

Pedestrian* TrafficManager::GenerateRandomTrafficCarDriver(Vehicle* car)
{
    debug_assert(car);

    // only police drive police cars
    const ePedestrianType driverType = (car->mCarInfo->mModelID == eVehicle_Police) ? ePedestrianType_Police : ePedestrianType_Civilian;
    Pedestrian* pedestrian = GenerateTrafficPedestrian(car->mTransform.mPosition, car->mTransform.mOrientation, driverType);
    if (pedestrian)
    {
        pedestrian->PutInsideCar(car, eCarSeat_Driver);
        car->mTrafficDriver = pedestrian;
    }
    return pedestrian;
}

cxx::aabbox2d_t TrafficManager::GetViewArea(const GameCamera& view, int margin)
{
    const glm::ivec2 viewMin = glm::max(Convert::MetersToPixels(view.mOnScreenMapArea.mMin), 0);
    const glm::ivec2 viewMax = glm::max(Convert::MetersToPixels(view.mOnScreenMapArea.mMax), 0);
    return cxx::aabbox2d_t(glm::vec2(viewMin - margin), glm::vec2(viewMax + margin));
}

bool TrafficManager::IsNearPlayerView(const glm::ivec2& point, int distance)
{
    for (HumanPlayer* humanPlayer: gCarnageGame.mHumanPlayers)
    {
        if (humanPlayer && GetViewArea(humanPlayer->mViewCamera, distance).contains(glm::vec2(point)))
            return true;
    }
    return false;
}

bool TrafficManager::TryRemoveTrafficCar(Vehicle* car)
{
    if (car->IsMarkedForDeletion())
        return true;

    if (!car->IsTrafficFlag())
        return false;

    bool hasNonTrafficPassengers = cxx::contains_if(car->mPassengers, [](Pedestrian* carDriver)
    {
        return !carDriver->IsTrafficFlag();
    });

    if (hasNonTrafficPassengers)
        return false;

    for (Pedestrian* currDriver: car->mPassengers)
    {
        currDriver->MarkForDeletion();
    }

    car->MarkForDeletion();
    return true;
}

bool TrafficManager::TryRemoveTrafficPed(Pedestrian* pedestrian)
{
    if (pedestrian->IsMarkedForDeletion())
        return true;

    if (!pedestrian->IsTrafficFlag())
        return false;
        
    pedestrian->MarkForDeletion();
    return true;
}