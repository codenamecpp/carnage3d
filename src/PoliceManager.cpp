#include "stdafx.h"
#include "PoliceManager.h"
#include "AiCharacterController.h"
#include "AiManager.h"
#include "CarnageGame.h"
#include "GameCheatsWindow.h"
#include "GameMapHelpers.h"
#include "GameMapManager.h"
#include "GameObjectHelpers.h"
#include "GameObjectsManager.h"
#include "HumanPlayer.h"
#include "Pedestrian.h"
#include "PhysicsManager.h"
#include "TimeManager.h"
#include "TrafficLights.h"
#include "TrafficManager.h"
#include "Vehicle.h"

static const int PatrolSpeed = 25; // pixels per tick
static const int ChaseSpeeds[GAME_MAX_WANTED_LEVEL] = {30, 35, 38, 38}; // same
static const int GetOutDistance = 3; // blocks
static const int GetOutStoppedDistance = 5; // blocks, both cars stand
static const int GetOutOnFootDistance = 7; // blocks, target is on foot
static const int GetOutInTrafficDistance = 10; // blocks
static const float GetOutInTrafficTime = 2.0f; // seconds, car stands for this time
static const int GetOutSpeed = 4; // pixels per tick, officer gets out when both cars are slower
static const int ShootWantedLevel = 3; // officers shoot at target on foot
static const int GoBackDistance = 6; // blocks, officer goes back to car when target drives further away
static const int GoBackOnFootDistance = 10; // blocks, same for target on foot
static const int MaxUnits = 100;
static const int RoadblockWantedLevel = 3;
static const int RoadblockMachineGunLevel = 4;
static const int RoadblockChaseDistance = 15; // blocks, between target and nearest police car
static const int RoadblockLookAhead = 10; // blocks
static const int RoadblockMaxWidth = 6; // blocks
static const int RoadblockShootDistance = 6; // blocks
static const float RoadblockTime = 16.0f; // seconds, after police or player saw it
static const float VoiceDelay = 2.14f; // seconds
static const int VoiceVariants = 3;
static const int VoiceVariantStep = 4;

PoliceManager gPolice;

// Position of roadblock parts on road, angles are fix16
struct RoadblockLayout
{
    glm::ivec3 mStep; // to next block across road
    int mCarAngle;
    int mBarrierAngle;
    glm::ivec3 mOfficerOffset; // pixels, from block center
};

// @returns null when block does not have exactly one road direction
static const RoadblockLayout* GetRoadblockLayout(const glm::ivec3& roadBlock)
{
    static const RoadblockLayout Layouts[] = // for roads to south, east, north and west
    {
        { {1, 0, 0}, 0xfa, FIX16_NORTH, {0, 0, -8} },
        { {0, -1, 0}, 0x1fc, FIX16_WEST, {-8, 0, 0} },
        { {-1, 0, 0}, 0x2f8, FIX16_SOUTH, {0, 0, -24} },
        { {0, 1, 0}, 0x6, FIX16_EAST, {-24, 0, 0} },
    };

    const MapBlockInfo* blockInfo = gGameMap.GetBlockInfo(roadBlock);
    const int roadDirection = Convert::OrientationToFix16(GameMapHelpers::GetRoadHeading(blockInfo));
    return (blockInfo->GetDirectionsCount() == 1) ? &Layouts[roadDirection / FIX16_QUARTER_TURN] : nullptr;
}

static glm::vec3 GetGroundPosition(const glm::ivec3& mapBlock)
{
    glm::vec3 position = Convert::MapBlockToMeters(mapBlock);
    position.y = gGameMap.GetHeightAtPosition(position);
    return position;
}

static bool IsSeenByPlayer(const glm::vec3& position)
{
    return gCarnageGame.IsWithinPlayerView(glm::vec2(position.x, position.z), true);
}

void PoliceManager::EnterWorld()
{
    mUnits.reserve(MaxUnits);
    mRoadblockEndTimes.assign(gGameMap.mRoadblocks.size(), 0.0f);
    for (const std::vector<glm::ivec3>& currRoute: gGameMap.mPoliceRoutes)
    {
        mUnits.emplace_back();
        mUnits.back().mRoute = currRoute;
        CreatePatrol(mUnits.back());
    }
}

void PoliceManager::ClearWorld()
{
    mUnits.clear();
    mNextVoiceTime = 0.0f;
}

void PoliceManager::UpdateFrame()
{
    UpdateRoadblocks();

    // search of route is slow, only one unit does it in each frame
    bool isRouteFound = false;
    for (PoliceUnit& currUnit: mUnits)
    {
        if (!gGameCheatsWindow.mEnablePolice)
        {
            RemoveUnit(currUnit);
        }
        else if (IsUnitLost(currUnit))
        {
            StopChase(currUnit);
            ReplaceLostUnit(currUnit);
        }
        else if (!currUnit.mTarget && !isRouteFound)
        {
            isRouteFound = UpdatePatrol(currUnit);
        }
    }
    UpdateChases();
}

void PoliceManager::CreatePatrol(PoliceUnit& unit)
{
    const glm::ivec3& mapBlock = unit.mRoute.front();
    if (CreateCar(unit, mapBlock, GameMapHelpers::GetRoadHeading(gGameMap.GetBlockInfo(mapBlock))))
    {
        unit.mRoutePoint = 0;
        unit.mTarget.reset();
    }
}

bool PoliceManager::CreateCar(PoliceUnit& unit, const glm::ivec3& mapBlock, cxx::angle_t heading)
{
    Vehicle* car = gGameObjectsManager.CreateVehicle(GetGroundPosition(mapBlock), heading, eVehicle_Police);
    if (car == nullptr)
        return false;

    Pedestrian* officer = gTrafficManager.GenerateRandomTrafficCarDriver(car);
    officer->mObjectFlags = officer->mObjectFlags & ~GameObjectFlags_Traffic;

    unit.mCar = car;
    unit.mOfficer = officer;
    return true;
}

bool PoliceManager::UpdatePatrol(PoliceUnit& unit)
{
    if (!unit.mOfficer->IsCarDriver())
    {
        ReturnToCar(unit);
        return false;
    }

    if (unit.mRoute.empty())
        return false;

    AiCharacterController* controller = AiManager::GetAiController(unit.mOfficer);
    if (controller->IsOnRoute())
        return false;

    unit.mRoutePoint = (unit.mRoutePoint + 1) % unit.mRoute.size();
    controller->DriveToBlock(unit.mRoute[unit.mRoutePoint], PatrolSpeed);
    return true;
}

void PoliceManager::UpdateChases()
{
    for (PoliceUnit& currUnit: mUnits)
    {
        currUnit.mIsChasing = false;
    }

    for (HumanPlayer* currPlayer: gCarnageGame.mHumanPlayers)
    {
        if ((currPlayer == nullptr) || currPlayer->mCharacter->IsDeadOrArrested())
            continue;

        Pedestrian* target = currPlayer->mCharacter;
        const int wantedLevel = currPlayer->GetWantedLevel();
        for (int icar = 0; icar < wantedLevel; ++icar)
        {
            PoliceUnit* unit = FindNearestFreeUnit(target->mTransform.GetPosition2());
            if (unit == nullptr)
                break;

            Chase(*unit, target, wantedLevel);

            const bool isLeader = (icar == 0) && unit->mOfficer->IsCarDriver() && (GetTargetDistance(*unit) < RoadblockChaseDistance);
            if (isLeader && (wantedLevel >= RoadblockWantedLevel) && target->mCurrentCar)
            {
                CreateRoadblock(currPlayer);
            }
        }
    }

    for (PoliceUnit& currUnit: mUnits)
    {
        if (!currUnit.mIsChasing && (currUnit.mRoadblock < 0))
        {
            StopChase(currUnit);
        }
    }
}

PoliceManager::PoliceUnit* PoliceManager::FindNearestFreeUnit(const glm::vec2& position)
{
    PoliceUnit* nearestUnit = nullptr;
    float nearestDistance2 = 0.0f;
    for (PoliceUnit& currUnit: mUnits)
    {
        if (currUnit.mIsChasing || (currUnit.mRoadblock >= 0) || IsUnitLost(currUnit))
            continue;

        const float distance2 = glm::distance2(currUnit.mCar->mTransform.GetPosition2(), position);
        if ((nearestUnit == nullptr) || (distance2 < nearestDistance2))
        {
            nearestUnit = &currUnit;
            nearestDistance2 = distance2;
        }
    }
    return nearestUnit;
}

void PoliceManager::Chase(PoliceUnit& unit, Pedestrian* target, int wantedLevel)
{
    const bool isNewChase = (unit.mTarget != target) || (unit.mWantedLevel != wantedLevel);
    unit.mIsChasing = true;
    unit.mTarget = target;
    unit.mWantedLevel = wantedLevel;

    if (isNewChase || (unit.mCar->GetSpeedPixels() > 0))
    {
        unit.mLastMoveTime = gTimeManager.mGameTime;
    }

    AiCharacterController* controller = AiManager::GetAiController(unit.mOfficer);
    if (unit.mOfficer->IsCarDriver())
    {
        unit.mCar->EnableEmergencyLights(true);
        if (IsTargetInReach(unit))
        {
            SetOfficerTask(unit, eOfficerTask_Arrest);
        }
        else if (isNewChase || (controller->GetAiMode() != ePedestrianAiMode_DrivingCar))
        {
            controller->HuntPedestrian(target, ChaseSpeeds[wantedLevel - 1]);
        }
    }
    else if (IsTargetGone(unit))
    {
        ReturnToCar(unit);
    }
    else
    {
        const eOfficerTask nextTask = GetNextTask(unit);
        if (isNewChase || (nextTask != unit.mTask))
        {
            SetOfficerTask(unit, nextTask);
        }
        PlayVoice(unit.mOfficer, target->mCurrentCar ? SfxVoice_PoliceNearCar : SfxVoice_PoliceChase);
    }
}

static bool IsShooting(Pedestrian* target)
{
    return target->GetCtlState().mShoot && (target->GetWeapon().mWeaponID != eWeapon_Fists);
}

PoliceManager::eOfficerTask PoliceManager::GetNextTask(const PoliceUnit& unit)
{
    if (const Vehicle* targetCar = unit.mTarget->mCurrentCar)
    {
        const bool isCarClosed = targetCar->IsLocked() || (targetCar->GetSpeedPixels() >= GetOutSpeed);
        return isCarClosed ? eOfficerTask_ShootCar : eOfficerTask_Arrest;
    }

    const bool isArmed = (unit.mWantedLevel >= ShootWantedLevel) || IsShooting(unit.mTarget) || (unit.mTask == eOfficerTask_ArmedArrest);
    return isArmed ? eOfficerTask_ArmedArrest : eOfficerTask_Arrest;
}

void PoliceManager::SetOfficerTask(PoliceUnit& unit, eOfficerTask task)
{
    unit.mTask = task;

    Pedestrian* officer = unit.mOfficer;
    if (task == eOfficerTask_Arrest)
    {
        officer->ChangeWeapon(eWeapon_Fists);
    }
    else
    {
        const bool isMachineGun = (unit.mRoadblock >= 0) && (unit.mWantedLevel >= RoadblockMachineGunLevel);
        const eWeaponID weaponID = isMachineGun ? eWeapon_Machinegun : eWeapon_Pistol;
        officer->GetWeapon(weaponID).SetUnlimited();
        officer->ChangeWeapon(weaponID);
    }

    AiCharacterController* controller = AiManager::GetAiController(officer);
    if ((task == eOfficerTask_ShootCar) || (task == eOfficerTask_Guard))
    {
        Pedestrian* target = (task == eOfficerTask_Guard) ? nullptr : (Pedestrian*) unit.mTarget;
        controller->AttackTarget(target, PedestrianAttackParams {});
        return;
    }

    controller->ArrestPedestrian(unit.mTarget);
    if (IsShooting(unit.mTarget))
    {
        controller->DelayShot();
    }
}

void PoliceManager::UpdateRoadblocks()
{
    const bool isPlayerWanted = std::any_of(std::begin(gCarnageGame.mHumanPlayers), std::end(gCarnageGame.mHumanPlayers), [](const HumanPlayer* player)
    {
        return player && (player->GetWantedLevel() >= RoadblockWantedLevel);
    });
    if (!isPlayerWanted)
    {
        std::fill(mRoadblockEndTimes.begin(), mRoadblockEndTimes.end(), 0.0f);
    }

    for (PoliceUnit& currUnit: mUnits)
    {
        if ((currUnit.mRoadblock >= 0) && !IsUnitLost(currUnit))
        {
            GuardRoadblock(currUnit);
        }
    }

    cxx::erase_elements_if(mUnits, [this](PoliceUnit& unit)
    {
        const bool isBusy = (unit.mRoadblock >= 0) ? (gTimeManager.mGameTime < mRoadblockEndTimes[unit.mRoadblock]) : (bool) unit.mTarget;
        if (!unit.mRoute.empty() || (gGameCheatsWindow.mEnablePolice && (isBusy || IsUnitSeen(unit))))
            return false;

        RemoveUnit(unit);
        return true;
    });
}

void PoliceManager::GuardRoadblock(PoliceUnit& unit)
{
    if (gCarnageGame.IsWithinPlayerView(unit.mCar->mTransform.GetPosition2(), false))
    {
        mRoadblockEndTimes[unit.mRoadblock] = gTimeManager.mGameTime + RoadblockTime;
    }

    const HumanPlayer* player = unit.mTarget ? unit.mTarget->GetHumanPlayer() : nullptr;
    const int wantedLevel = (player && !unit.mTarget->IsDeadOrArrested()) ? player->GetWantedLevel() : 0;
    const bool isTargetNear = (wantedLevel > 0) && (GetTargetDistance(unit) < RoadblockShootDistance);
    const Vehicle* targetCar = isTargetNear ? unit.mTarget->mCurrentCar : nullptr;
    if (isTargetNear && ((targetCar == nullptr) || (targetCar->GetSpeedPixels() == 0)))
    {
        unit.mRoadblock = -1; // unit can chase
        return;
    }

    const eOfficerTask nextTask = isTargetNear ? eOfficerTask_ShootCar : eOfficerTask_Guard;
    if ((nextTask != unit.mTask) || (wantedLevel != unit.mWantedLevel))
    {
        unit.mWantedLevel = wantedLevel;
        SetOfficerTask(unit, nextTask);
    }
}

void PoliceManager::CreateRoadblock(const HumanPlayer* player)
{
    const Vehicle* car = player->mCharacter->mCurrentCar;
    const int layer = GameMapManager::GetLayerAtPosition(car->mTransform.mPosition);
    const glm::ivec2 position = Convert::MetersToFixed(car->mTransform.GetPosition2());
    const glm::ivec2 direction = Convert::Fix16ToVector(Convert::SnapFix16ToAxis(Convert::OrientationToFix16(car->mTransform.mOrientation)));
    for (int distance = 0; distance <= RoadblockLookAhead; ++distance)
    {
        const glm::ivec2 point = position + direction * (distance * PIXELS_PER_MAP_UNIT);
        const glm::ivec3 mapBlock (Convert::FixedToBlocks(point.x), Convert::FixedToBlocks(point.y), layer);
        if (!GameMapManager::IsInsideMap(mapBlock))
            return;

        if (gGameMap.GetBlockInfo(mapBlock)->mTrafficHint != eTrafficHint_TrafficLights)
            continue;

        const int roadblock = FindRoadblock(mapBlock);
        if (roadblock < 0)
            return;

        const bool isClosed = (gTimeManager.mGameTime < mRoadblockEndTimes[roadblock]) ||
            cxx::contains_if(mUnits, [roadblock](const PoliceUnit& unit) { return unit.mRoadblock == roadblock; });
        mRoadblockEndTimes[roadblock] = gTimeManager.mGameTime + RoadblockTime;
        if (isClosed)
            return;

        for (const glm::ivec3& currRoad: gGameMap.mRoadblocks[roadblock])
        {
            CloseRoad(roadblock, currRoad, player->mCharacter);
        }
        return;
    }
}

int PoliceManager::FindRoadblock(const glm::ivec3& lightBlock)
{
    int junction = 0;
    TrafficLightsManager::eLightColor color;
    if (!gTrafficLights.GetLight(lightBlock.x, lightBlock.y, junction, color))
        return -1;

    // rotation of marker object at junction is index of roadblock
    for (const StartupObjectPosStruct& currObject: gGameMap.mStartupObjects)
    {
        if (currObject.IsCarObject() || (currObject.mType != GameObjectType_MapMarker))
            continue;

        int markerJunction = 0;
        const glm::ivec2 markerBlock = Convert::PixelsToMapUnits(glm::ivec2(currObject.mX, currObject.mY));
        if (gTrafficLights.GetLight(markerBlock.x, markerBlock.y, markerJunction, color) && (markerJunction == junction))
            return (currObject.mRotation < (int) gGameMap.mRoadblocks.size()) ? currObject.mRotation : -1;
    }
    return -1;
}

static bool IsPlaceFree(const glm::vec3& position)
{
    PhysicsQueryResult queryResult;
    gPhysics.QueryObjectsWithinBox(position, glm::vec2(0.5f * METERS_PER_MAP_UNIT), queryResult,
        CollisionGroup_Car | CollisionGroup_Pedestrian | CollisionGroup_Obstacle);

    // place of removed car is free only next time
    for (int icurr = 0; icurr < queryResult.mElementsCount; ++icurr)
    {
        Vehicle* car = ToVehicle(queryResult.mElements[icurr].mPhysicsObject->mGameObject);
        if (car && !gCarnageGame.IsWithinPlayerView(car->mTransform.GetPosition2(), false))
        {
            gTrafficManager.TryRemoveTrafficCar(car);
        }
    }
    return queryResult.IsNull();
}

void PoliceManager::CloseRoad(int roadblock, const glm::ivec3& roadBlock, Pedestrian* target)
{
    const RoadblockLayout* layout = GetRoadblockLayout(roadBlock);
    if ((layout == nullptr) || IsSeenByPlayer(Convert::MapBlockToMeters(roadBlock)))
        return;

    glm::ivec3 mapBlock = roadBlock;
    if (gCarnageGame.GetCurrentCity()->mHasSecondLaneRoadblocks)
    {
        mapBlock -= layout->mStep;
    }

    int width = 0;
    while ((width < RoadblockMaxWidth) && (gGameMap.GetBlockInfo(mapBlock + layout->mStep * width)->mGroundType == eGroundType_Road))
    {
        ++width;
    }

    for (int iblock = 0; iblock < width; iblock += 2, mapBlock += layout->mStep)
    {
        const RoadblockLayout* laneLayout = GetRoadblockLayout(mapBlock);
        if ((laneLayout == nullptr) || ((int) mUnits.size() >= MaxUnits) || !IsPlaceFree(GetGroundPosition(mapBlock)))
            continue;

        PoliceUnit unit;
        if (!CreateCar(unit, mapBlock, Convert::Fix16ToOrientation(laneLayout->mCarAngle)))
            continue;

        // officer and barrier are on next block
        mapBlock += layout->mStep;
        const glm::vec3 barrierPosition = GetGroundPosition(mapBlock);
        unit.mBarrier = gGameObjectsManager.CreateObstacle(barrierPosition, Convert::Fix16ToOrientation(layout->mBarrierAngle),
            &gGameMap.mStyleData.mObjects[GameObjectType_Barrier3]);

        unit.mOfficer->PutOnFoot();
        unit.mOfficer->SetPosition(barrierPosition + Convert::PixelsToMeters(layout->mOfficerOffset));
        unit.mCar->EnableEmergencyLights(true);
        unit.mTarget = target;
        unit.mRoadblock = roadblock;
        SetOfficerTask(unit, eOfficerTask_Guard);
        mUnits.push_back(unit);
    }
}

void PoliceManager::StopChase(PoliceUnit& unit)
{
    if (!unit.mTarget)
        return;

    unit.mTarget.reset();
    unit.mRoadblock = -1;
    if (unit.mCar)
    {
        unit.mCar->EnableEmergencyLights(false);
    }

    AiCharacterController* controller = AiManager::GetAiController(unit.mOfficer);
    if (IsUnitLost(unit))
    {
        if (controller)
        {
            unit.mOfficer->ChangeWeapon(eWeapon_Fists);
            controller->StartWandering();
        }
    }
    else if (unit.mOfficer->IsCarDriver())
    {
        controller->StartDrivingCar();
    }
    else
    {
        ReturnToCar(unit);
    }
}

void PoliceManager::ReturnToCar(PoliceUnit& unit)
{
    unit.mTask = eOfficerTask_None;

    AiCharacterController* controller = AiManager::GetAiController(unit.mOfficer);
    if (controller->GetAiMode() != ePedestrianAiMode_EnteringCar)
    {
        unit.mOfficer->ChangeWeapon(eWeapon_Fists);
        controller->EnterCar(unit.mCar, eCarSeat_Driver);
    }

    // walls can stop officer on its way
    if (!IsSeenByPlayer(unit.mOfficer->mTransform.mPosition) && !IsSeenByPlayer(unit.mCar->mTransform.mPosition))
    {
        unit.mOfficer->PutInsideCar(unit.mCar, eCarSeat_Driver);
    }
}

int PoliceManager::GetTargetDistance(const PoliceUnit& unit)
{
    const glm::vec2 distance = glm::abs(unit.mTarget->mTransform.GetPosition2() - unit.mOfficer->mTransform.GetPosition2());
    return (int) Convert::MetersToMapUnits(std::max(distance.x, distance.y));
}

bool PoliceManager::IsTargetInReach(const PoliceUnit& unit)
{
    const Vehicle* targetCar = unit.mTarget->mCurrentCar;
    if ((unit.mCar->GetSpeedPixels() >= GetOutSpeed) || (targetCar && (targetCar->GetSpeedPixels() >= GetOutSpeed)))
        return false;

    // other cars can stop unit on its way
    const bool isBlocked = (gTimeManager.mGameTime - unit.mLastMoveTime) > GetOutInTrafficTime;
    int getOutDistance = GetOutOnFootDistance;
    if (targetCar)
    {
        const bool isStopped = (unit.mCar->GetSpeedPixels() == 0) && (targetCar->GetSpeedPixels() == 0);
        const bool isSameLayer = GameMapManager::GetLayerAtPosition(unit.mCar->mTransform.mPosition) == GameMapManager::GetLayerAtPosition(targetCar->mTransform.mPosition);
        getOutDistance = (isStopped && isSameLayer) ? GetOutStoppedDistance : GetOutDistance;
    }
    return GetTargetDistance(unit) < (isBlocked ? GetOutInTrafficDistance : getOutDistance);
}

bool PoliceManager::IsTargetGone(const PoliceUnit& unit)
{
    const int distance = GetTargetDistance(unit);
    if (const Vehicle* targetCar = unit.mTarget->mCurrentCar)
        return (targetCar->GetSpeedPixels() >= GetOutSpeed) && (distance > GoBackDistance);

    return distance > GoBackOnFootDistance;
}

void PoliceManager::PlayVoice(Pedestrian* officer, SfxSampleIndex voiceIndex)
{
    const bool isArrest = (voiceIndex == SfxVoice_PoliceArrest);
    if (!isArrest && (gTimeManager.mGameTime < mNextVoiceTime))
        return;

    mNextVoiceTime = gTimeManager.mGameTime + VoiceDelay;
    const int variant = officer->mObjectID % VoiceVariants;
    officer->StartGameObjectSound(ePedSfxChannelIndex_Voice, eSfxSampleType_Voice, voiceIndex + variant * VoiceVariantStep, SfxFlags_None);
}

bool PoliceManager::IsUnitLost(const PoliceUnit& unit)
{
    const Vehicle* car = unit.mCar;
    const Pedestrian* officer = unit.mOfficer;
    if ((car == nullptr) || car->IsWrecked() || (officer == nullptr) || officer->IsDead() || officer->IsBurn())
        return true;

    const Pedestrian* driver = car->GetCarDriver();
    return driver && (driver != officer);
}

void PoliceManager::ReplaceLostUnit(PoliceUnit& unit)
{
    if (unit.mRoute.empty() || IsSeenByPlayer(Convert::MapBlockToMeters(unit.mRoute.front())) || IsUnitSeen(unit))
        return;

    if (RemoveUnit(unit))
    {
        CreatePatrol(unit);
    }
}

bool PoliceManager::IsUnitSeen(const PoliceUnit& unit)
{
    return (unit.mCar && IsSeenByPlayer(unit.mCar->mTransform.mPosition)) ||
        (unit.mOfficer && IsSeenByPlayer(unit.mOfficer->mTransform.mPosition)) ||
        (unit.mBarrier && IsSeenByPlayer(unit.mBarrier->mTransform.mPosition));
}

bool PoliceManager::RemoveUnit(PoliceUnit& unit)
{
    Vehicle* car = unit.mCar;
    Pedestrian* officer = unit.mOfficer;
    if (officer)
    {
        officer->MarkForDeletion();
    }
    if (unit.mBarrier)
    {
        unit.mBarrier->MarkForDeletion();
    }

    const bool isCarStolen = car && cxx::contains_if(car->mPassengers, [officer](const Pedestrian* pedestrian) { return pedestrian != officer; });
    if (isCarStolen)
        return false;

    if (car && !car->mIsMissionCar)
    {
        car->MarkForDeletion();
    }
    return true;
}
