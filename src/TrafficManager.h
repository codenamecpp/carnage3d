#pragma once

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

    Pedestrian* GenerateTrafficPedestrian(const glm::vec3& position, cxx::angle_t heading);

    int CountTrafficPedestrians() const;
    int CountTrafficCars() const;

private:
    // traffic pedestrians generation
    void GeneratePeds();
    void GenerateTrafficPeds(int pedsCount, GameCamera& view);
    void RemoveOffscreenTraffic();
    void UpdateHareKrishnasGroup();
    void RemoveHareKrishnasGroup();
    int GetPedsToGenerateCount(GameCamera& view) const;

    // traffic cars generation
    void GenerateCars();
    void GenerateTrafficCars(int carsCount, GameCamera& view);
    // @returns car that new car can replace, or null if no free car
    Vehicle* GetFreeTrafficCar() const;
    int GetCarsToGenerateCount(GameCamera& view) const;

    // debug draw traffic lane directions of road blocks in visible map area
    void DebugDrawTrafficLanes(DebugRenderer& debugRender, GameCamera& view);

    // fill candidate positions with top map blocks around visible area that pass filter
    // @param expandSize: Max distance from visible area, in map units
    void ScanCandidatePositions(GameCamera& view, int expandSize, bool (*isCandidate)(const MapBlockInfo& mapBlock));

    // traffic objects generation
    Pedestrian* GenerateRandomTrafficCarDriver(Vehicle* vehicle);
    Pedestrian* GenerateRandomTrafficPedestrian(int posx, int posy, int posz);
    Pedestrian* GenerateHareKrishnas(int posx, int posy, int posz);
    // @returns null if place is not free
    Vehicle* GenerateRandomTrafficCar(int posx, int posy, int posz, VehicleInfo* model);

    // attempt to remove traffic pedestrian or vehicle
    bool TryRemoveTrafficPed(Pedestrian* ped);
    bool TryRemoveTrafficCar(Vehicle* car);

private:
    float mLastGenPedsTime = 0.0;
    float mLastGenCarsTime = 0.0f;
    GameTicksCounter mTicks;
    int mGenPedsSinceHareKrishnas = 0;
    std::vector<VehicleInfo*> mCarModels; // shuffled car models of city, each new traffic car takes next model
    int mNextCarModel = 0;

    SfxEmitter* mShoutEmitter = nullptr;
    int mShoutsToSkip[eShoutType_COUNT] = { 4, 3, 2 }; // calls that do nothing before next shout

    // live hare krishnas group, leader is first, each follower follows previous member
    std::vector<PedestrianHandle> mHareKrishnasGroup;
    bool mIsHareKrishnasChanting = false; // leader chants until any group member dies

    // buffers
    struct CandidatePos
    {
        int mMapX;
        int mMapY;
        int mMapLayer;
    };
    std::vector<CandidatePos> mCandidatePosArray;
};

extern TrafficManager gTrafficManager;