#include "stdafx.h"
#include "GameObjectsManager.h"
#include "Vehicle.h"
#include "Pedestrian.h"
#include "PhysicsBody.h"
#include "GameMapManager.h"
#include "Projectile.h"
#include "RenderingManager.h"
#include "TimeManager.h"
#include "GameObjectHelpers.h"
#include "GameCheatsWindow.h"

static const int ResprayRemapsCount = 6; // some colors are used only by spray shops
static const int MaxDelayedExplosions = 25;
static const int DelayedExplosionTicks = 5;

GameObjectsManager gGameObjectsManager;

static const glm::vec3 SmokeVelocity = glm::vec3(1.0f, 1.0f, -1.0f) * Convert::PixelsPerTickToMetersPerSecond(1.0f);

GameObjectsManager::~GameObjectsManager()
{
    mPedestriansPool.cleanup();
    mCarsPool.cleanup();
    mProjectilesPool.cleanup();
    mDecorationsPool.cleanup();
    mObstaclesPool.cleanup();
    mExplosionsPool.cleanup();
    mCratesPool.cleanup();
    mPowerupsPool.cleanup();

    debug_assert(mPedestriansList.empty());
    debug_assert(mVehiclesList.empty());
    debug_assert(mAllObjects.empty());
}

void GameObjectsManager::EnterWorld()
{
    mIDsCounter = 0;
    mNextCarRemap = NO_REMAP;
    mNextCivilianRemap = 0;
    mObstaclesTicks.Reset();
    mDelayedExplosions.clear();

    if (!CreateStartupObjects())
    {
        gConsole.LogMessage(eLogMessage_Warning, "GameObjectsManager: Cannot create startup objects");
    }
}

void GameObjectsManager::ClearWorld()
{
    DestroyAllObjects();
    mDelayedExplosions.clear();
}

void GameObjectsManager::UpdateFrame()
{
    mObstaclesTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mObstaclesTicks.NextTick())
    {
        UpdateObstaclesTick();
    }

    bool hasDeadObjects = false;

    // if is safe to add new objects during loop by adding them to the end of the list

    for (size_t i = 0, NumElements = mAllObjects.size(); i < NumElements; ++i)
    {
        GameObject* currentObject = mAllObjects[i];
        if (currentObject->IsMarkedForDeletion())
        {
            hasDeadObjects = true;
            continue;
        }
        currentObject->UpdateFrame();
    }

    if (hasDeadObjects)
    {
        DestroyMarkedForDeletionObjects();
    }
}

void GameObjectsManager::DebugDraw(DebugRenderer& debugRender)
{
}

Pedestrian* GameObjectsManager::CreatePedestrian(const glm::vec3& position, cxx::angle_t heading, ePedestrianType pedestrianType)
{
    GameObjectID pedestrianID = GenerateUniqueID();

    Pedestrian* instance = mPedestriansPool.create(pedestrianID, pedestrianType);
    debug_assert(instance);
    mAllObjects.push_back(instance);
    mPedestriansList.push_back(instance);

    // init
    instance->SetTransform(position, heading);
    instance->HandleSpawn();

    // civilians take colors in turn
    const std::vector<int>& civilianRemaps = gGameMap.mStyleData.mPedestrianTypes[ePedestrianType_Civilian].mRemaps;
    if ((pedestrianType == ePedestrianType_Civilian) && !civilianRemaps.empty())
    {
        instance->SetRemap(civilianRemaps[mNextCivilianRemap]);
        mNextCivilianRemap = (mNextCivilianRemap + 1) % (int) civilianRemaps.size();
    }
    return instance;
}

Vehicle* GameObjectsManager::CreateVehicle(const glm::vec3& position, cxx::angle_t heading, VehicleInfo* carStyle)
{
    debug_assert(gGameMap.mStyleData.IsLoaded());
    debug_assert(carStyle);
    GameObjectID carID = GenerateUniqueID();

    Vehicle* instance = mCarsPool.create(carID);
    debug_assert(instance);

    mAllObjects.push_back(instance);
    mVehiclesList.push_back(instance);

    // init
    instance->mCarInfo = carStyle;
    instance->SetTransform(position, heading);
    instance->HandleSpawn();

    // cycle colors
    if ((mNextCarRemap != NO_REMAP) && (mNextCarRemap <= ResprayRemapsCount) && !gGameCheatsWindow.mEnableResprayCarColors)
    {
        mNextCarRemap = ResprayRemapsCount + 1;
    }
    instance->SetRemap(mNextCarRemap);
    mNextCarRemap = (mNextCarRemap < MAX_CAR_REMAPS) ? (mNextCarRemap + 1) : NO_REMAP;
    return instance;
}

Vehicle* GameObjectsManager::CreateVehicle(const glm::vec3& position, cxx::angle_t heading, eVehicleModel carModel)
{
    Vehicle* vehicle = nullptr;
    for (VehicleInfo& currStyle: gGameMap.mStyleData.mVehicles)
    {
        if (currStyle.mModelID == carModel)
        {
            vehicle = CreateVehicle(position, heading, &currStyle);
            break;
        }
    }
    debug_assert(vehicle);
    return vehicle;
}

Projectile* GameObjectsManager::CreateProjectile(const glm::vec3& position, cxx::angle_t heading, Pedestrian* shooter)
{
    return CreateProjectile(position, heading, nullptr, shooter);
}

Projectile* GameObjectsManager::CreateProjectile(const glm::vec3& position, cxx::angle_t heading, WeaponInfo* weaponInfo, Pedestrian* shooter)
{
    Projectile* instance = mProjectilesPool.create(weaponInfo, shooter);
    debug_assert(instance);

    mAllObjects.push_back(instance);
    // init
    instance->SetTransform(position, heading);
    instance->HandleSpawn();
    return instance;
}

Obstacle* GameObjectsManager::CreateObstacle(const glm::vec3& position, cxx::angle_t heading, GameObjectInfo* desc)
{
    Obstacle* instance = nullptr;
    debug_assert(gGameMap.mStyleData.IsLoaded());
    debug_assert(desc);
    debug_assert(desc->mClassID == eGameObjectClass_Obstacle);
    if (desc->mClassID == eGameObjectClass_Obstacle)
    {
        GameObjectID objectID = GenerateUniqueID();

        instance = mObstaclesPool.create(objectID, desc);
        debug_assert(instance);
        mAllObjects.push_back(instance);
        // init
        instance->SetTransform(position, heading);
        instance->HandleSpawn();
    }
    return instance;
}

Crate* GameObjectsManager::CreateCrate(const glm::vec3& position, ePowerupType powerupType, int powerupAmount)
{
    GameObjectID objectID = GenerateUniqueID();

    Crate* instance = mCratesPool.create(objectID, powerupType, powerupAmount);
    debug_assert(instance);
    mAllObjects.push_back(instance);
    // init
    instance->SetTransform(position, Convert::Fix16ToOrientation(0));
    instance->HandleSpawn();
    return instance;
}

Powerup* GameObjectsManager::CreatePowerup(const glm::vec3& position, ePowerupType powerupType, int amount)
{
    GameObjectID objectID = GenerateUniqueID();

    Powerup* instance = mPowerupsPool.create(objectID, powerupType, amount);
    debug_assert(instance);
    mAllObjects.push_back(instance);
    // init
    instance->SetTransform(position, Convert::Fix16ToOrientation(0));
    instance->HandleSpawn();
    return instance;
}

Explosion* GameObjectsManager::CreateExplosion(Pedestrian* causer, const glm::vec3& position)
{
    Explosion* instance = mExplosionsPool.create(causer);
    debug_assert(instance);
    mAllObjects.push_back(instance);
    // init
    static const cxx::angle_t heading;
    instance->SetTransform(position, heading);
    instance->HandleSpawn();
    return instance;
}

void GameObjectsManager::AddDelayedExplosion(Pedestrian* causer, const glm::vec3& position)
{
    if (mDelayedExplosions.size() < MaxDelayedExplosions)
    {
        mDelayedExplosions.emplace_back();

        DelayedExplosion& delayedExplosion = mDelayedExplosions.back();
        delayedExplosion.mCauser = causer;
        delayedExplosion.mPosition = position;
        delayedExplosion.mTicksLeft = DelayedExplosionTicks;
    }
}

Decoration* GameObjectsManager::CreateDecoration(const glm::vec3& position, cxx::angle_t heading, GameObjectInfo* desc)
{
    Decoration* instance = nullptr;
    debug_assert(gGameMap.mStyleData.IsLoaded());
    debug_assert(desc);
    debug_assert(desc->mClassID == eGameObjectClass_Decoration);

    GameObjectID objectID = GenerateUniqueID();

    instance = mDecorationsPool.create(objectID, desc);
    debug_assert(instance);
    mAllObjects.push_back(instance);
    // init
    instance->SetTransform(position, heading);
    instance->HandleSpawn();
    instance->SetLifeDuration(desc->mLifeDuration);
    if (instance->IsSkidMark())
    {
        ++mSkidMarksCount;
    }
    return instance;
}

Decoration* GameObjectsManager::CreateBlood(int objectType, const glm::vec3& position, Pedestrian* pedestrian)
{
    GameObjectInfo& objectInfo = gGameMap.mStyleData.mObjects[objectType];

    cxx::angle_t rotation;
    Decoration* decoration = CreateDecoration(position, rotation, &objectInfo);
    decoration->SetDrawOrder(eSpriteDrawOrder_GroundDecals);
    decoration->SetOwner(pedestrian);

    return decoration;
}

Decoration* GameObjectsManager::CreateWaterSplash(const glm::vec3& position)
{
    GameObjectInfo& objectInfo = gGameMap.mStyleData.mObjects[GameObjectType_Splash];

    cxx::angle_t rotation;
    Decoration* decoration = CreateDecoration(position, rotation, &objectInfo);

    return decoration;
}

Decoration* GameObjectsManager::CreateBigSmoke(const glm::vec3& position)
{
    GameObjectInfo& objectInfo = gGameMap.mStyleData.mObjects[GameObjectType_BigSmoke];

    cxx::angle_t rotation;
    Decoration* decoration = CreateDecoration(position, rotation, &objectInfo);
    decoration->SetMoveVelocity(SmokeVelocity);

    return decoration;
}

Decoration* GameObjectsManager::CreateSmoke(const glm::vec3& position, cxx::angle_t heading)
{
    const int MaxSmokeInArea = 3;
    const int SmokeAreaSize = 2; // blocks

    const glm::ivec3 mapBlock = Convert::MetersToMapUnits(position);
    if (gGameMap.GetBlockInfo(mapBlock.x, mapBlock.z, mapBlock.y)->mGroundType != eGroundType_Road)
        return nullptr;

    int smokeCount = 0;
    for (GameObject* gameObject: mAllObjects)
    {
        const Decoration* decoration = ToDecoration(gameObject);
        if (decoration && (decoration->GetObjectType() == GameObjectType_Smoke) && !decoration->IsMarkedForDeletion() && GameMapManager::IsSameMapCell(decoration->mTransform.mPosition, position, SmokeAreaSize))
        {
            ++smokeCount;
        }
    }
    if (smokeCount >= MaxSmokeInArea)
        return nullptr;

    Decoration* decoration = CreateDecoration(position, heading, &gGameMap.mStyleData.mObjects[GameObjectType_Smoke]);
    decoration->SetMoveVelocity(SmokeVelocity);

    return decoration;
}

Obstacle* GameObjectsManager::GetObstacleByID(GameObjectID objectID) const
{
    for (GameObject* currentObject: mAllObjects)
    {
        if (currentObject->mObjectID != objectID)
            continue;

        if (currentObject->IsMarkedForDeletion() || !currentObject->IsObstacleClass())
            return nullptr;

        return static_cast<Obstacle*>(currentObject);
    }
    return nullptr;
}

Vehicle* GameObjectsManager::GetVehicleByID(GameObjectID objectID) const
{
    for (GameObject* currentObject: mAllObjects)
    {
        if (currentObject->mObjectID != objectID)
            continue;

        if (currentObject->IsMarkedForDeletion() || !currentObject->IsVehicleClass())
            return nullptr;

        return static_cast<Vehicle*>(currentObject);
    }
    return nullptr;
}

Decoration* GameObjectsManager::GetDecorationByID(GameObjectID objectID) const
{
    for (GameObject* currentObject: mAllObjects)
    {
        if (currentObject->mObjectID != objectID)
            continue;

        if (currentObject->IsMarkedForDeletion() || !currentObject->IsDecorationClass())
            return nullptr;

        return static_cast<Decoration*>(currentObject);
    }
    return nullptr;
}

Pedestrian* GameObjectsManager::GetPedestrianByID(GameObjectID objectID) const
{
    for (GameObject* currentObject: mAllObjects)
    {
        if (currentObject->mObjectID != objectID)
            continue;

        if (currentObject->IsMarkedForDeletion() || !currentObject->IsPedestrianClass())
            return nullptr;

        return static_cast<Pedestrian*>(currentObject);
    }
    return nullptr;
}

GameObject* GameObjectsManager::GetGameObjectByID(GameObjectID objectID) const
{
    for (GameObject* currentObject: mAllObjects)
    {
        if (currentObject->mObjectID != objectID)
            continue;

        if (currentObject->IsMarkedForDeletion())
            return nullptr;

        return currentObject;
    }
    return nullptr;
}

void GameObjectsManager::DestroyGameObject(GameObject* object)
{
    if (object == nullptr)
    {
        debug_assert(false);
        return;
    }

    object->HandleDespawn();

    cxx::erase_elements(mAllObjects, object);

    switch (object->mClassID)
    {
        case eGameObjectClass_Pedestrian:
        {
            Pedestrian* pedestrian = static_cast<Pedestrian*>(object);
            mPedestriansPool.destroy(pedestrian);

            cxx::erase_elements(mPedestriansList, object);
        }
        break;

        case eGameObjectClass_Car:
        {
            Vehicle* vehicle = static_cast<Vehicle*>(object);
            mCarsPool.destroy(vehicle);

            cxx::erase_elements(mVehiclesList, object);
        }
        break;

        case eGameObjectClass_Projectile:
        {
            Projectile* projectile = static_cast<Projectile*>(object);
            mProjectilesPool.destroy(projectile);
        }
        break;

        case eGameObjectClass_Decoration:
        {
            Decoration* decoration = static_cast<Decoration*>(object);
            if (decoration->IsSkidMark())
            {
                --mSkidMarksCount;
            }
            mDecorationsPool.destroy(decoration);
        }
        break;

        case eGameObjectClass_Obstacle:
        {
            Obstacle* obstacle = static_cast<Obstacle*>(object);
            mObstaclesPool.destroy(obstacle);
        }
        break;

        case eGameObjectClass_Explosion:
        {
            Explosion* explosion = static_cast<Explosion*>(object);
            mExplosionsPool.destroy(explosion);
        }
        break;

        case eGameObjectClass_Crate:
        {
            Crate* crate = static_cast<Crate*>(object);
            mCratesPool.destroy(crate);
        }
        break;

        case eGameObjectClass_Powerup:
        {
            Powerup* powerup = static_cast<Powerup*>(object);
            mPowerupsPool.destroy(powerup);
        }
        break;

        default:
        {
            debug_assert(false);
        }
    }
}

void GameObjectsManager::DestroyAllObjects()
{
    for (GameObject* currObject: mAllObjects)
    {
        currObject->MarkForDeletion();
    }

    while (!mAllObjects.empty())
    {
        // destroy roots first
        GameObject* gameObject = get_element_if(mAllObjects, (GameObject*) nullptr, [](GameObject* currObject)
        {
            if (currObject->IsAttachedToObject())
                return false;

            return true;
        });
        debug_assert(gameObject);
        DestroyGameObject(gameObject);
    }

    debug_assert(mVehiclesList.empty());
    debug_assert(mPedestriansList.empty());
}

void GameObjectsManager::DestroyMarkedForDeletionObjects()
{
    std::vector<GameObject*> toDeleteObjectsList;
    for (GameObject* currGameObject: mAllObjects)
    {
        if (currGameObject->IsMarkedForDeletion())
        {
            toDeleteObjectsList.push_back(currGameObject);
        }
    }

    for (GameObject* currGameObject: toDeleteObjectsList)
    {
        DestroyGameObject(currGameObject);
    }
}

GameObjectID GameObjectsManager::GenerateUniqueID()
{
    GameObjectID newID = ++mIDsCounter;
    if (newID == GAMEOBJECT_ID_NULL) // overflow
    {
        debug_assert(false);
    }
    return newID;
}

void GameObjectsManager::UpdateObstaclesTick()
{
    for (Vehicle* currentCar: mVehiclesList)
    {
        if (!currentCar->IsMarkedForDeletion() && !currentCar->mPhysicsBody->CheckFlags(PhysicsBodyFlags_Disabled))
        {
            currentCar->UpdateHits();
        }
    }

    for (size_t i = 0, NumElements = mAllObjects.size(); i < NumElements; ++i)
    {
        Obstacle* obstacle = ToObstacle(mAllObjects[i]);
        if (obstacle && obstacle->IsMoving() && !obstacle->IsMarkedForDeletion())
        {
            obstacle->UpdateMovement();
        }
    }

    for (DelayedExplosion& currExplosion: mDelayedExplosions)
    {
        if (--currExplosion.mTicksLeft == 0)
        {
            CreateExplosion(currExplosion.mCauser, currExplosion.mPosition);
        }
    }
    cxx::erase_elements_if(mDelayedExplosions, [](const DelayedExplosion& currExplosion) { return currExplosion.mTicksLeft == 0; });
}

bool GameObjectsManager::CreateStartupObjects()
{
    debug_assert(gGameMap.IsLoaded());

    StyleData& styleData = gGameMap.mStyleData;
    std::vector<Vehicle*> startupCars;

    // first object in map file is drawn on top of others at same height, so it is created last
    for (auto it = gGameMap.mStartupObjects.rbegin(); it != gGameMap.mStartupObjects.rend(); ++it)
    {
        const StartupObjectPosStruct& currObject = *it;
        int mapLevel = (int) Convert::PixelsToMapUnits(currObject.mZ);
        mapLevel = INVERT_MAP_LAYER(mapLevel);
        glm::vec3 start_position 
        { 
            Convert::PixelsToMeters(currObject.mX),
            Convert::MapUnitsToMeters(mapLevel * 1.0f),
            Convert::PixelsToMeters(currObject.mY) 
        };

        cxx::angle_t start_rotation = Convert::Fix16ToOrientation(currObject.mRotation);

        // create startup cars
        if (currObject.IsCarObject())
        {
            eVehicleModel carModel;
            if (!cxx::parse_enum_int(currObject.mType, carModel))
            {
                debug_assert(false);
                continue;
            }
            if (Vehicle* startupCar = CreateVehicle(start_position, start_rotation, carModel))
            {
                startupCar->mObjectFlags = (startupCar->mObjectFlags | GameObjectFlags_Startup);
                startupCar->SetRemap(NO_REMAP); // map cars keep base colors
                startupCars.push_back(startupCar);
                continue;
            }
            debug_assert(false);
            continue;
        }

        GameObjectInfo& objectType = styleData.mObjects[currObject.mType];
        switch (objectType.mClassID)
        {
            case eGameObjectClass_Decoration: 
            {
                Decoration* startupDecoration = CreateDecoration(start_position, start_rotation, &objectType);
                if (startupDecoration)
                {
                    startupDecoration->mObjectFlags = (startupDecoration->mObjectFlags | GameObjectFlags_Startup);
                }
                debug_assert(startupDecoration);
            }
            break;

            case eGameObjectClass_Obstacle: 
            {
                // trees stand 8 pixels higher
                int heightPixels = (MAP_LAYERS_COUNT * MAP_BLOCK_TEXTURE_DIMS) - currObject.mZ;
                if ((currObject.mType >= GameObjectType_Tree1) && (currObject.mType <= GameObjectType_Tree3))
                {
                    heightPixels += 8;
                }
                glm::vec3 obstaclePosition(start_position.x, Convert::PixelsToMeters(heightPixels), start_position.z);
                Obstacle* startupObstacle = CreateObstacle(obstaclePosition, start_rotation, &objectType);
                if (startupObstacle)
                {
                    startupObstacle->mObjectFlags = (startupObstacle->mObjectFlags | GameObjectFlags_Startup);
                }
                debug_assert(startupObstacle);
            }            
            break;

            default:
                debug_assert(false);
            break;
        }
    }

    // each second standard car in map file order has alarm
    bool hasAlarm = true;
    std::reverse(startupCars.begin(), startupCars.end());
    for (size_t icar = 0; icar < startupCars.size(); ++icar)
    {
        if (startupCars[icar]->mCarInfo->mClassID != eVehicleClass_StandardCar)
            continue;

        if (hasAlarm)
        {
            startupCars[icar]->mAlarmType = (eCarAlarm) (icar % eCarAlarm_COUNT);
        }
        hasAlarm = !hasAlarm;
    }
    return true;
}