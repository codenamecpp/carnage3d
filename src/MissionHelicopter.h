#pragma once

#include "Transform.h"

class HumanPlayer;

// Helicopter goes through states in this order
enum eMissionHelicopterState
{
    eMissionHelicopterState_TurnToPlayer,
    eMissionHelicopterState_FlyToPlayer,
    eMissionHelicopterState_GoDown,
    eMissionHelicopterState_Wait,
    eMissionHelicopterState_GoUp,
    eMissionHelicopterState_FlyAway,
    eMissionHelicopterState_Finished,
};

// Helicopter that comes to player and flies away at end of level, only camera goes with it
class MissionHelicopter final: public cxx::noncopyable
{
public:
    // @param direction: Fix16 angle
    void Start(HumanPlayer* player, const glm::vec3& position, int direction, const glm::vec3& playerPosition);
    void UpdateTick();
    // @param tickFraction: Helicopter is between its last two positions
    void UpdateFrame(float tickFraction);
    bool IsFinished() const { return mHelicopter && (mState == eMissionHelicopterState_Finished); }

public:
    glm::vec3 mEndPosition {0.0f};

private:
    // @returns true when helicopter looks at its target
    bool TurnToTarget();
    const glm::vec3& GetTarget() const { return (mState < eMissionHelicopterState_GoUp) ? mPlayerPosition : mEndPosition; }

private:
    VehicleHandle mHelicopter; // null when it is not started
    HumanPlayer* mPlayer = nullptr;
    eMissionHelicopterState mState = eMissionHelicopterState_TurnToPlayer;
    glm::vec3 mPlayerPosition;
    Transform mPrevTransform;
    Transform mTransform;
    int mSpeed = 0; // pixels per tick
    int mWaitTicks = 0;
};
