#include "stdafx.h"
#include "AiCharacterController.h"
#include "Pedestrian.h"
#include "PhysicsBody.h"
#include "CarnageGame.h"
#include "DebugRenderer.h"
#include "BroadcastEventsManager.h"
#include "PhysicsManager.h"
#include "Vehicle.h"
#include "GameObjectHelpers.h"
#include "TimeManager.h"

//////////////////////////////////////////////////////////////////////////

// todo: temporary implementation

//////////////////////////////////////////////////////////////////////////

static const int PanicTurnTicks = 4; // character turns away from danger once in this many ticks
static const int PanicTargetDistance = 63; // pixels
static const int FreeWayDistance = 16; // pixels, character turns to direction when this way is free
static const int FreeWayBoxHalfSize = 8; // pixels
static const int RailwayDistance = 6; // pixels
static const int BlockedDistance = 4; // pixels
static const int BlockedBoxHalfSize = 4; // pixels
static const int FenceBoxHalfSize = 6; // pixels
static const int SlopeSideBoxHalfSize = 8; // pixels
static const int BlockedMaxDrop = 2; // blocks
static const float BlockedTurnAngle = 135.0f; // degrees
static const int CarBoxDistance = 8; // pixels
static const int CarBoxHalfSize = 6; // pixels
static const float CarTurnAngle = -22.5f; // degrees
static const int MaxStuckTicks = 8;
static const float StuckTurnAngle = -112.5f; // degrees
static const int BlockedFollowTurnTicks = 5; // blocked character tries to turn to its target once in this many ticks

//////////////////////////////////////////////////////////////////////////

enum eMapDirection
{
    eMapDirection_N,
    eMapDirection_E,
    eMapDirection_S,
    eMapDirection_W
};

inline eMapDirection GetMapDirectionFromHeading(float angleDegrees)
{
    static const std::pair<float, eMapDirection> Directions[] =
    {
        {360.0f, eMapDirection_E},
        {  0.0f, eMapDirection_E},
        { 90.0f, eMapDirection_S},
        {180.0f, eMapDirection_W},
        {270.0f, eMapDirection_N},
    };

    angleDegrees = cxx::wrap_angle_360(angleDegrees);

    for (const auto& curr: Directions)
    {
        if (fabs(curr.first - angleDegrees) <= 45.0f)
            return curr.second;
    }
    debug_assert(false);
    return eMapDirection_E;
}

inline eMapDirection GetMapDirectionCW(eMapDirection dir)
{
    switch (dir)
    {
        case eMapDirection_N: return eMapDirection_E;
        case eMapDirection_E: return eMapDirection_S;
        case eMapDirection_S: return eMapDirection_W;
        case eMapDirection_W: return eMapDirection_N;
    }
    debug_assert(false);
    return eMapDirection_E;
}

inline eMapDirection GetMapDirectionCCW(eMapDirection dir)
{
    switch (dir)
    {
        case eMapDirection_N: return eMapDirection_W;
        case eMapDirection_E: return eMapDirection_N;
        case eMapDirection_S: return eMapDirection_E;
        case eMapDirection_W: return eMapDirection_S;
    }
    debug_assert(false);
    return eMapDirection_E;
}

inline eMapDirection GetMapDirectionOpposite(eMapDirection dir)
{
    switch (dir)
    {
        case eMapDirection_N: return eMapDirection_S;
        case eMapDirection_E: return eMapDirection_W;
        case eMapDirection_S: return eMapDirection_N;
        case eMapDirection_W: return eMapDirection_E;
    }
    debug_assert(false);
    return eMapDirection_E;
}

// Get straight point vector for direction
inline const glm::ivec3& GetVectorFromMapDirection(eMapDirection direction)
{
    static const glm::ivec3 Vecs[] =
    {
        { 0, 0, -1}, // n
        { 1, 0,  0}, // e
        { 0, 0,  1}, // s
        {-1, 0,  0}, // w
    };
    return Vecs[direction];
}

//////////////////////////////////////////////////////////////////////////

AiCharacterController::AiCharacterController(Pedestrian* character)
    : CharacterController(character, eCharacterControllerType_Ai)
{
    mFollowNearDistance = gGameParams.mPedestrianBoundsSphereRadius * 2.0f;
    mFollowFarDistance = Convert::MapUnitsToMeters(0.5f);
    mDefaultNearDistance = gGameParams.mPedestrianBoundsSphereRadius;
}

void AiCharacterController::DebugDraw(DebugRenderer& debugRender)
{
    if (mAiMode == ePedestrianAiMode_None || mAiMode == ePedestrianAiMode_Disabled)
        return;

    glm::vec3 currpos = mCharacter->mTransform.mPosition;
    glm::vec3 destpos (mDestinationPoint.x, currpos.y, mDestinationPoint.y);

    debugRender.DrawLine(currpos, destpos, Color32_Red, false);
}

bool AiCharacterController::ScanForThreats()
{
    if (!CanBeScared())
        return false;

    if (mCharacter->HasFear_Explosions() && ScanForExplosions())
        return true;

    if (mCharacter->HasFear_CarsOnPavement() && ScanForCarsOnPavement())
        return true;

    return false;
}

bool AiCharacterController::ScanForExplosions()
{
    float reactionDistance2 = glm::pow(gGameParams.mAiReactOnExplosionsDistance, 2.0f);

    BroadcastEvent eventData;
    glm::vec2 position2 = mCharacter->mTransform.GetPosition2();
    if (gBroadcastEvents.PeekClosestEvent(eBroadcastEvent_Explosion, position2, eventData))
    {
        if (glm::distance2(eventData.mPosition, position2) > reactionDistance2) // too far away
            return false;

        StartScaredPanic(nullptr, eventData.mPosition);
        return true;
    }
    return false;
}

bool AiCharacterController::ScanForCarsOnPavement()
{
    // car points move ahead by speed, so search wider than scare box
    const glm::vec2 queryExtents (gGameParams.mAiScareDistance * 2);

    PhysicsQueryResult queryResult;
    gPhysics.QueryObjectsWithinBox(mCharacter->mTransform.GetPosition2(), queryExtents, queryResult, CollisionGroup_Car);
    for (int icurr = 0; icurr < queryResult.mElementsCount; ++icurr)
    {
        Vehicle* carObject = ToVehicle(queryResult.mElements[icurr].mPhysicsObject->mGameObject);
        if (carObject && carObject->IsScaringPedestrianAt(mCharacter->mTransform.mPosition))
        {
            StartScaredPanic(carObject->GetCarDriver(), carObject->mTransform.GetPosition2());
            return true;
        }
    }
    return false;
}

void AiCharacterController::OnCharacterUpdateFrame()
{
    // choose current activity
    if (mAiMode == ePedestrianAiMode_None)
    {
        if (IsControllerActive())
        {
            StartWandering();
            return;
        }

        mAiMode = ePedestrianAiMode_Disabled;
        return;
    }

    debug_assert(mCharacter);

    if (mCharacter->IsDead())
    {
        mAiMode = ePedestrianAiMode_Disabled;
        return;
    }

    if (mAiMode == ePedestrianAiMode_DrivingCar)
    {
        UpdateDrivingCar();
        return;
    }

    if (mCharacter->IsCarDriver())
    {
        StartDrivingCar();
        return;
    }

    if (!mCharacter->IsIdle())
        return;

    // can start following human character in any mode
    if (HasAiFlags(PedestrianAiFlags_FollowHumanCharacter) && TryFollowHumanCharacterNearby())
        return;

    if (mAiMode == ePedestrianAiMode_Panic)
    {
        UpdatePanic();
        return;
    }
    else if (mCharacter->IsBurn())
    {
        StartPanic();
        return;
    }

    if (mAiMode == ePedestrianAiMode_Wandering)
    {
        UpdateWandering();
        return;
    }

    if (mAiMode == ePedestrianAiMode_FollowTarget)
    {
        UpdateFollowTarget();
        return;
    }
}

void AiCharacterController::UpdatePanic()
{
    // danger is over when its car or pedestrian is removed from map
    if ((mCharacter->mOffscreenTicks >= gGameParams.mTrafficPedsPanicOffscreenTicks) || mDangerPedestrian.is_expired())
    {
        StartWandering();
        return;
    }

    mMoveTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mMoveTicks.NextTick())
    {
        UpdatePanicTick();
    }
}

void AiCharacterController::UpdatePanicTick()
{
    if (++mTurnTicks == PanicTurnTicks)
    {
        mTurnTicks = 0;
        TurnAwayFromDanger();
    }

    if (TurnAtObstacle())
    {
        mTurnTicks = 0;
    }
}

bool AiCharacterController::TurnAtObstacle()
{
    const cxx::angle_t direction = mCtlState.mDesiredRotationAngle;
    if (!IsWayFree(direction, BlockedDistance, BlockedBoxHalfSize, BlockedMaxDrop))
    {
        GoToDirection(direction + cxx::angle_t::from_degrees(BlockedTurnAngle));
    }
    else if (GetCarAhead(direction))
    {
        GoToDirection(direction + cxx::angle_t::from_degrees(CarTurnAngle));
    }

    const glm::vec2 position = mCharacter->mTransform.GetPosition2();
    const bool isMoving = glm::distance(position, mLastPosition) >= Convert::PixelsToMeters(1);
    mStuckTicks = isMoving ? 0 : (mStuckTicks + 1);
    mLastPosition = position;
    if (mStuckTicks <= MaxStuckTicks)
        return false;

    mStuckTicks = 0;
    GoToDirection(mCtlState.mDesiredRotationAngle + cxx::angle_t::from_degrees(StuckTurnAngle));
    return true;
}

void AiCharacterController::UpdateWandering()
{
    if (ScanForThreats())
        return;

    if (ContinueWalkToWaypoint(mDefaultNearDistance))
        return;

    if (!ChooseWalkWaypoint() || !ContinueWalkToWaypoint(mDefaultNearDistance))
    {
        StartPanic();
    }
}

void AiCharacterController::ScareFromPoint(const glm::vec3& point, Pedestrian* dangerPedestrian)
{
    if ((dangerPedestrian == mCharacter) || !mCharacter->IsIdle() || !mCharacter->HasFear_GunShots() || !CanBeScared())
        return;

    const glm::vec3 distance = glm::abs(mCharacter->mTransform.mPosition - point);
    if ((distance.y <= Convert::MapUnitsToMeters(0.5f)) && (std::max(distance.x, distance.z) < gGameParams.mAiScareDistance))
    {
        StartScaredPanic(dangerPedestrian, glm::vec2(point.x, point.z));
    }
}

bool AiCharacterController::CanBeScared() const
{
    if (HasAiFlags(PedestrianAiFlags_IgnoreThreats) || mCharacter->IsRunning())
        return false;

    return (mAiMode == ePedestrianAiMode_Wandering) || (mAiMode == ePedestrianAiMode_FollowTarget);
}

void AiCharacterController::StartPanic(Pedestrian* dangerPedestrian)
{
    StartPanic(dangerPedestrian, mCharacter->mTransform.GetPosition2());
}

void AiCharacterController::StartPanic(Pedestrian* dangerPedestrian, const glm::vec2& dangerPoint)
{
    mAiMode = ePedestrianAiMode_Panic;
    mFollowPedestrian.reset();

    mDangerPedestrian.reset();
    mDangerPedestrian = dangerPedestrian;
    mDangerPoint = dangerPoint;
    mLastPosition = mCharacter->mTransform.GetPosition2();
    mMoveTicks.Reset();
    mTurnTicks = 0;
    mStuckTicks = 0;
    mRunToTarget = true;

    mCtlState.Clear();
    GoToDirection(dangerPedestrian ? GetDirectionAwayFromDanger() : mCharacter->mTransform.mOrientation);
}

void AiCharacterController::StartScaredPanic(Pedestrian* dangerPedestrian, const glm::vec2& dangerPoint)
{
    // scared pedestrians scream with 3 sounds in turn
    static int screamCounter = 0;
    const SfxSampleIndex screamSounds[] = { SfxLevel_ScaredScream3, SfxLevel_ScaredScream2, SfxLevel_ScaredScream1 };
    mCharacter->StartGameObjectSound(ePedSfxChannelIndex_Voice, eSfxSampleType_Level, screamSounds[screamCounter], SfxFlags_RandomPitch);
    screamCounter = (screamCounter + 1) % (int) std::size(screamSounds);

    StartPanic(dangerPedestrian, dangerPoint);
}

cxx::angle_t AiCharacterController::GetDirectionAwayFromDanger()
{
    if (mDangerPedestrian)
    {
        const Vehicle* dangerCar = mDangerPedestrian->mCurrentCar;
        mDangerPoint = dangerCar ? dangerCar->mTransform.GetPosition2() : mDangerPedestrian->mTransform.GetPosition2();
    }

    const glm::vec2 awayFromDanger = mCharacter->mTransform.GetPosition2() - mDangerPoint;
    if (awayFromDanger == glm::vec2(0.0f))
        return mCtlState.mDesiredRotationAngle;

    return cxx::angle_t::from_radians(::atan2f(awayFromDanger.y, awayFromDanger.x));
}

void AiCharacterController::TurnAwayFromDanger()
{
    const cxx::angle_t direction = GetDirectionAwayFromDanger();
    if (CanTurnTo(direction) && !GetCarAhead(direction))
    {
        GoToDirection(direction);
    }
}

bool AiCharacterController::CanTurnTo(cxx::angle_t direction) const
{
    const glm::ivec2 nextBlock = Convert::MetersToMapUnits(GetPositionAhead(direction, RailwayDistance));
    const int layer = (int) Convert::MetersToMapUnits(mCharacter->mTransform.mPosition).y;
    const bool isRailwayAhead = gGameMap.GetBlockInfo(nextBlock.x, nextBlock.y, layer)->mIsRailway;
    return !isRailwayAhead && IsWayFree(direction, FreeWayDistance, FreeWayBoxHalfSize, 0);
}

void AiCharacterController::GoToDirection(cxx::angle_t direction)
{
    mDestinationPoint = GetPositionAhead(direction, PanicTargetDistance);
    ContinueWalkToWaypoint(mDefaultNearDistance);
}

glm::vec2 AiCharacterController::GetPositionAhead(cxx::angle_t direction, int distance) const
{
    const Transform transform (mCharacter->mTransform.mPosition, direction);
    return transform.GetPosition2() + transform.GetDirectionVector() * Convert::PixelsToMeters(distance);
}

Vehicle* AiCharacterController::GetCarAhead(cxx::angle_t direction) const
{
    const glm::vec2 boxExtents (Convert::PixelsToMeters(CarBoxHalfSize));
    return mCharacter->GetCarInBox(GetPositionAhead(direction, CarBoxDistance), boxExtents);
}

bool AiCharacterController::IsWayFree(cxx::angle_t direction, int distance, int boxHalfSize, int maxDrop) const
{
    const int layer = (int) Convert::MetersToMapUnits(mCharacter->mTransform.mPosition).y;
    const glm::vec2 fenceExtents (Convert::PixelsToMeters(FenceBoxHalfSize));
    const glm::vec2 slopeSideExtents (Convert::PixelsToMeters(SlopeSideBoxHalfSize));
    if (gGameMap.IsFenceInBox(GetPositionAhead(direction, FenceBoxHalfSize), fenceExtents, layer) ||
        gGameMap.IsSlopeSideInBox(GetPositionAhead(direction, SlopeSideBoxHalfSize), slopeSideExtents, layer, true))
    {
        return false;
    }

    const glm::vec2 boxCenter = GetPositionAhead(direction, distance);
    const float boxExtent = Convert::PixelsToMeters(boxHalfSize);
    for (const glm::vec2& corner: {glm::vec2(-1, -1), glm::vec2(1, -1), glm::vec2(1, 1), glm::vec2(-1, 1)})
    {
        const glm::ivec2 mapBlock = Convert::MetersToMapUnits(boxCenter + corner * boxExtent);
        eGroundType groundType = eGroundType_Air;
        for (int idrop = 0; (idrop <= maxDrop) && (groundType == eGroundType_Air); ++idrop)
        {
            groundType = gGameMap.GetBlockInfo(mapBlock.x, mapBlock.y, layer - idrop)->mGroundType;
        }
        if ((groundType == eGroundType_Building) || (groundType == eGroundType_Air))
            return false;
    }
    return true;
}

void AiCharacterController::StartWandering()
{
    mAiMode = ePedestrianAiMode_Wandering;
    mFollowPedestrian.reset();
    mRunToTarget = false;

    mCtlState.Clear();
    if (!ChooseWalkWaypoint() || !ContinueWalkToWaypoint(mDefaultNearDistance))
    {
        StartPanic();
    }
}

bool AiCharacterController::ChooseWalkWaypoint()
{
    cxx::angle_t currHeading = mCharacter->mTransform.mOrientation;

    // choose new block ir next order: forward, left, right, backward
    eMapDirection currentMapDirection = GetMapDirectionFromHeading(currHeading.mDegrees);
    eMapDirection moveDirs[] =
    {
        currentMapDirection,
        GetMapDirectionCCW(currentMapDirection),
        GetMapDirectionCW(currentMapDirection),
        GetMapDirectionOpposite(currentMapDirection)
    };

    glm::ivec3 currentLogPos = Convert::MetersToMapUnits(mCharacter->mTransform.mPosition);
    glm::ivec3 newWayPoint (0, 0, 0);
    for (eMapDirection curr: moveDirs)
    {
        glm::ivec3 moveBlockPos = currentLogPos + GetVectorFromMapDirection(curr);

        const MapBlockInfo* blockInfo = gGameMap.GetBlockInfo(moveBlockPos.x, moveBlockPos.z, moveBlockPos.y);

        eGroundType groundType = blockInfo->mGroundType;
        if (groundType == eGroundType_Pawement)
        {
            newWayPoint = moveBlockPos;
            break;
        }
    }

    // pedestrian off the pavement walks across road or field to get back on it
    const MapBlockInfo* currentBlockInfo = gGameMap.GetBlockInfo(currentLogPos.x, currentLogPos.z, currentLogPos.y);
    if ((newWayPoint == glm::ivec3(0, 0, 0)) && (currentBlockInfo->mGroundType != eGroundType_Pawement))
    {
        for (eMapDirection curr: moveDirs)
        {
            glm::ivec3 moveBlockPos = currentLogPos + GetVectorFromMapDirection(curr);

            eGroundType groundType = gGameMap.GetBlockInfo(moveBlockPos.x, moveBlockPos.z, moveBlockPos.y)->mGroundType;
            if ((groundType == eGroundType_Field) || (groundType == eGroundType_Road))
            {
                newWayPoint = moveBlockPos;
                break;
            }
        }
    }

    // nothing found
    if (newWayPoint == glm::ivec3(0, 0, 0))
    {
        return false;
    }

    // choose random point within block
    float randomSubPosx = gCarnageGame.mGameRand.generate_float(0.1f, 0.9f);
    float randomSubPosy = gCarnageGame.mGameRand.generate_float(0.1f, 0.9f);
    mDestinationPoint.x = Convert::MapUnitsToMeters(newWayPoint.x * 1.0f) + Convert::MapUnitsToMeters(randomSubPosx);
    mDestinationPoint.y = Convert::MapUnitsToMeters(newWayPoint.z * 1.0f) + Convert::MapUnitsToMeters(randomSubPosy);
    return true;
}

bool AiCharacterController::ContinueWalkToWaypoint(float distance)
{
    float tolerance2 = pow(gGameParams.mPedestrianBoundsSphereRadius, 2.0f);

    glm::vec2 currentPos2 = mCharacter->mTransform.GetPosition2();
    if (glm::distance2(currentPos2, mDestinationPoint) <= tolerance2)
    {
        mCtlState.Clear();
        return false;
    }

    // setup sign direction
    glm::vec2 toTarget = mDestinationPoint - currentPos2;
    mCtlState.mDesiredRotationAngle = cxx::angle_t::from_radians(::atan2f(toTarget.y, toTarget.x));
    mCtlState.mRotateToDesiredAngle = true;
    mCtlState.mWalkForward = true;
    mCtlState.mRun = mRunToTarget;
    return true;
}

void AiCharacterController::StartDrivingCar()
{
    mAiMode = ePedestrianAiMode_DrivingCar;
    mFollowPedestrian.reset();

    mCtlState.Clear();
    mTrafficDriver.Start(mCharacter->mCurrentCar);
}

void AiCharacterController::UpdateDrivingCar()
{
    if (!mCharacter->IsCarDriver())
    {
        StartPanic();
        return;
    }

    mTrafficDriver.UpdateFrame(mCharacter->mCurrentCar);
    mCtlState.mHorn = mTrafficDriver.IsHornOn();
}

void AiCharacterController::FollowPedestrian(Pedestrian* pedestrian)
{
    if (pedestrian == mCharacter || pedestrian == nullptr)
    {
        StartWandering();
        return;
    }
    mFollowPedestrian = pedestrian;
    StartFollowTarget();
}

void AiCharacterController::StartFollowTarget()
{
    if (!mFollowPedestrian)
    {
        debug_assert(false);
        StartWandering();
        return;
    }

    mCtlState.Clear();
    mAiMode = ePedestrianAiMode_FollowTarget;
    mIsFollowBlocked = false;

    mDestinationPoint = mFollowPedestrian->mTransform.GetPosition2();
}

void AiCharacterController::UpdateFollowTarget()
{
    // human character that touches the character wins over threats
    bool isTouchedByTarget = HasAiFlags(PedestrianAiFlags_FollowHumanCharacter) && IsTouchedByHumanCharacter(mFollowPedestrian);
    if (!isTouchedByTarget && ScanForThreats())
        return;

    if (!mFollowPedestrian || mFollowPedestrian->IsDead())
    {
        StartWandering();
        return;
    }

    const glm::vec2 toTarget = mFollowPedestrian->mTransform.GetPosition2() - mCharacter->mTransform.GetPosition2();
    const cxx::angle_t direction = cxx::angle_t::from_radians(::atan2f(toTarget.y, toTarget.x));
    const float distance = glm::length(toTarget);
    if ((distance < mFollowNearDistance) || (mFollowPedestrian->mCurrentCar && (GetCarAhead(direction) == mFollowPedestrian->mCurrentCar)))
    {
        mCtlState.Clear();
        mIsFollowBlocked = false;
        return;
    }

    mRunToTarget = mFollowPedestrian->IsRunning() || (distance > mFollowFarDistance);
    if (!mCtlState.mWalkForward)
    {
        mStuckTicks = 0;
        GoToDirection(mCharacter->mTransform.mOrientation);
    }

    mMoveTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mMoveTicks.NextTick())
    {
        UpdateFollowTick(toTarget, direction);
    }
}

void AiCharacterController::UpdateFollowTick(const glm::vec2& toTarget, cxx::angle_t direction)
{
    if (!mIsFollowBlocked)
    {
        GoToDirection(CanTurnTo(direction) ? direction : mCtlState.mDesiredRotationAngle);
    }
    else if (++mTurnTicks == BlockedFollowTurnTicks)
    {
        mTurnTicks = 0;

        // turn along wall to the side of target
        const glm::vec2 heading = mCharacter->mTransform.GetDirectionVector();
        const bool isHeadingAlongX = std::fabs(heading.x) > std::fabs(heading.y);
        const glm::vec2 side = isHeadingAlongX ? glm::vec2(0.0f, toTarget.y) : glm::vec2(toTarget.x, 0.0f);
        const cxx::angle_t sideDirection = cxx::angle_t::from_radians(::atan2f(side.y, side.x));
        if (CanTurnTo(sideDirection))
        {
            mIsFollowBlocked = false;
            GoToDirection(sideDirection);
        }
    }

    if (TurnAtObstacle())
    {
        mIsFollowBlocked = true;
        mTurnTicks = 0;
    }
}

void AiCharacterController::ChangeAiFlags(PedestrianAiFlags enableFlags, PedestrianAiFlags disableFlags)
{
    mAiFlags = (mAiFlags & ~disableFlags) | enableFlags;
}

bool AiCharacterController::HasAiFlags(PedestrianAiFlags aiFlags) const
{
    return (mAiFlags & aiFlags) == aiFlags;
}

bool AiCharacterController::IsTouchedByHumanCharacter(Pedestrian* humanCharacter) const
{
    // human character on foot must touch the box around the character
    if (humanCharacter == nullptr || !humanCharacter->IsHumanPlayerCharacter() || humanCharacter->mCurrentCar || humanCharacter->IsDead())
        return false;

    float maxSignDistance = Convert::MapUnitsToMeters(0.5f);
    glm::vec2 offset = glm::abs(humanCharacter->mTransform.GetPosition2() - mCharacter->mTransform.GetPosition2());
    return (offset.x <= maxSignDistance) && (offset.y <= maxSignDistance);
}

bool AiCharacterController::TryFollowHumanCharacterNearby()
{
    float bestDistance2 = std::numeric_limits<float>::max();
    Pedestrian* bestHumanCharacter = nullptr;
    for (HumanPlayer* currentPlayer: gCarnageGame.mHumanPlayers)
    {
        if (currentPlayer == nullptr)
            continue;
        debug_assert(mCharacter != currentPlayer->mCharacter);
        Pedestrian* humanCharacter = currentPlayer->mCharacter;
        if (!IsTouchedByHumanCharacter(humanCharacter))
            continue;

        float currDistance2 = glm::distance2(humanCharacter->mTransform.GetPosition2(), mCharacter->mTransform.GetPosition2());
        if (currDistance2 > bestDistance2)
            continue;

        bestDistance2 = currDistance2;
        bestHumanCharacter = humanCharacter;
    }

    if (bestHumanCharacter && ((mAiMode != ePedestrianAiMode_FollowTarget) || (mFollowPedestrian != bestHumanCharacter)))
    {
        FollowPedestrian(bestHumanCharacter);
        return true;
    }
    return false;
}
