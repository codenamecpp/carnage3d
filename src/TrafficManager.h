#pragma once

#include "PedestrianInfo.h"

class DebugRenderer;
class SfxEmitter;

enum eShoutType
{
    eShoutType_Angry,
    eShoutType_FleeCar,
    eShoutType_FleePedestrian,
    eShoutType_COUNT
};

// This class generates randomly wander pedestrians and vehicles on currently visible area on map
class TrafficManager final: public cxx::noncopyable
{
    friend class GameCheatsWindow;

public:
    TrafficManager();

    // Start or stop traffic generators
    void StartupTraffic();
    void CleanupTraffic();

    void UpdateFrame();
    void DebugDraw(DebugRenderer& debugRender, GameCamera& view);

    // Play random shout. Only one shout plays at a time, and after it some calls do nothing
    void TryShout(eShoutType shoutType, const glm::vec3& position);

    Pedestrian* GenerateTrafficPedestrian(const glm::vec3& position, cxx::angle_t heading, ePedestrianType pedestrianType = ePedestrianType_Civilian);
    Pedestrian* GenerateRandomTrafficCarDriver(Vehicle* vehicle);

    int CountTrafficPedestrians() const;
    int CountTrafficCars() const;

    // attempt to remove traffic vehicle with its driver
    bool TryRemoveTrafficCar(Vehicle* car);

private:
    // traffic pedestrians generation
    void SpawnPeds();
    void SpawnPed();
    // Get random point outside view of player, pixels
    // @param side: Side of view, fix16 direction from view centre
    glm::ivec2 GetPedSpawnPoint(const HumanPlayer* humanPlayer, int side);
    // New pedestrian comes from front side of walking player, or from each side in turn
    int GetPedSpawnSide(const Pedestrian* character);
    void RemoveOffscreenTraffic();
    void UpdateHareKrishnasGroup();
    void RemoveHareKrishnasGroup();

    // traffic cars generation
    void SpawnCars();
    void SpawnCar(int playerIndex);
    int CountCarsNearView(const GameCamera& view) const;
    // @returns car that new car can replace, or null if no free car
    Vehicle* GetFreeTrafficCar() const;

    // find free road block outside view
    // @param viewSide: Side of view, fix16 direction from view centre
    // @param laneSide: Lane direction of road block, fix16
    bool FindCarSpawnPosition(const GameCamera& view, int viewSide, int laneSide, const VehicleInfo& model, glm::vec3& outPosition) const;

    // one-way road block, where car is outside all views and place is free
    bool IsCarSpawnBlock(const glm::ivec2& mapBlock, int laneSide, const VehicleInfo& model, glm::vec3& outPosition) const;

    // new traffic car must not block way of car that is not traffic
    bool IsServiceCarBehind(const glm::vec3& position, int laneSide) const;

    // Get view area on map with margin around it, pixels
    static cxx::aabbox2d_t GetViewArea(const GameCamera& view, int margin);
    static bool IsNearPlayerView(const glm::ivec2& point, int distance);

    // debug draw traffic lane directions of road blocks in visible map area
    void DebugDrawTrafficLanes(DebugRenderer& debugRender, GameCamera& view);

    // traffic objects generation
    Pedestrian* GenerateRandomTrafficPedestrian(int posx, int posy, int posz);
    Pedestrian* GenerateHareKrishnas(const glm::vec3& position, cxx::angle_t heading);
    Vehicle* CreateTrafficCar(const glm::vec3& position, cxx::angle_t heading, VehicleInfo* model);

    // attempt to remove traffic pedestrian
    bool TryRemoveTrafficPed(Pedestrian* ped);

private:
    GameTicksCounter mTicks;
    int mGenPedsSinceHareKrishnas = 0;
    bool mIsPedSpawned = false; // after a spawn, until a traffic pedestrian goes away
    int mPedSpawnPlayer = 0;
    int mPedSpawnSide = 0; // view side cycle, when player stands
    int mPedSpawnFacing = 0;
    int mPedSpawnOffset = 0; // pixels, in block
    int mCarSpawnSide[GAME_MAX_PLAYERS]; // view side cycle
    std::vector<VehicleInfo*> mCarModels; // shuffled car models of city, each try to add a traffic car takes next model
    int mNextCarModel = 0;

    SfxEmitter* mShoutEmitter = nullptr;
    int mShoutsToSkip[eShoutType_COUNT] = { 4, 3, 2 }; // calls that do nothing before next shout

    // live hare krishnas group, leader is first, each follower follows previous member
    std::vector<PedestrianHandle> mHareKrishnasGroup;
    bool mIsHareKrishnasChanting = false; // leader chants until any group member dies
};

extern TrafficManager gTrafficManager;