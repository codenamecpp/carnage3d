#include "stdafx.h"
#include "PoliceManager.h"
#include "AiCharacterController.h"
#include "AiManager.h"
#include "CarnageGame.h"
#include "GameCheatsWindow.h"
#include "GameMapHelpers.h"
#include "GameMapManager.h"
#include "GameObjectsManager.h"
#include "HumanPlayer.h"
#include "Pedestrian.h"
#include "TimeManager.h"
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
static const float VoiceDelay = 2.14f; // seconds
static const int VoiceVariants = 3;
static const int VoiceVariantStep = 4;

PoliceManager gPolice;

static bool IsSeenByPlayer(const glm::vec3& position)
{
    return gCarnageGame.IsWithinPlayerView(glm::vec2(position.x, position.z), true);
}

void PoliceManager::EnterWorld()
{
    for (const std::vector<glm::ivec3>& currRoute: gGameMap.mPoliceRoutes)
    {
        mUnits.emplace_back();
        mUnits.back().mRoute = currRoute;
        CreateCar(mUnits.back());
    }
}

void PoliceManager::ClearWorld()
{
    mUnits.clear();
    mNextVoiceTime = 0.0f;
}

void PoliceManager::UpdateFrame()
{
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

void PoliceManager::CreateCar(PoliceUnit& unit)
{
    const glm::ivec3& mapBlock = unit.mRoute.front();
    glm::vec3 position = Convert::MapBlockToMeters(mapBlock);
    position.y = gGameMap.GetHeightAtPosition(position);
    const cxx::angle_t heading = GameMapHelpers::GetRoadHeading(gGameMap.GetBlockInfo(mapBlock));

    Vehicle* car = gGameObjectsManager.CreateVehicle(position, heading, eVehicle_Police);
    if (car == nullptr)
        return;

    Pedestrian* officer = gTrafficManager.GenerateRandomTrafficCarDriver(car);
    officer->mObjectFlags = officer->mObjectFlags & ~GameObjectFlags_Traffic;

    unit.mRoutePoint = 0;
    unit.mCar = car;
    unit.mOfficer = officer;
    unit.mTarget.reset();
}

bool PoliceManager::UpdatePatrol(PoliceUnit& unit)
{
    if (!unit.mOfficer->IsCarDriver())
    {
        ReturnToCar(unit);
        return false;
    }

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
            if (PoliceUnit* unit = FindNearestFreeUnit(target->mTransform.GetPosition2()))
            {
                Chase(*unit, target, wantedLevel);
            }
        }
    }

    for (PoliceUnit& currUnit: mUnits)
    {
        if (!currUnit.mIsChasing)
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
        if (currUnit.mIsChasing || IsUnitLost(currUnit))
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
        officer->GetWeapon(eWeapon_Pistol).SetUnlimited();
        officer->ChangeWeapon(eWeapon_Pistol);
    }

    AiCharacterController* controller = AiManager::GetAiController(officer);
    if (task == eOfficerTask_ShootCar)
    {
        controller->AttackTarget(unit.mTarget, PedestrianAttackParams {});
        return;
    }

    controller->ArrestPedestrian(unit.mTarget);
    if (IsShooting(unit.mTarget))
    {
        controller->DelayShot();
    }
}

void PoliceManager::StopChase(PoliceUnit& unit)
{
    if (!unit.mTarget)
        return;

    unit.mTarget.reset();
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
    if (IsSeenByPlayer(Convert::MapBlockToMeters(unit.mRoute.front())))
        return;

    Vehicle* car = unit.mCar;
    Pedestrian* officer = unit.mOfficer;
    if ((car && IsSeenByPlayer(car->mTransform.mPosition)) || (officer && IsSeenByPlayer(officer->mTransform.mPosition)))
        return;

    if (RemoveUnit(unit))
    {
        CreateCar(unit);
    }
}

bool PoliceManager::RemoveUnit(PoliceUnit& unit)
{
    Vehicle* car = unit.mCar;
    Pedestrian* officer = unit.mOfficer;
    if (officer)
    {
        officer->MarkForDeletion();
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
