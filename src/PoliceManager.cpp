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
#include "TrafficManager.h"
#include "Vehicle.h"

static const int PatrolSpeed = 25; // pixels per tick
static const int ChaseSpeeds[GAME_MAX_WANTED_LEVEL] = {30, 35, 38, 38}; // same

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
        if ((currPlayer == nullptr) || currPlayer->mCharacter->IsDead())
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
        if (currUnit.mTarget && !currUnit.mIsChasing && !IsUnitLost(currUnit))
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
    unit.mIsChasing = true;
    if ((unit.mTarget == target) && (unit.mWantedLevel == wantedLevel))
        return;

    unit.mTarget = target;
    unit.mWantedLevel = wantedLevel;
    unit.mCar->EnableEmergencyLights(true);
    AiManager::GetAiController(unit.mOfficer)->HuntPedestrian(target, ChaseSpeeds[wantedLevel - 1]);
}

void PoliceManager::StopChase(PoliceUnit& unit)
{
    unit.mTarget.reset();
    unit.mCar->EnableEmergencyLights(false);
    AiManager::GetAiController(unit.mOfficer)->StartDrivingCar();
}

bool PoliceManager::IsUnitLost(const PoliceUnit& unit)
{
    const Vehicle* car = unit.mCar;
    const Pedestrian* officer = unit.mOfficer;
    return (car == nullptr) || car->IsWrecked() || (officer == nullptr) || officer->IsDead() || (officer->mCurrentCar != car);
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
