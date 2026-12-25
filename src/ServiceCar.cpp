#include "stdafx.h"
#include "ServiceCar.h"
#include "AiCharacterController.h"
#include "AiManager.h"
#include "CarnageGame.h"
#include "GameMapHelpers.h"
#include "GameMapManager.h"
#include "GameObjectsManager.h"
#include "Pedestrian.h"
#include "PhysicsManager.h"
#include "Vehicle.h"

static const int StopDistance = 5; // blocks, car that cannot drive further stops here

// Get place of nearest base, meters
static bool FindNearestBase(eAccidentServise service, const glm::vec3& position, glm::vec3& outPosition)
{
    const std::vector<glm::ivec3> bases = gGameMap.GetServiceBases(service, position);
    if (bases.empty())
        return false;

    outPosition = Convert::MapBlockToMeters(bases.front());
    outPosition.y = gGameMap.GetHeightAtPosition(outPosition);
    return true;
}

bool ServiceCar::Create(eAccidentServise service, eVehicleModel carModel, ePedestrianType driverType, const glm::vec3& position)
{
    glm::vec3 basePosition;
    if (!FindNearestBase(service, position, basePosition))
        return false;

    PhysicsQueryResult queryResult;
    gPhysics.QueryObjectsWithinBox(basePosition, glm::vec2(METERS_PER_MAP_UNIT * 0.5f), queryResult, CollisionGroup_Car);
    if (queryResult.mElementsCount > 0)
        return false;

    const cxx::angle_t heading = GameMapHelpers::GetRoadHeading(gGameMap.GetBlockAtPosition(basePosition));
    Vehicle* car = gGameObjectsManager.CreateVehicle(basePosition, heading, carModel);
    if (car == nullptr)
        return false;

    Pedestrian* driver = gGameObjectsManager.CreatePedestrian(basePosition, heading, driverType);
    gAiManager.CreateAiController(driver);
    driver->PutInsideCar(car, eCarSeat_Driver);
    car->mTrafficDriver = driver;

    mCar = car;
    mDriver = driver;
    mService = service;
    return true;
}

void ServiceCar::DriveTo(const glm::vec3& position)
{
    mCar->EnableEmergencyLights(true);
    DriveToBlockAt(position);
}

void ServiceCar::DriveHome()
{
    glm::vec3 position = mCar->mTransform.mPosition;
    FindNearestBase(mService, position, position);

    mCar->EnableEmergencyLights(false);
    DriveToBlockAt(position);
}

void ServiceCar::DriveToBlockAt(const glm::vec3& position)
{
    const glm::ivec3 mapBlock = Convert::MetersToMapUnits(position);
    GetDriverController()->DriveToBlock(glm::ivec3(mapBlock.x, mapBlock.z, mapBlock.y), mCar->mCarInfo->mMaxSpeed);
}

bool ServiceCar::UpdateDriveHome()
{
    AiCharacterController* driver = GetDriverController();
    if (driver->IsOnRoute())
        return true;

    driver->WaitInCar();
    if (gCarnageGame.IsWithinPlayerView(mCar->mTransform.GetPosition2(), true))
        return true;

    mCar->MarkForDeletion();
    mDriver->MarkForDeletion();
    return false;
}

bool ServiceCar::IsArrived(const GameObject* object) const
{
    const glm::ivec3 distance = glm::abs(Convert::MetersToMapUnits(mCar->mTransform.mPosition) - Convert::MetersToMapUnits(object->mTransform.mPosition));
    const bool isStopped = (std::max(distance.x, distance.z) < StopDistance) && (mCar->GetSpeedPixels() == 0);
    return isStopped || !GetDriverController()->IsOnRoute();
}

bool ServiceCar::IsLost() const
{
    return !mCar || mCar->IsWrecked() || !mDriver || mDriver->IsDead() || (mDriver->mCurrentCar != mCar);
}

void ServiceCar::Release()
{
    GameObject* objects[] = {mCar, mDriver};
    for (GameObject* currObject: objects)
    {
        if (currObject)
        {
            currObject->mObjectFlags = (currObject->mObjectFlags | GameObjectFlags_Traffic);
        }
    }
}

AiCharacterController* ServiceCar::GetDriverController() const
{
    return AiManager::GetAiController(mDriver);
}
