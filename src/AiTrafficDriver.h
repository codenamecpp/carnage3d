#pragma once

class Vehicle;
struct MapBlockInfo;

// Traffic car driver that follows road directions on map
class AiTrafficDriver final
{
public:
    // Start drive from current car position and heading
    void Start(Vehicle* car);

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

    // set position and heading from car body
    void SetPositionFromCar(Vehicle* car);

    void UpdateHorn();

    // game tick steps
    void UpdateTick(Vehicle* car);
    void ChooseTurn(Vehicle* car);
    eRoadAhead CheckRoadAhead(Vehicle* car);
    eRoadAhead CheckRoadFurtherAhead(Vehicle* car, int halfLength);
    bool IsBlockedAt(Vehicle* car, int distance) const;
    // driver that comes too fast to blocked road can honk and brake, or shout
    void ReactToBlockedRoad(Vehicle* car);
    void CheckJunctionAhead(Vehicle* car, int boxDistance);
    void UpdateSpeed(Vehicle* car, eRoadAhead roadAhead);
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
    GameTicksCounter mTicks;
    GameTicksCounter mHornTicksCounter;
    int mHornTicks = 0; // ticks until honk ends
    int mHornPattern = 0;
};
