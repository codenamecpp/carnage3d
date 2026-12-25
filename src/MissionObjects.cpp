#include "stdafx.h"
#include "MissionObjects.h"
#include "CarnageGame.h"
#include "Decoration.h"
#include "GameMapManager.h"
#include "GameObjectHelpers.h"
#include "GameObjectsManager.h"
#include "Obstacle.h"
#include "Pedestrian.h"
#include "PhysicsManager.h"
#include "Vehicle.h"

MissionObjects::MissionObjects(MissionFile& missionFile)
    : mMissionFile(missionFile)
{
}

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
    RegisterObject(objectLine, car);
    return car;
}

GameObject* MissionObjects::CreateObject(MissionObjectLine& objectLine, int objectType, int direction)
{
    if ((objectType < 0) || (objectType >= GameObjectType_MAX))
        return nullptr;

    GameObject* object = nullptr;
    GameObjectInfo& objectInfo = gGameMap.mStyleData.mObjects[objectType];
    if (objectInfo.mClassID == eGameObjectClass_Obstacle)
    {
        object = gGameObjectsManager.CreateObstacle(objectLine.GetPosition(), Convert::Fix16ToOrientation(direction), &objectInfo);
    }
    else if (objectInfo.mClassID == eGameObjectClass_Decoration)
    {
        object = gGameObjectsManager.CreateDecoration(objectLine.GetPosition(), Convert::Fix16ToOrientation(direction), &objectInfo);
    }
    if (object == nullptr)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot create mission object at line %d with type %d", objectLine.mLineNumber, objectType);
        return nullptr;
    }
    RegisterObject(objectLine, object);
    return object;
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

Obstacle* MissionObjects::GetPhone(const MissionObjectLine* objectLine) const
{
    return (objectLine && (objectLine->mType == eMissionObjectType_Telephone)) ? gGameObjectsManager.GetObstacleByID(objectLine->mObjectID) : nullptr;
}

void MissionObjects::StopPhones()
{
    for (const MissionObjectLine& objectLine: mMissionFile.mObjectLines)
    {
        if (Obstacle* phone = GetPhone(&objectLine))
        {
            phone->SetFrame(0);
            phone->StopGameObjectSounds();
        }
    }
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
    for (GameObject* currObject: gGameObjectsManager.mAllObjects)
    {
        if (!currObject->IsMissionFlag() || gCarnageGame.IsWithinPlayerView(currObject->mTransform.GetPosition2(), true))
            continue;

        if (currObject->IsVehicleClass())
        {
            RemoveCar(static_cast<Vehicle*>(currObject));
        }
        else
        {
            currObject->MarkForDeletion();
        }
    }
}

void MissionObjects::RegisterObject(MissionObjectLine& objectLine, GameObject* object)
{
    objectLine.mObjectID = object->mObjectID;
    if (!objectLine.IsPermanent())
    {
        object->mObjectFlags = (object->mObjectFlags | GameObjectFlags_Mission);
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
