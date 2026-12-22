#pragma once

#include "CharacterController.h"
#include "Pedestrian.h"
#include "AiTrafficDriver.h"

//////////////////////////////////////////////////////////////////////////

enum ePedestrianAiMode
{
    ePedestrianAiMode_None,
    ePedestrianAiMode_Disabled,
    ePedestrianAiMode_Wandering,
    ePedestrianAiMode_Panic,
    ePedestrianAiMode_DrivingCar,
    ePedestrianAiMode_FollowTarget,
};

enum ePedestrianAiState
{
    ePedestrianAiState_Idle,
    ePedestrianAiState_RunToLocation,
    ePedestrianAiState_WalkToLocation,
};

enum PedestrianAiFlags
{
    PedestrianAiFlags_None = 0,

    PedestrianAiFlags_LemmingBehavior = BIT(0), // can suicide
    PedestrianAiFlags_FollowHumanCharacter = BIT(1),
    PedestrianAiFlags_IgnoreThreats = BIT(2),
};

decl_enum_as_flags(PedestrianAiFlags);

//////////////////////////////////////////////////////////////////////////

// defines ai character controller
class AiCharacterController final: public CharacterController
{
public:
    AiCharacterController(Pedestrian* character);

    // process controller logic
    void DebugDraw(DebugRenderer& debugRender) override;
    void OnCharacterUpdateFrame() override;

    void ChangeAiFlags(PedestrianAiFlags enableFlags, PedestrianAiFlags disableFlags);
    bool HasAiFlags(PedestrianAiFlags aiFlags) const;

    // objectives
    void FollowPedestrian(Pedestrian* pedestrian);
    void StartPanic();

    inline ePedestrianAiMode GetAiMode() const { return mAiMode; }

private:
    void UpdatePanic();
    void UpdateWandering();
    void UpdateDrivingCar();
    void UpdateFollowTarget();

    void StartWandering();
    void StartDrivingCar();
    void StartFollowTarget();

    bool TryFollowHumanCharacterNearby();
    bool IsTouchedByHumanCharacter(Pedestrian* humanCharacter) const;

    // walk/run
    bool ChooseWalkWaypoint(bool isPanic);
    bool ContinueWalkToWaypoint(float distance);

    // utility
    bool ScanForThreats();
    bool ScanForGunshots();
    bool ScanForExplosions();
    bool ScanForCarsOnPavement();
    void StartScaredPanic();

private:
    ePedestrianAiMode mAiMode = ePedestrianAiMode_None;
    ePedestrianAiState mAiState = ePedestrianAiState_Idle;

    glm::vec2 mDestinationPoint;
    float mDefaultNearDistance;
    float mWaypointBestDistance = 0.0f; // closest approach to current waypoint
    float mWaypointStuckTime = 0.0f; // time in seconds without getting closer to current waypoint
    
    PedestrianAiFlags mAiFlags = PedestrianAiFlags_None;

    PedestrianHandle mFollowPedestrian;
    float mFollowNearDistance;
    float mFollowFarDistance;

    bool mRunToTarget = false;

    AiTrafficDriver mTrafficDriver;
};