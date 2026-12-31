#include "stdafx.h"
#include "FireTruckManager.h"
#include "AiCharacterController.h"
#include "GameMapManager.h"
#include "GameObjectHelpers.h"
#include "TimeManager.h"

static const int MaxFireTrucks = 3;
static const int NearFiresDistance = 40; // blocks, one fire truck works in this area
static const int FireRoadDistance = 4; // blocks
static const int FireStopDistance = 5; // blocks
static const int MaxWaterDistance = 320; // pixels
static const float HoseRotationSpeed = (3 * 360.0f / 1024) * GTA_TICKS_PER_SECOND; // degrees per second
static const float SprayTime = 261 / GTA_TICKS_PER_SECOND; // seconds
static const float WorkTime = 2500 / GTA_TICKS_PER_SECOND; // seconds

FireTruckManager gFireTrucks;

static bool HasRoadNear(const glm::ivec3& mapBlock)
{
    for (int offsetY = -FireRoadDistance; offsetY <= FireRoadDistance; ++offsetY)
    for (int offsetX = -FireRoadDistance; offsetX <= FireRoadDistance; ++offsetX)
    {
        if (gGameMap.GetBlockInfo(mapBlock.x + offsetX, mapBlock.z + offsetY, mapBlock.y)->mGroundType == eGroundType_Road)
            return true;
    }
    return false;
}

void FireTruckManager::ClearWorld()
{
    mFireTrucks.clear();
    mNewFires.clear();
}

void FireTruckManager::CallFireTruck(Decoration* fire)
{
    mNewFires.emplace_back(fire);
}

bool FireTruckManager::IsFireTruckCalled(const Decoration* fire) const
{
    return std::any_of(mFireTrucks.begin(), mFireTrucks.end(), [fire](const FireTruck& truck)
    {
        return ToDecoration(truck.mFire) == fire;
    });
}

void FireTruckManager::UpdateFrame()
{
    for (const GameObjectHandle& currFire: mNewFires)
    {
        Decoration* fire = ToDecoration(currFire);
        if (fire && IsFireTruckNecessary(fire))
        {
            SendFireTruck(fire);
        }
    }
    mNewFires.clear();

    for (size_t itruck = mFireTrucks.size(); itruck-- > 0; )
    {
        if (!UpdateFireTruck(mFireTrucks[itruck]))
        {
            ReleaseFire(mFireTrucks[itruck]);
            mFireTrucks.erase(mFireTrucks.begin() + itruck);
        }
    }
}

bool FireTruckManager::IsFireTruckNecessary(const Decoration* fire) const
{
    const Vehicle* car = ToVehicle(fire->GetParentObject());
    if (car && (car->IsRailCar() || (car->mCarInfo->mClassID == eVehicleClass_Boat)))
        return false;

    for (const FireTruck& currTruck: mFireTrucks)
    {
        const glm::ivec2 distance = GameMapManager::GetBlockDistance(currTruck.mFirePosition, fire->mTransform.mPosition);
        if ((currTruck.mTask != eFireTruckTask_DriveToStation) && (distance.x + distance.y < NearFiresDistance))
            return false;
    }
    return HasRoadNear(Convert::MetersToMapUnits(fire->mTransform.mPosition));
}

void FireTruckManager::SendFireTruck(Decoration* fire)
{
    FireTruck fireTruck;
    if (mFireTrucks.size() == MaxFireTrucks)
    {
        // truck on its way back goes to new fire
        auto found = std::find_if(mFireTrucks.begin(), mFireTrucks.end(), [](const FireTruck& truck)
        {
            return (truck.mTask == eFireTruckTask_DriveToStation) && (gTimeManager.mGameTime < truck.mWorkEndTime) && !truck.IsLost();
        });
        if (found == mFireTrucks.end())
            return;

        fireTruck = *found;
        mFireTrucks.erase(found);
    }
    else
    {
        if (!fireTruck.Create(eAccidentServise_FireStation, eVehicle_FireTruck, ePedestrianType_Fireman, fire->mTransform.mPosition))
            return;

        fireTruck.mWorkEndTime = gTimeManager.mGameTime + WorkTime;
    }

    // fire burns until truck puts it out
    fire->SetLifeDuration(0);

    fireTruck.mFire = fire;
    fireTruck.mFirePosition = fire->mTransform.mPosition;
    fireTruck.mTask = eFireTruckTask_DriveToFire;
    fireTruck.DriveTo(fireTruck.mFirePosition);
    mFireTrucks.push_back(fireTruck);
}

bool FireTruckManager::UpdateFireTruck(FireTruck& fireTruck)
{
    if (fireTruck.IsLost())
    {
        fireTruck.Release();
        return false;
    }

    if (gTimeManager.mGameTime >= fireTruck.mWorkEndTime)
    {
        // truck stays here until player does not see it
        if (fireTruck.mFire)
        {
            PutOutFire(fireTruck);
        }
        fireTruck.GetDriverController()->WaitInCar();
        fireTruck.mTask = eFireTruckTask_DriveToStation;
    }

    if (fireTruck.mTask == eFireTruckTask_DriveToStation)
        return fireTruck.UpdateDriveHome();

    const bool isPutOut = (fireTruck.mTask >= eFireTruckTask_SprayWater);
    if (!isPutOut && !fireTruck.mFire)
    {
        DriveToStation(fireTruck);
        return true;
    }

    Vehicle* car = fireTruck.mCar;
    AiCharacterController* driver = fireTruck.GetDriverController();
    const float hoseRotation = HoseRotationSpeed * gTimeManager.mGameFrameDelta;
    switch (fireTruck.mTask)
    {
        case eFireTruckTask_DriveToFire:
            if (fireTruck.IsArrived() || IsPassingFire(fireTruck))
            {
                driver->WaitInCar();
                fireTruck.mTask = eFireTruckTask_AimHose;
            }
        break;

        case eFireTruckTask_AimHose:
            fireTruck.mFirePosition = fireTruck.mFire->mTransform.mPosition;
            if ((car->GetSpeedPixels() == 0) && car->AimTurret(glm::vec2(fireTruck.mFirePosition.x, fireTruck.mFirePosition.z), hoseRotation))
            {
                fireTruck.mTask = StartSpray(fireTruck) ? eFireTruckTask_SprayWater : eFireTruckTask_ReturnHose;
            }
        break;

        case eFireTruckTask_SprayWater:
            if (gTimeManager.mGameTime >= fireTruck.mSprayEndTime)
            {
                driver->WaitInCar();
                fireTruck.mTask = eFireTruckTask_ReturnHose;
            }
        break;

        case eFireTruckTask_ReturnHose:
            if (car->AimTurret(car->mTransform.GetPosition2(), hoseRotation))
            {
                DriveToStation(fireTruck);
            }
        break;

        default:
        break;
    }
    return true;
}

void FireTruckManager::DriveToStation(FireTruck& fireTruck)
{
    ReleaseFire(fireTruck);
    fireTruck.mTask = eFireTruckTask_DriveToStation;
    fireTruck.DriveHome();
}

bool FireTruckManager::IsPassingFire(const FireTruck& fireTruck)
{
    const glm::vec3& position = fireTruck.mCar->mTransform.mPosition;
    if (GameMapManager::GetLayerAtPosition(position) != GameMapManager::GetLayerAtPosition(fireTruck.mFirePosition))
        return false;

    const glm::vec2 nextBlock = fireTruck.mCar->mTransform.GetDirectionVector() * METERS_PER_MAP_UNIT;
    const glm::ivec2 distance = GameMapManager::GetBlockDistance(position, fireTruck.mFirePosition);
    const glm::ivec2 nextDistance = GameMapManager::GetBlockDistance(position + glm::vec3(nextBlock.x, 0.0f, nextBlock.y), fireTruck.mFirePosition);
    const int blocks = std::max(distance.x, distance.y);
    return (blocks < FireStopDistance) && (std::max(nextDistance.x, nextDistance.y) >= blocks);
}

bool FireTruckManager::StartSpray(FireTruck& fireTruck)
{
    Vehicle* car = fireTruck.mCar;
    const glm::vec2 hosePosition = car->GetTurretMuzzlePosition();
    const glm::vec2 firePosition (fireTruck.mFirePosition.x, fireTruck.mFirePosition.z);
    const float distance = glm::distance(hosePosition, firePosition);

    glm::vec2 wallPoint;
    const float mapLayer = Convert::MetersToMapUnits(car->mTransform.mPosition.y);
    if ((distance > Convert::PixelsToMeters(MaxWaterDistance)) ||
        gGameMap.TraceSegment2D(Convert::MetersToMapUnits(hosePosition), Convert::MetersToMapUnits(firePosition), mapLayer, wallPoint))
        return false;

    PutOutFire(fireTruck);
    car->mWaterJetLength = distance;
    fireTruck.GetDriverController()->mCtlState.mShoot = true;
    fireTruck.mSprayEndTime = gTimeManager.mGameTime + SprayTime;
    return true;
}

void FireTruckManager::PutOutFire(FireTruck& fireTruck)
{
    if (Vehicle* car = ToVehicle(fireTruck.mFire->GetParentObject()))
    {
        car->SetBurnEffectActive(false);
    }
    else
    {
        fireTruck.mFire->MarkForDeletion();
    }
    fireTruck.mFire.reset();
}

void FireTruckManager::ReleaseFire(FireTruck& fireTruck)
{
    Decoration* fire = ToDecoration(fireTruck.mFire);
    if (fire && (fire->GetParentObject() == nullptr))
    {
        fire->SetLifeDuration(1);
    }
    fireTruck.mFire.reset();
}
