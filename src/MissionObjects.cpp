#include "stdafx.h"
#include "MissionObjects.h"
#include "AiCharacterController.h"
#include "AiManager.h"
#include "CarnageGame.h"
#include "Decoration.h"
#include "GameMapHelpers.h"
#include "GameMapManager.h"
#include "GameObjectHelpers.h"
#include "GameObjectsManager.h"
#include "HumanPlayer.h"
#include "Obstacle.h"
#include "Pedestrian.h"
#include "PhysicsManager.h"
#include "TrafficManager.h"
#include "Vehicle.h"

static const int BikerRemapID = 33;
static const int BikersHuntDelayTicks = 30;
static const int WallFireDistance = 8; // pixels
static const int WallRubbleDistance = 4; // pixels
static const glm::ivec3 EscapeBlock (0, 0, MAP_LAYERS_COUNT); // corner of map

struct MissionAttackTask
{
    eMissionPedTask mTask;
    ePedestrianTeam mTeam;
    PedestrianAttackParams mParams;
};

static const MissionAttackTask AttackTasks[] =
{
    { eMissionPedTask_Shoot, ePedestrianTeam_Enemies, { false, 10, 16 } },
    { eMissionPedTask_Chase, ePedestrianTeam_Enemies, { true, 10, 16 } },
    { eMissionPedTask_ShootCar, ePedestrianTeam_Enemies, { false, 0, 0 } },
    { eMissionPedTask_ChaseCar, ePedestrianTeam_Enemies, { true, 0, 0 } },
    { eMissionPedTask_EnemyShootBad, ePedestrianTeam_Enemies, { false, 10, 16 } },
    { eMissionPedTask_EnemyShootGood, ePedestrianTeam_Enemies, { false, 5, 8 } },
    { eMissionPedTask_EnemyShootExact, ePedestrianTeam_Enemies, { false, 0, 0 } },
    { eMissionPedTask_EnemyChaseBad, ePedestrianTeam_Enemies, { true, 10, 16 } },
    { eMissionPedTask_EnemyChaseGood, ePedestrianTeam_Enemies, { true, 5, 8 } },
    { eMissionPedTask_EnemyChaseExact, ePedestrianTeam_Enemies, { true, 0, 0 } },
    { eMissionPedTask_FriendShootBad, ePedestrianTeam_Friends, { false, 10, 16 } },
    { eMissionPedTask_FriendShootGood, ePedestrianTeam_Friends, { false, 5, 8 } },
    { eMissionPedTask_FriendShootExact, ePedestrianTeam_Friends, { false, 0, 0 } },
    { eMissionPedTask_FriendChaseBad, ePedestrianTeam_Friends, { true, 10, 16 } },
    { eMissionPedTask_FriendChaseGood, ePedestrianTeam_Friends, { true, 5, 8 } },
    { eMissionPedTask_FriendChaseExact, ePedestrianTeam_Friends, { true, 0, 0 } },
};

static const MissionAttackTask* FindAttackTask(int task)
{
    for (const MissionAttackTask& currTask: AttackTasks)
    {
        if (currTask.mTask == task)
            return &currTask;
    }
    return nullptr;
}

MissionObjects::MissionObjects(MissionFile& missionFile)
    : mMissionFile(missionFile)
{
}

void MissionObjects::Clear()
{
    mBikerBikes.clear();
    mBikersHuntTicks = 0;
}

Vehicle* MissionObjects::CreateCar(MissionObjectLine& objectLine, int modelID)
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
    if (cxx::parse_enum_int(modelID, carModel))
    {
        car = gGameObjectsManager.CreateVehicle(position, Convert::Fix16ToOrientation(objectLine.mParams[1]), carModel);
    }
    if (car == nullptr)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot create mission car at line %d with model %d", objectLine.mLineNumber, modelID);
        return nullptr;
    }

    RemoveCarsAtPlace(car);
    car->SetRemap(NO_REMAP);
    car->mIsMissionCar = true;
    RegisterObject(objectLine, car);
    return car;
}

Vehicle* MissionObjects::CreateBiker(MissionObjectLine& objectLine, int modelID)
{
    Vehicle* bike = CreateCar(objectLine, modelID);
    if (bike)
    {
        CreateDriver(bike);
        bike->GetCarDriver()->SetRemap(GetPedestrianRemap(BikerRemapID));
        mBikerBikes.push_back(bike);
    }
    return bike;
}

Vehicle* MissionObjects::CreateModelCar(MissionObjectLine& objectLine)
{
    const MapBlockInfo* blockInfo = gGameMap.GetBlockAtPosition(objectLine.GetPosition());
    if ((blockInfo->mGroundType != eGroundType_Road) || (blockInfo->GetDirectionsCount() != 1))
        return nullptr;

    Vehicle* car = CreateCar(objectLine, eVehicle_ModelCar);
    if (car)
    {
        car->SetOrientation(GameMapHelpers::GetRoadHeading(blockInfo));
        CreateDriver(car);
    }
    return car;
}

void MissionObjects::CreateDriver(Vehicle* car)
{
    if (car->GetCarDriver())
        return;

    Pedestrian* driver = gTrafficManager.GenerateRandomTrafficCarDriver(car);
    driver->mObjectFlags = (driver->mObjectFlags & ~GameObjectFlags_Traffic) | GameObjectFlags_Mission;
    AiManager::GetAiController(driver)->WaitInCar();
}

void MissionObjects::StartDriving(Vehicle* car)
{
    CreateDriver(car);
    if (AiCharacterController* controller = AiManager::GetAiController(car->GetCarDriver()))
    {
        controller->StartDrivingCar();
    }
}

GameObject* MissionObjects::CreateObject(MissionObjectLine& objectLine, const glm::vec3& position, int objectType, int direction)
{
    if ((objectType < 0) || (objectType >= GameObjectType_MAX))
        return nullptr;

    GameObject* object = nullptr;
    GameObjectInfo& objectInfo = gGameMap.mStyleData.mObjects[objectType];
    if (objectInfo.mClassID == eGameObjectClass_Obstacle)
    {
        object = gGameObjectsManager.CreateObstacle(position, Convert::Fix16ToOrientation(direction), &objectInfo);
    }
    else if (objectInfo.mClassID == eGameObjectClass_Decoration)
    {
        object = gGameObjectsManager.CreateDecoration(position, Convert::Fix16ToOrientation(direction), &objectInfo);
    }
    if (object == nullptr)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot create mission object at line %d with type %d", objectLine.mLineNumber, objectType);
        return nullptr;
    }
    RegisterObject(objectLine, object);
    return object;
}

void MissionObjects::ExplodeWall(Pedestrian* causer, const glm::ivec3& mapBlock, eBlockFace wall, bool hasFire, bool hasRubble)
{
    static const glm::vec2 WallDirections[] = { {-1.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, -1.0f}, {0.0f, 1.0f} };

    const glm::vec2 direction = WallDirections[wall];
    const glm::vec3 blockPosition = Convert::MapBlockToMeters(mapBlock);
    const glm::vec2 wallCenter = glm::vec2(blockPosition.x, blockPosition.z) + direction * (METERS_PER_MAP_UNIT * 0.5f);
    const float roofHeight = blockPosition.y + METERS_PER_MAP_UNIT;

    auto create_object = [&](int objectType, int distance, float height, cxx::angle_t heading = cxx::angle_t())
    {
        const glm::vec2 position = wallCenter + direction * Convert::PixelsToMeters(distance);
        gGameObjectsManager.CreateDecoration(glm::vec3(position.x, height, position.y), heading, &gGameMap.mStyleData.mObjects[objectType]);
    };

    gGameObjectsManager.CreateExplosion(causer, glm::vec3(wallCenter.x, roofHeight, wallCenter.y));
    if (hasFire)
    {
        create_object(GameObjectType_Fire1, WallFireDistance, roofHeight + Convert::PixelsToMeters(1), cxx::angle_t::from_radians(::atan2f(direction.y, direction.x)));
    }
    if (hasRubble)
    {
        const float rubbleHeight = blockPosition.y + METERS_PER_MAP_UNIT * 0.5f;
        create_object(GameObjectType_RubbleBigBrick, WallRubbleDistance, rubbleHeight);
        create_object(GameObjectType_RubbleStone, WallRubbleDistance, rubbleHeight);
        create_object(GameObjectType_RubbleSmallBrick, WallRubbleDistance, rubbleHeight);
        create_object(GameObjectType_LFire, WallRubbleDistance, rubbleHeight);
    }
}

Pedestrian* MissionObjects::CreatePedestrian(MissionObjectLine& objectLine, int remapID)
{
    glm::vec3 position = objectLine.GetPosition();
    position.y = gGameMap.GetHeightAtPosition(position);

    Pedestrian* pedestrian = gGameObjectsManager.CreatePedestrian(position, Convert::Fix16ToOrientation(objectLine.mParams[1]), ePedestrianType_Civilian);
    pedestrian->SetRemap(GetPedestrianRemap(remapID));
    RegisterObject(objectLine, pedestrian);

    AiCharacterController* controller = gAiManager.CreateAiController(pedestrian);
    controller->ChangeAiFlags(PedestrianAiFlags_IgnoreThreats, PedestrianAiFlags_None);
    return pedestrian;
}

void MissionObjects::SetPedestrianTask(Pedestrian* pedestrian, int task, const MissionObjectLine* targetLine)
{
    AiCharacterController* controller = AiManager::GetAiController(pedestrian);
    if ((controller == nullptr) || pedestrian->IsDead())
        return;

    pedestrian->mKillScoreEvent = eScoreEvent_KillPedestrian;
    if (task == eMissionPedTask_StandEnemy)
    {
        pedestrian->mKillScoreEvent = eScoreEvent_KillMissionEnemy;
    }
    else if (task == eMissionPedTask_ShootCar)
    {
        pedestrian->mKillScoreEvent = eScoreEvent_KillMissionCarShooter;
    }

    GameObject* target = GetObject(targetLine);
    if (const MissionAttackTask* attackTask = FindAttackTask(task))
    {
        pedestrian->mTeam = attackTask->mTeam;
        if (task != eMissionPedTask_ChaseCar) // it keeps its weapon
        {
            SetPedestrianWeapon(pedestrian, 1);
        }
        controller->AttackTarget(target, attackTask->mParams);
        return;
    }

    pedestrian->mTeam = (task == eMissionPedTask_StandEnemy) ? ePedestrianTeam_Enemies : ePedestrianTeam_None;
    switch (task)
    {
        case eMissionPedTask_Stand:
        case eMissionPedTask_StandEnemy:
        case eMissionPedTask_Stand2:
            controller->StandStill();
        break;

        case eMissionPedTask_Follow:
        case eMissionPedTask_Follow2:
            controller->FollowPedestrian(ToPedestrian(target));
        break;

        case eMissionPedTask_RunAway:
            controller->StartPanic();
        break;

        case eMissionPedTask_EnterCar:
            SendPedestrianToCar(pedestrian, ToVehicle(target), eCarSeat_Driver);
        break;

        default:
            controller->StartWandering();
        break;
    }
}

void MissionObjects::SendPedestrianToCar(const Pedestrian* pedestrian, Vehicle* car, eCarSeat carSeat)
{
    AiCharacterController* controller = AiManager::GetAiController(pedestrian);
    if (controller && !pedestrian->IsDead() && car && car->IsSeatPresent(carSeat))
    {
        controller->EnterCar(car, carSeat);
    }
}

void MissionObjects::SetObject(MissionObjectLine& objectLine, GameObject* object)
{
    const Pedestrian* pedestrian = ToPedestrian(object);
    if (pedestrian && pedestrian->IsHumanPlayerCharacter())
    {
        objectLine.mObjectID = object->mObjectID;
        return;
    }

    object->mObjectFlags = (object->mObjectFlags & ~GameObjectFlags_Traffic);
    RegisterObject(objectLine, object);
    if (AiCharacterController* controller = AiManager::GetAiController(pedestrian))
    {
        controller->ChangeAiFlags(PedestrianAiFlags_IgnoreThreats, PedestrianAiFlags_None);
    }
}

void MissionObjects::SendPedestrian(const Pedestrian* pedestrian, const MissionObjectLine& placeLine)
{
    AiCharacterController* controller = AiManager::GetAiController(pedestrian);
    if (controller && !pedestrian->IsDead())
    {
        const glm::vec3 position = GetPosition(placeLine);
        const glm::vec2 place (position.x, position.z);
        controller->mCharacter->SetOrientation(place - pedestrian->mTransform.GetPosition2());
        controller->RunToPoint(place);
    }
}

void MissionObjects::SendCar(Vehicle* car, const glm::ivec3& mapBlock, int maxSpeed)
{
    CreateDriver(car);
    if (AiCharacterController* controller = AiManager::GetAiController(car->GetCarDriver()))
    {
        controller->DriveToBlock(mapBlock, maxSpeed);
    }
}

void MissionObjects::HuntPedestrian(Vehicle* car, Pedestrian* target)
{
    CreateDriver(car);
    if (AiCharacterController* controller = AiManager::GetAiController(car->GetCarDriver()))
    {
        controller->HuntPedestrian(target);
    }
}

void MissionObjects::UpdateBikers()
{
    for (HumanPlayer* currPlayer: gCarnageGame.mHumanPlayers)
    {
        Pedestrian* thief = currPlayer ? currPlayer->mCharacter : nullptr;
        if (!thief || !thief->IsCarDriver() || (thief->mCurrentCar->mCarInfo->mModelID != eVehicle_Bike) || !cxx::contains(mBikerBikes, thief->mCurrentCar))
            continue;

        ++mBikersHuntTicks;
        if (mBikersHuntTicks != BikersHuntDelayTicks + 1) // hunt starts only one time
            continue;

        for (Vehicle* bike: mBikerBikes)
        {
            if (bike && bike->GetCarDriver() && (bike->GetCarDriver() != thief))
            {
                HuntPedestrian(bike, thief);
            }
        }
    }
}

void MissionObjects::UpdateEscorts()
{
    auto getAttackingPlayer = [](const Vehicle* car) -> Pedestrian*
    {
        Pedestrian* attacker = car->mDestroyedBy;
        if (attacker == nullptr)
        {
            attacker = car->mShooter;
        }
        return (attacker && attacker->IsHumanPlayerCharacter()) ? attacker : nullptr;
    };
    auto react = [this](Vehicle* car, Pedestrian* huntTarget)
    {
        const Pedestrian* driver = car->GetCarDriver();
        if (!driver || driver->IsDead())
            return;

        if (huntTarget)
        {
            HuntPedestrian(car, huntTarget);
        }
        else
        {
            SendCar(car, EscapeBlock, car->mCarInfo->mMaxSpeed);
        }
    };

    for (Vehicle* car: gGameObjectsManager.mVehiclesList)
    {
        Vehicle* leader = car->mEscortLeader;
        if (leader == nullptr)
            continue;

        Pedestrian* attacker = getAttackingPlayer(car);
        if (attacker == nullptr)
        {
            attacker = getAttackingPlayer(leader);
        }
        if (attacker == nullptr)
            continue;

        leader->mShooter = attacker; // other cars of this leader react too
        react(leader, nullptr);
        react(car, car->mIsEscortGuard ? attacker : nullptr);
        car->mEscortLeader.reset();
    }
}

void MissionObjects::CreateHunter(MissionObjectLine& objectLine, Pedestrian* target)
{
    if (Vehicle* car = CreateModelCar(objectLine))
    {
        car->mExplodesAtTarget = true;
        HuntPedestrian(car, target);
    }
}

void MissionObjects::SetPedestrianWeapon(Pedestrian* pedestrian, int weaponID)
{
    static const eWeaponID Weapons[] = { eWeapon_Fists, eWeapon_Pistol, eWeapon_Machinegun, eWeapon_RocketLauncher, eWeapon_Flamethrower };
    if ((weaponID < 0) || (weaponID >= CountOf(Weapons)))
        return;

    pedestrian->GetWeapon(Weapons[weaponID]).SetUnlimited();
    pedestrian->ChangeWeapon(Weapons[weaponID]);
}

bool MissionObjects::IsPedestrianTaskSupported(int task)
{
    switch (task)
    {
        case eMissionPedTask_Stand:
        case eMissionPedTask_EnterCar:
        case eMissionPedTask_Walk:
        case eMissionPedTask_Follow:
        case eMissionPedTask_Walk2:
        case eMissionPedTask_RunAway:
        case eMissionPedTask_StandEnemy:
        case eMissionPedTask_WalkSlow:
        case eMissionPedTask_Follow2:
        case eMissionPedTask_Stand2:
            return true;
        default:
            return (FindAttackTask(task) != nullptr);
    }
}

int MissionObjects::GetPedestrianRemap(int remapID)
{
    switch (remapID)
    {
        case 3: return 2;
        case 4: return 1;
        case 5: return 3;
        case 14: return 4;
        case 33: return 64;
        case 39: return 5;
        case 40: return 6;
        case 41: return 7;
        default: break;
    }
    if ((remapID >= 131) && (remapID <= 140))
        return remapID - 123;

    return ((remapID >= 142) && (remapID <= 187)) ? (remapID - 124) : NO_REMAP;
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

glm::ivec3 MissionObjects::GetMapBlock(const MissionObjectLine& objectLine) const
{
    const glm::vec3 position = GetPosition(objectLine);
    return glm::ivec3(Convert::MetersToMapUnits(glm::vec2(position.x, position.z)), GameMapManager::GetLayerAtPosition(position));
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
        if (!currObject->IsMissionFlag())
            continue;

        if (gCarnageGame.IsWithinPlayerView(currObject->mTransform.GetPosition2(), true))
        {
            if (currObject->IsPedestrianClass())
            {
                ReleasePedestrian(static_cast<Pedestrian*>(currObject));
            }
            continue;
        }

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

void MissionObjects::ReleasePedestrian(Pedestrian* pedestrian)
{
    pedestrian->mObjectFlags = (pedestrian->mObjectFlags & ~GameObjectFlags_Mission) | GameObjectFlags_Traffic;
    pedestrian->mTeam = ePedestrianTeam_None;
    pedestrian->mKillScoreEvent = eScoreEvent_KillPedestrian;

    AiCharacterController* controller = AiManager::GetAiController(pedestrian);
    if (controller && !pedestrian->IsDead() && !pedestrian->mCurrentCar)
    {
        controller->ChangeAiFlags(PedestrianAiFlags_None, PedestrianAiFlags_IgnoreThreats);
        controller->StartWandering();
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
