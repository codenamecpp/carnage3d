#pragma once

#include "Pedestrian.h"
#include "Vehicle.h"
#include "Projectile.h"
#include "Decoration.h"
#include "Obstacle.h"
#include "Explosion.h"
#include "Crate.h"
#include "Powerup.h"

// define game objects manager class
class GameObjectsManager final: public cxx::noncopyable
{
public:
    // readonly
    std::vector<GameObject*> mAllObjects;
    std::vector<Pedestrian*> mPedestriansList;
    std::vector<Vehicle*> mVehiclesList;
    int mSkidMarksCount = 0;

public:
    ~GameObjectsManager();

    void EnterWorld();
    void ClearWorld();
    void UpdateFrame();
    void DebugDraw(DebugRenderer& debugRender);

    // Add new pedestrian instance to map at specific location
    // @param position: Real world position
    // @param heading: Initial rotation
    // @param pedestrianType: Pedestrian type
    // @param remap: Remap
    Pedestrian* CreatePedestrian(const glm::vec3& position, cxx::angle_t heading, ePedestrianType pedestrianType);

    // Add new car instance to map at specific location
    // @param position: Initial world position
    // @param heading: Initial rotation
    // @param desc: Car style
    // @param carModel: Car model identifier
    Vehicle* CreateVehicle(const glm::vec3& position, cxx::angle_t heading, VehicleInfo* desc);
    Vehicle* CreateVehicle(const glm::vec3& position, cxx::angle_t heading, eVehicleModel carModel);

    // Add new projectile instance to map at specific location
    Projectile* CreateProjectile(const glm::vec3& position, cxx::angle_t heading, Pedestrian* shooter);
    Projectile* CreateProjectile(const glm::vec3& position, cxx::angle_t heading, WeaponInfo* weaponInfo, Pedestrian* shooter);

    // Add new decoration instance to map at specific location
    Decoration* CreateDecoration(const glm::vec3& position, cxx::angle_t heading, GameObjectInfo* desc);
    // @param objectType: First blood, blood pool or blood smear
    // @param pedestrian: Pedestrian that lost this blood
    Decoration* CreateBlood(int objectType, const glm::vec3& position, Pedestrian* pedestrian);
    Decoration* CreateWaterSplash(const glm::vec3& position);
    Decoration* CreateBigSmoke(const glm::vec3& position);

    // Add smoke of tyres or fire, null when there is no road at position or too much smoke near it
    Decoration* CreateSmoke(const glm::vec3& position, cxx::angle_t heading);

    // Add explosion instance to map at specific location 
    Explosion* CreateExplosion(Pedestrian* causer, const glm::vec3& position);

    // Start explosion after some game ticks, nothing happens when too many explosions wait
    void AddDelayedExplosion(Pedestrian* causer, const glm::vec3& position);

    // Add new obstacle instance to map at specific location
    Obstacle* CreateObstacle(const glm::vec3& position, cxx::angle_t heading, GameObjectInfo* desc);

    // Add new crate instance to map at specific location
    Crate* CreateCrate(const glm::vec3& position, ePowerupType powerupType, int powerupAmount);

    // Add new powerup instance to map at specific location
    Powerup* CreatePowerup(const glm::vec3& position, ePowerupType powerupType, int amount);

    // Find gameobject by its unique identifier
    // @param objectID: Unique identifier
    Vehicle* GetVehicleByID(GameObjectID objectID) const;
    Obstacle* GetObstacleByID(GameObjectID objectID) const;
    Decoration* GetDecorationByID(GameObjectID objectID) const;
    Pedestrian* GetPedestrianByID(GameObjectID objectID) const;
    GameObject* GetGameObjectByID(GameObjectID objectID) const;

    // Will immediately destroy gameobject, don't call this mehod during UpdateFrame
    // @param object: Object to destroy
    void DestroyGameObject(GameObject* object);

private:
    bool CreateStartupObjects();
    void DestroyAllObjects();
    void DestroyMarkedForDeletionObjects();
    GameObjectID GenerateUniqueID();

    void UpdateObstaclesTick();

private:
    struct DelayedExplosion
    {
        PedestrianHandle mCauser;
        glm::vec3 mPosition;
        int mTicksLeft = 0;
    };

    GameObjectID mIDsCounter = 0;
    int mNextCarRemap = NO_REMAP;
    int mNextCivilianRemap = 0; // index in civilian remaps
    GameTicksCounter mObstaclesTicks;
    std::vector<DelayedExplosion> mDelayedExplosions;

    // objects pools
    cxx::object_pool<Pedestrian> mPedestriansPool;
    cxx::object_pool<Vehicle> mCarsPool;
    cxx::object_pool<Projectile> mProjectilesPool;
    cxx::object_pool<Decoration> mDecorationsPool;
    cxx::object_pool<Obstacle> mObstaclesPool;
    cxx::object_pool<Explosion> mExplosionsPool;
    cxx::object_pool<Crate> mCratesPool;
    cxx::object_pool<Powerup> mPowerupsPool;
};

extern GameObjectsManager gGameObjectsManager;