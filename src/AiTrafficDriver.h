#pragma once

class Vehicle;
struct MapBlockInfo;

// Traffic car driver that follows road directions on map
class AiTrafficDriver final
{
public:
    // Start drive from current car position and heading
    void Start(Vehicle* car);

    // Driver takes shortest way to road near map block and stops there
    // @param maxSpeed: Pixels per tick, optional
    void SetRoute(const glm::ivec3& targetBlock, int maxSpeed = 0);
    // @returns false at last block too, so driver can get next route before it stops
    bool IsOnRoute() const;
    // @returns map block, null when driver has no route
    const glm::ivec3* GetRouteTarget() const { return mHasRoute ? &mRouteTarget : nullptr; }

    // Driver chases target and does not obey traffic lights
    // @param maxSpeed: Pixels per tick, optional, driver with this limit finds route to far target and stops near slow target
    void SetHuntTarget(Pedestrian* target, int maxSpeed = 0);
    // Driver chases target or drives on route with speed limit, end of route does not end the order
    bool HasOrder() const;

    // Process driver logic and move car
    // @param car: Car that driver drives
    void UpdateFrame(Vehicle* car);

    bool IsHornOn() const;
    bool IsGivingWay() const;

private:
    enum eRoadAhead
    {
        eRoadAhead_Free,
        eRoadAhead_BlockedFar,
        eRoadAhead_BlockedNear,
    };

    struct RouteStep
    {
        glm::ivec3 mMapBlock;
        int mCompass; // road direction bit of car on this block
    };

    // set position and heading from car body
    void SetPositionFromCar(Vehicle* car);

    void UpdateHorn();

    // game tick steps
    void UpdateTick(Vehicle* car);
    void ChooseTurn(Vehicle* car);
    void FollowRoute(Vehicle* car);
    void FindRoute(Vehicle* car);
    // @returns false when there is no road near car
    bool FindRouteStart(Vehicle* car, glm::ivec3& startBlock) const;
    void SteerTo(const glm::ivec2& direction);
    void HuntTarget(Vehicle* car);
    void UpdateHuntSpeed(Vehicle* car, int targetDistance);
    int GetPursuitSpeed(int targetDistance) const;
    // police car changes to second siren near obstacle, free road does not change it back
    void UpdateSirenHorn(Vehicle* car);
    // car that players do not see jumps out of queue or changes places with car ahead
    void PassQueue(Vehicle* car, Vehicle* aheadCar);
    // @returns false when there is no free place on route
    bool JumpToFreePlace(Vehicle* car);
    // change places with other car when players see none of them
    void PassCar(Vehicle* car, Vehicle* otherCar);
    // road direction that points best to target
    RouteStep GetHuntStep(const RouteStep& prevStep, const glm::ivec2& targetBlock) const;
    eRoadAhead CheckRoadAhead(Vehicle* car);
    eRoadAhead CheckRoadFurtherAhead(Vehicle* car, int halfLength);
    GameObject* FindObstacleAhead(Vehicle* car, int distance, CollisionGroup collisionMask = CollisionGroup_Car | CollisionGroup_Pedestrian) const;
    // driver that comes too fast to blocked road can honk and brake, or shout
    void ReactToBlockedRoad(Vehicle* car);
    void CheckJunctionAhead(Vehicle* car, int boxDistance);
    // other cars stop at junction that car with siren comes to
    void StopJunctionAhead(Vehicle* car) const;
    void UpdateSpeed(Vehicle* car, eRoadAhead roadAhead);
    void SpeedUp(Vehicle* car, int acceleration, int speedLimit);
    void MoveCar(Vehicle* car);
    void UpdateBrake();
    void UpdateShiftMode();
    void ShiftToLaneCenter(Vehicle* car, glm::ivec2& front, const glm::ivec2& rear);
    void UpdateTurnEnd();

    // ground block one block to side of front direction
    const MapBlockInfo* GetSideBlock(Vehicle* car, bool isRight) const;

    // junction of last traffic light behind car on its lane
    int FindJunctionBehind(Vehicle* car) const;

    // car waits until its center is on light line and light is green
    bool CanPassTrafficLight(Vehicle* car);

    // no other car moves on lanes that car crosses at give-way line
    bool IsGiveWayFree(Vehicle* car) const;

    // no other car moves on lane that car turns into at give-way line
    bool IsRightTurnFree(Vehicle* car) const;

private:
    // lane shift side from front direction
    enum eShiftMode
    {
        eShiftMode_None,
        eShiftMode_Right,
        eShiftMode_Left,
        // back to road, mode does not end in start block
        eShiftMode_RoadRight,
        eShiftMode_RoadLeft,
    };

    enum eJunctionWait
    {
        eJunctionWait_None,
        eJunctionWait_Light,
        eJunctionWait_GiveWay,
    };

    glm::ivec2 mPosition {0, 0};
    int mHeading = 0; // 0..1023, 0 is south
    glm::ivec2 mPrevPosition {0, 0};
    int mPrevHeading = 0;
    int mLookAhead = 0; // blocks, distance of second test ahead
    int mFrontDirection = 0;
    int mSteer = 0; // turn step, 0 when car drives straight
    int mCompass = 0; // road direction bit of front direction
    int mTurnStartCompass = 0;
    int mTurnOffset = 0; // heading offset from road axis in turn, 0 before turn starts
    eShiftMode mShiftMode = eShiftMode_None;
    int mLaneShift = 0; // pixels, lane tolerance and shift step
    glm::ivec2 mStartBlock {0, 0}; // map block where driver started
    int mSpeed = 0; // pixels per tick
    int mSpeedFraction = 0;
    int mSpeedTicks = 0;
    bool mIsBraking = false; // honking driver brakes
    eJunctionWait mJunctionWait = eJunctionWait_None;
    int mLastJunction = -1; // junction of last traffic light that car tested
    bool mHasRoute = false;
    bool mIsRouteEnd = false; // car stands at target
    glm::ivec3 mRouteTarget {0, 0, 0}; // map block
    int mRouteMaxSpeed = 0; // pixels per tick, 0 when route has no own limit
    std::vector<RouteStep> mRouteSteps; // next step is last
    PedestrianHandle mHuntTarget;
    bool mIsTurning = false; // on way to route step or target
    int mHuntMaxSpeed = 0; // pixels per tick, 0 when driver does not stop near target
    int mHuntExplosionTicks = 0; // time since car that explodes reached its target
    GameTicksCounter mTicks;
    GameTicksCounter mHornTicksCounter;
    int mHornTicks = 0; // ticks until honk ends
    int mHornPattern = 0;
};
