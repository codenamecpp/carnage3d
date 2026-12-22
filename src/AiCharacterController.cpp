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
    if (HasAiFlags(PedestrianAiFlags_IgnoreThreats))
        return false;

    if (mCharacter->HasFear_GunShots() && ScanForGunshots())
        return true;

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

        return true;
    }
    return false;
}

bool AiCharacterController::ScanForGunshots()
{
    float reactionDistance2 = glm::pow(gGameParams.mAiReactOnGunshotsDistance, 2.0f);

    BroadcastEvent eventData;
    glm::vec2 position2 = mCharacter->mTransform.GetPosition2();
    if (gBroadcastEvents.PeekClosestEvent(eBroadcastEvent_GunShot, position2, eventData))
    {
        if (eventData.mCharacter == mCharacter) // hear own gunshots
            return false;

        if (glm::distance2(eventData.mPosition, position2) > reactionDistance2) // too far away
            return false;

        return true;
    }
    return false;
}

bool AiCharacterController::ScanForCarsOnPavement()
{
    // car points move ahead by speed, so search wider than scare box
    const glm::vec2 queryExtents (gGameParams.mAiReactOnCarOnPavementDistance * 2);

    PhysicsQueryResult queryResult;
    gPhysics.QueryObjectsWithinBox(mCharacter->mTransform.GetPosition2(), queryExtents, queryResult, CollisionGroup_Car);
    for (int icurr = 0; icurr < queryResult.mElementsCount; ++icurr)
    {
        Vehicle* carObject = ToVehicle(queryResult.mElements[icurr].mPhysicsObject->mGameObject);
        if (carObject && carObject->IsScaringPedestrianAt(mCharacter->mTransform.mPosition))
            return true;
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
    if (mCharacter->mOffscreenTicks >= gGameParams.mTrafficPedsPanicOffscreenTicks)
    {
        StartWandering();
        return;
    }

    if (ContinueWalkToWaypoint(mDefaultNearDistance))
        return;

    if (!ChooseWalkWaypoint(true))
    {
        mAiMode = ePedestrianAiMode_Disabled; // disable ai
        return;
    }
    ContinueWalkToWaypoint(mDefaultNearDistance);
}

void AiCharacterController::UpdateWandering()
{
    if (ScanForThreats())
    {
        StartScaredPanic();
        return;
    }

    if (ContinueWalkToWaypoint(mDefaultNearDistance))
        return;

    if (!ChooseWalkWaypoint(false))
    {
        StartPanic();
        return;
    }
    ContinueWalkToWaypoint(mDefaultNearDistance);
}

void AiCharacterController::StartPanic()
{
    mAiMode = ePedestrianAiMode_Panic;
    mFollowPedestrian.reset();

    mRunToTarget = true;

    mCtlState.Clear();
    if (!ChooseWalkWaypoint(true))
    {
        mAiMode = ePedestrianAiMode_Disabled; // disable ai
        return;
    }
    ContinueWalkToWaypoint(mDefaultNearDistance);
}

void AiCharacterController::StartScaredPanic()
{
    // scared pedestrians scream with 3 sounds in turn
    static int screamCounter = 0;
    const SfxSampleIndex screamSounds[] = { SfxLevel_ScaredScream3, SfxLevel_ScaredScream2, SfxLevel_ScaredScream1 };
    mCharacter->StartGameObjectSound(ePedSfxChannelIndex_Voice, eSfxSampleType_Level, screamSounds[screamCounter], SfxFlags_RandomPitch);
    screamCounter = (screamCounter + 1) % (int) std::size(screamSounds);

    StartPanic();
}

void AiCharacterController::StartWandering()
{
    mAiMode = ePedestrianAiMode_Wandering;
    mFollowPedestrian.reset();

    mCtlState.Clear();
    if (!ChooseWalkWaypoint(false))
    {
        StartPanic();
        return;
    }
    ContinueWalkToWaypoint(mDefaultNearDistance);
}

bool AiCharacterController::ChooseWalkWaypoint(bool isPanic)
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

        if (isPanic)
        {
            if ((groundType == eGroundType_Field) || (groundType == eGroundType_Road))
            {
                newWayPoint = moveBlockPos;
                break;
            }

            bool canSuicide = HasAiFlags(PedestrianAiFlags_LemmingBehavior);
            if (canSuicide && (groundType == eGroundType_Air))
            {
                newWayPoint = moveBlockPos;
                break;
            }
        }
    }

    // pedestrian off the pavement walks across road or field to get back on it
    const MapBlockInfo* currentBlockInfo = gGameMap.GetBlockInfo(currentLogPos.x, currentLogPos.z, currentLogPos.y);
    if (!isPanic && (newWayPoint == glm::ivec3(0, 0, 0)) && (currentBlockInfo->mGroundType != eGroundType_Pawement))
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
    mWaypointBestDistance = std::numeric_limits<float>::max();
    mWaypointStuckTime = 0.0f;
    return true;
}

bool AiCharacterController::ContinueWalkToWaypoint(float distance)
{
    const float nearDistance = gGameParams.mPedestrianBoundsSphereRadius;

    glm::vec2 currentPos2 = mCharacter->mTransform.GetPosition2();
    glm::vec2 toTarget = mDestinationPoint - currentPos2;
    float distanceToTarget = glm::length(toTarget);

    // reached or waypoint is covered by a car and cannot be reached
    bool isReached = (distanceToTarget <= nearDistance);
    bool isCoveredByCar = (mAiMode != ePedestrianAiMode_FollowTarget) &&
        (mCharacter->GetCarInBox(mDestinationPoint, glm::vec2(0.0f)) != nullptr);
    if (isReached || isCoveredByCar)
    {
        mCtlState.Clear();
        mWaypointBestDistance = std::numeric_limits<float>::max();
        mWaypointStuckTime = 0.0f;
        return false;
    }

    // give up the waypoint when the pedestrian stops making progress
    if (distanceToTarget < mWaypointBestDistance - 0.1f)
    {
        mWaypointBestDistance = distanceToTarget;
        mWaypointStuckTime = 0.0f;
    }
    else
    {
        static const float MaxStuckTime = 1.0f;
        mWaypointStuckTime += gTimeManager.mGameFrameDelta;
        if (mWaypointStuckTime > MaxStuckTime)
        {
            mWaypointBestDistance = std::numeric_limits<float>::max();
            mWaypointStuckTime = 0.0f;
            mCtlState.Clear();
            return false;
        }
    }

    // setup sign direction, steer AI pedestrians along contacted cars
    glm::vec2 desiredDir = toTarget / distanceToTarget;
    glm::vec2 moveDirection = mCharacter->GetSteeredDirection(desiredDir, mDestinationPoint);
    mCtlState.mDesiredRotationAngle = cxx::angle_t::from_radians(::atan2f(moveDirection.y, moveDirection.x));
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
    mWaypointBestDistance = std::numeric_limits<float>::max();
    mWaypointStuckTime = 0.0f;

    mDestinationPoint = mFollowPedestrian->mTransform.GetPosition2();
}

void AiCharacterController::UpdateFollowTarget()
{
    // human character that touches the character wins over threats
    bool isTouchedByTarget = HasAiFlags(PedestrianAiFlags_FollowHumanCharacter) && IsTouchedByHumanCharacter(mFollowPedestrian);
    if (!isTouchedByTarget && ScanForThreats())
    {
        StartScaredPanic();
        return;
    }

    if (!mFollowPedestrian || mFollowPedestrian->IsDead())
    {
        StartWandering();
        return;
    }

    if (ContinueWalkToWaypoint(mFollowNearDistance))
        return;

    glm::vec2 characterPosition2 = mCharacter->mTransform.GetPosition2();
    glm::vec2 targetPosition2 = mFollowPedestrian->mTransform.GetPosition2();

    float distanceToTarget2 = glm::distance2(characterPosition2, targetPosition2);
    if (distanceToTarget2 < glm::pow(mFollowNearDistance, 2.0f))
    {
        mCtlState.Clear();
        return;
    }

    mRunToTarget = mFollowPedestrian->IsRunning() || (distanceToTarget2 > glm::pow(mFollowFarDistance, 2.0f));
    mDestinationPoint = targetPosition2 + glm::normalize(targetPosition2 - characterPosition2) * mFollowNearDistance;
    ContinueWalkToWaypoint(mFollowNearDistance);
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
