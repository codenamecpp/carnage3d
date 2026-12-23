#include "stdafx.h"
#include "MissionObjects.h"
#include "CarnageGame.h"
#include "GameMapManager.h"
#include "GameObjectHelpers.h"
#include "GameObjectsManager.h"
#include "Pedestrian.h"
#include "PhysicsManager.h"
#include "Vehicle.h"

Vehicle* MissionObjects::CreateCar(MissionObjectLine& objectLine)
{
    glm::vec3 position = objectLine.GetPosition();
    const glm::vec2 mapPosition = Convert::MetersToMapUnits(glm::vec2(position.x, position.z));
    const float layer = Convert::MetersToMapUnits(position.y);
    const bool isInsideMap = (mapPosition.x >= 0.0f) && (mapPosition.x < MAP_DIMENSIONS) && (mapPosition.y >= 0.0f) && (mapPosition.y < MAP_DIMENSIONS) && (layer >= 0.0f) && (layer < MAP_LAYERS_COUNT);
    if (!isInsideMap)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Mission car at line %d is outside the map", objectLine.mLineNumber);
        return nullptr;
    }

    position.y = gGameMap.GetHeightAtPosition(position);

    Vehicle* car = nullptr;
    eVehicleModel carModel;
    if (cxx::parse_enum_int(objectLine.mParams[0], carModel))
    {
        car = gGameObjectsManager.CreateVehicle(position, Convert::Fix16ToOrientation(objectLine.mParams[1]), carModel);
    }
    if (car == nullptr)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot create mission car at line %d with model %d", objectLine.mLineNumber, objectLine.mParams[0]);
        return nullptr;
    }

    RemoveCarsAtPlace(car);
    car->SetRemap(NO_REMAP);
    car->mIsMissionCar = true;
    if (!objectLine.IsPermanent())
    {
        car->mObjectFlags = (car->mObjectFlags | GameObjectFlags_Mission);
    }
    objectLine.mObjectID = car->mObjectID;
    return car;
}

GameObject* MissionObjects::GetObject(const MissionObjectLine* objectLine) const
{
    return objectLine ? gGameObjectsManager.GetGameObjectByID(objectLine->mObjectID) : nullptr;
}

glm::vec3 MissionObjects::GetPosition(const MissionObjectLine& objectLine) const
{
    const GameObject* object = GetObject(&objectLine);
    return object ? object->mTransform.mPosition : objectLine.GetPosition();
}

bool MissionObjects::IsDestroyed(const MissionObjectLine& objectLine) const
{
    if (objectLine.mObjectID == GAMEOBJECT_ID_NULL)
        return false;

    GameObject* object = GetObject(&objectLine);
    if (const Vehicle* car = ToVehicle(object))
        return car->IsCriticalDamageState();

    if (const Pedestrian* pedestrian = ToPedestrian(object))
        return pedestrian->IsDead() || pedestrian->IsBurn();

    return (object == nullptr);
}

void MissionObjects::ReleaseCar(Vehicle* car)
{
    car->mIsMissionCar = false;
    car->mObjectFlags = (car->mObjectFlags & ~GameObjectFlags_Mission) | GameObjectFlags_Traffic;
}

void MissionObjects::RemoveCar(Vehicle* car)
{
    if (cxx::contains_if(car->mPassengers, [](Pedestrian* pedestrian) { return pedestrian->IsHumanPlayerCharacter(); }))
        return;

    for (Pedestrian* currPassenger: car->mPassengers)
    {
        currPassenger->MarkForDeletion();
    }
    car->MarkForDeletion();
}

void MissionObjects::RemoveTemporaryObjects()
{
    for (Vehicle* currCar: gGameObjectsManager.mVehiclesList)
    {
        if (currCar->IsMissionFlag() && !gCarnageGame.IsWithinPlayerView(currCar->mTransform.GetPosition2(), true))
        {
            RemoveCar(currCar);
        }
    }
}

void MissionObjects::RemoveCarsAtPlace(const Vehicle* car)
{
    glm::vec2 corners[4];
    car->GetChassisCorners(corners);
    const glm::vec2 minCorner = glm::min(glm::min(corners[0], corners[1]), glm::min(corners[2], corners[3]));
    const glm::vec2 maxCorner = glm::max(glm::max(corners[0], corners[1]), glm::max(corners[2], corners[3]));

    PhysicsQueryResult queryResult;
    gPhysics.QueryObjectsWithinBox(car->mTransform.mPosition, (maxCorner - minCorner) * 0.5f, queryResult, CollisionGroup_Car);
    for (int ielement = 0; ielement < queryResult.mElementsCount; ++ielement)
    {
        Vehicle* otherCar = ToVehicle(queryResult.mElements[ielement].mPhysicsObject->mGameObject);
        if (otherCar && (otherCar != car))
        {
            RemoveCar(otherCar);
        }
    }
}
