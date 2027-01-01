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
    ePedestrianAiMode_RunToPoint,
    ePedestrianAiMode_Standing,
    ePedestrianAiMode_Attack,
    ePedestrianAiMode_Arrest,
    ePedestrianAiMode_EnteringCar,
    ePedestrianAiMode_WaitingInCar,
};

enum PedestrianAiFlags
{
    PedestrianAiFlags_None = 0,

    PedestrianAiFlags_FollowHumanCharacter = BIT(0),
    PedestrianAiFlags_IgnoreThreats = BIT(1),
};

decl_enum_as_flags(PedestrianAiFlags);

struct PedestrianAttackParams
{
    bool mIsChase; // run to target, else stand still
    int mMissedShots; // number of bad shots for each good one
    int mMissDistance; // distance between target and bad shot, pixels
};

//////////////////////////////////////////////////////////////////////////

// defines ai character controller
class AiCharacterController final: public CharacterController
{
public:
    AiCharacterController(Pedestrian* character);

    // process controller logic
    void DebugDraw(DebugRenderer& debugRender) override;
    void OnCharacterUpdateFrame() override;
    void OnCarShot(Pedestrian* shooter) override;

    void ChangeAiFlags(PedestrianAiFlags enableFlags, PedestrianAiFlags disableFlags);
    bool HasAiFlags(PedestrianAiFlags aiFlags) const;

    // objectives
    void FollowPedestrian(Pedestrian* pedestrian);
    // Character runs to point and goes around obstacles, then stands still
    // @param targetCar: Optional, character does not look for way around this car
    void RunToPoint(const glm::vec2& point, Vehicle* targetCar = nullptr);
    void SetRunPoint(const glm::vec2& point) { mWalkTarget = point; }
    void UpdateRunToPoint();
    void UpdateSlideOverCar();
    void AttackTarget(GameObject* target, const PedestrianAttackParams& attackParams);
    // Get out of car, run to target and arrest it, character with weapon shoots on its way
    void ArrestPedestrian(Pedestrian* target);
    void DelayShot();
    void StandStill();
    void EnterCar(Vehicle* car, eCarSeat carSeat);
    void WaitInCar();
    void StartDrivingCar();
    void DriveToBlock(const glm::ivec3& mapBlock, int maxSpeed = 0);
    // @param maxSpeed: See AiTrafficDriver::SetHuntTarget
    void HuntPedestrian(Pedestrian* target, int maxSpeed = 0);
    bool IsGivingWay() const;
    bool IsOnRoute() const;
    const glm::ivec3* GetRouteTarget() const; // null when driver has no route
    bool HasDriveOrder() const; // see AiTrafficDriver::HasOrder
    void StartWandering();
    // Run away from pedestrian or its car, or straight ahead
    void StartPanic(Pedestrian* dangerPedestrian = nullptr);
    // Walking character near point screams and runs away
    // @param dangerPedestrian: Optional, character runs away from this pedestrian or its car, not from point
    void ScareFromPoint(const glm::vec3& point, Pedestrian* dangerPedestrian);

    inline ePedestrianAiMode GetAiMode() const { return mAiMode; }

private:
    void UpdatePanic();
    void UpdatePanicTick();
    void UpdateWandering();
    void UpdateWanderingTick();
    void UpdateDrivingCar();
    void UpdateFollowTarget();
    // Speed in meters per second, zero when character is near target
    float GetFollowSpeed(const glm::vec2& toTarget) const;
    void UpdateFollowTick(const glm::vec2& toTarget, cxx::angle_t direction);
    // Mission pedestrian goes to point and keeps distance from corners
    void UpdateSentTick(const glm::vec2& toTarget, cxx::angle_t direction);
    void TurnToPoint(const glm::vec2& toTarget, cxx::angle_t direction);
    // Get direction across heading, to the side of target
    cxx::angle_t GetSideDirection(const glm::vec2& toTarget) const;
    void UpdateAttack();
    void UpdateAttackTick(const Pedestrian* targetPedestrian);
    void UpdateShooting(bool isCarTarget);
    void UpdateEnteringCar();
    void UpdateArrest();

    void StartPanic(Pedestrian* dangerPedestrian, const glm::vec2& dangerPoint);
    void StartFollowTarget();

    bool TryFollowHumanCharacterNearby();
    bool IsTouchedByHumanCharacter(Pedestrian* humanCharacter) const;

    // walk/run
    void GoToDirection(cxx::angle_t direction);
    void GoToNearPavement();
    // Walking character changes its speed from time to time, or stands
    void UpdateWalkSpeed();
    void KeepWalkSpeed(int walkTicks);
    void LookAround();
    // Character turns at wall, at car and when it is stuck
    // @returns true when character was stuck
    bool TurnAtObstacle();
    // Character does not move over edge of its ground while it turns, running character does not move into car
    void StopAtEdge();
    // Character goes along wall, to the side away from danger or to target
    void TurnAlongWall();
    // Human character on foot pushes character aside
    // Returns true when human character pushes this character
    bool TurnAtHumanCharacters();
    // Walking character goes around map object, it does not stop at it
    void TurnAtMapObject();
    // Character turns by 45 degrees for some time, then turns back
    void TurnAside(bool isLeftTurn);
    cxx::angle_t GetPushDirection(const Transform& humanTransform) const;
    void TurnAwayFromDanger();
    void GoToWalkTarget();
    // Character at traffic lights waits until cars stop, then goes across road
    void TryCrossRoad();
    // Character goes around corner where pavement ends, and turns away from side edges and from road half of kerb
    void TurnAtPavementEdge();
    cxx::angle_t GetDirectionAwayFromDanger();
    cxx::angle_t GetTargetDirection() const;
    int GetWalkTargetDistance() const; // pixels, larger of distances on both axes
    glm::vec2 GetPositionAhead(cxx::angle_t direction, int distance) const; // distance in pixels

    // Whether box ahead of character has no buildings, fences, closed slope sides and deep drops
    // @param distance, boxHalfSize: Box for buildings and drops, pixels
    // @param maxDrop: Blocks
    bool IsWayFree(cxx::angle_t direction, int distance, int boxHalfSize, int maxDrop) const;
    // Same for sent character, but corners of its box can be over edge
    bool IsSentWayFree(cxx::angle_t direction) const;
    // Closed slope side is same as fence
    bool IsFenceAhead(cxx::angle_t direction) const;
    bool CanTurnTo(cxx::angle_t direction) const;
    // Same as CanTurnTo, but with more free space
    bool IsWideWayFree(cxx::angle_t direction) const;
    // Mission pedestrian goes to point, player character does not
    bool IsSentToPoint() const;

    // Whether character stands on building
    bool IsOnRoof() const;
    // Map layer at character's feet, on roof it is the layer of building
    int GetNavigationLayer() const;
    // @param drop: Blocks below character
    const MapBlockInfo* GetBlockAhead(cxx::angle_t direction, int distance, int drop = 0) const;
    // Get ground type, slope that goes down is same as pavement
    eGroundType GetGroundAhead(cxx::angle_t direction, int distance) const;
    int GetSlopeType() const;
    bool IsOnRoad() const;

    // Character does not go off ledges, walking character also stays on pavement or on ground of its type
    // It steps over narrow road between pavements
    bool IsWalkGroundAhead(cxx::angle_t direction) const;
    bool IsOnKerb() const;

    // Get direction up or down slope
    static cxx::angle_t GetSlopeDirection(int slopeType, cxx::angle_t direction);
    static cxx::angle_t GetNearestAxis(cxx::angle_t direction);
    Vehicle* GetCarAhead(cxx::angle_t direction) const;
    bool TryJumpOverCar(Vehicle* carObject);
    // Character goes along car or across its end, always around the same side
    void TurnAlongCar(Vehicle* carObject);
    // Character near car turns at its corners until way to target is free, returns false when it can turn to target
    bool TryGoAroundCar(cxx::angle_t targetDirection, int targetDistance);
    bool IsCarInBox(const glm::vec2& boxCenter, int halfSizeX, int halfSizeY) const; // sizes in pixels
    // 0 when character is behind car, 90 at its right side
    float GetCarSideAngle(Vehicle* carObject) const; // degrees

    bool CanBeScared() const;

    // utility, character that finds threat starts to panic
    bool ScanForThreats();
    bool ScanForCarsOnPavement();
    void StartScaredPanic(Pedestrian* dangerPedestrian, const glm::vec2& dangerPoint);

private:
    ePedestrianAiMode mAiMode = ePedestrianAiMode_None;

    glm::vec2 mDestinationPoint { 0.0f, 0.0f };

    PedestrianAiFlags mAiFlags = PedestrianAiFlags_None;

    PedestrianHandle mFollowPedestrian;
    bool mIsFollowBlocked = false; // character goes around obstacle
    int mKeepDirectionTicks = 0; // sent character goes straight

    GameObjectHandle mAttackTarget;
    PedestrianAttackParams mAttackParams = {};
    int mShootDelayTicks = 0;
    int mBurstShots = 0;
    float mLastShotTime = 0.0f;

    VehicleHandle mEnterCar; // optional
    eCarSeat mEnterCarSeat = eCarSeat_Driver;

    bool mRunToTarget = false;

    PedestrianHandle mDangerPedestrian; // optional
    glm::vec2 mDangerPoint;
    glm::vec2 mLastPosition; // on previous tick
    GameTicksCounter mMoveTicks;
    int mTurnTicks = 0;
    int mStuckTicks = 0;
    int mCarSide = 0; // 1 or -1 while character goes around car
    int mCarCornerTicks = 0; // until character looks for corner of car
    int mCarCorners = 0; // since character touched car
    bool mIsRandomTurnLeft = false;
    float mEdgeTurnAngle = 0.0f; // degrees, not 0 while character turns away from side edge or human character
    glm::vec2 mWalkTarget; // optional
    VehicleHandle mTargetCar; // optional
    bool mHasWalkTarget = false;
    bool mIsWaitingAtRoad = false;
    bool mIsCrossingRoad = false;
    cxx::angle_t mCrossDirection;
    int mWalkTicks = 0; // until character chooses its speed again
    int mWalkSpeed = 0; // pixels per tick, 0 when character stands
    int mNextWalkSpeed = 0; // pixels per tick, when mWalkTicks end

    AiTrafficDriver mTrafficDriver;
};