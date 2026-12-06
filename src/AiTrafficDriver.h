#pragma once

class Vehicle;

// Traffic car driver that follows road directions on map
class AiTrafficDriver final
{
public:
    // Start drive from current car position and heading
    void Start(Vehicle* car);

    // Process driver logic and move car
    // @param car: Car that driver drives
    void UpdateFrame(Vehicle* car);

private:
    enum eRoadAhead
    {
        eRoadAhead_Free,
        eRoadAhead_BlockedFar,
        eRoadAhead_BlockedNear,
    };

    // set position and heading from car body
    void SetPositionFromCar(Vehicle* car);

    // game tick steps
    void UpdateTick(Vehicle* car);
    void ChooseTurn(Vehicle* car);
    eRoadAhead CheckRoadAhead(Vehicle* car);
    bool IsBlockedAt(Vehicle* car, int distance) const;
    void UpdateSpeed(Vehicle* car, eRoadAhead roadAhead);
    void MoveCar(Vehicle* car);
    void ShiftToLaneCenter(glm::ivec2& front, const glm::ivec2& rear, int layer);
    void UpdateTurnEnd();

private:
    // lane shift side from front direction
    enum eShiftMode
    {
        eShiftMode_None,
        eShiftMode_Right,
        eShiftMode_Left,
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
    int mSpeed = 0; // pixels per tick
    int mSpeedFraction = 0;
    int mSpeedTicks = 0;
    GameTicksCounter mTicks;
};
