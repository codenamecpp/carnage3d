#include "stdafx.h"
#include "AiCharacterController.h"
#include "Pedestrian.h"
#include "PhysicsBody.h"
#include "CarnageGame.h"
#include "PoliceManager.h"
#include "DebugRenderer.h"
#include "PhysicsManager.h"
#include "Vehicle.h"
#include "GameObjectHelpers.h"
#include "TimeManager.h"
#include "GameMapHelpers.h"
#include "TrafficLights.h"
#include "TrafficManager.h"

//////////////////////////////////////////////////////////////////////////

// todo: temporary implementation

//////////////////////////////////////////////////////////////////////////

static const int PanicTurnTicks = 4; // character turns away from danger once in this many ticks
static const int PanicTargetDistance = 63; // pixels
static const int PanicBlockedTicks = 5; // character runs along wall at least this many ticks
static const float PanicKeepAxisAngle = 16.6f; // degrees, character on axis does not make smaller turns away from danger
static const int FreeWayDistance = 16; // pixels, character turns to direction when this way is free
static const int FreeWayBoxHalfSize = 8; // pixels
static const int WideWayDistance = 32; // pixels
static const int WideWayBoxHalfSize = 16; // pixels
static const int WideWayFenceDistance = 24; // pixels
static const int WideWayFenceBoxHalfSize = 12; // pixels
static const int RailwayDistance = 6; // pixels
static const int BlockedDistance = 4; // pixels
static const int BlockedBoxHalfSize = 4; // pixels
static const int SentBlockedDistance = 6; // pixels, also half size of box, for character that is sent to point
static const int FenceBoxHalfSize = 6; // pixels
static const int SlopeSideBoxHalfSize = 8; // pixels
static const int BlockedMaxDrop = 2; // blocks
static const int LedgeDistance = 8; // pixels, more than running character moves in one tick
static const float BlockedSlideTurnAngle = -45.0f; // degrees
static const float BlockedTurnAngle = 135.0f; // degrees
static const int BumpBoxDistance = 8; // pixels, from human character
static const int BumpBoxHalfSize = 8; // pixels, half size of character is included
static const int BumpCornerDistance = 6; // pixels, from center of box
static const int BumpPointRadius = 4; // pixels
static const int BumpPushSpeed = 4; // pixels per tick
static const int BumpBlockNearEdge = 8; // pixels, character outside edges goes to center of block
static const int BumpBlockFarEdge = 52; // pixels
static const float BumpTurnAngle = 45.0f; // degrees
static const int BumpLeftTurnTicks = 16;
static const int BumpRightTurnTicks = 24;
static const int ObjectBoxDistance = 8; // pixels
static const int ObjectBoxHalfSize = 6; // pixels
static const int CarBoxDistance = 8; // pixels
static const int CarBoxHalfSize = 6; // pixels
static const float CarTurnAngle = -22.5f; // degrees
static const int CarCornerDistance = 20; // pixels, character forgets car that is not in this box
static const int CarTouchDistance = 10; // pixels, character keeps its direction along car in this box
static const int CarWayDistance = 32; // pixels
static const int CarWayBoxHalfSize = 2; // pixels
static const int CarCornerFreeDistance = 12; // pixels
static const int CarCornerFreeBoxHalfSize = 4; // pixels
static const int CarCornerTicks = 6; // character looks for corner of car again after this many ticks
static const int CarNextCornerTicks = 11;
static const int MaxCarCorners = 3; // character goes away from car after this many corners
static const float CarEndAngle = 33.75f; // degrees, character is in front of car or behind it
static const int MaxStuckTicks = 8;
static const int MaxPlayerStuckTicks = 4;
static const float StuckTurnAngle = -112.5f; // degrees
static const int JumpFreeCarDistance = 48; // pixels, no other car behind car that character jumps over
static const int JumpFreeCarBoxHalfSize = 16; // pixels
static const int JumpFreeGroundDistance = 96; // pixels
static const int CarDoorOffset = 4; // pixels, in front of front door
static const float JumpMinSideAngle = 33.75f; // degrees
static const float JumpMaxSideAngle = 149.0f; // degrees
static const int PointReachDistance = 8; // pixels
static const int EnterCarDistance = 16; // pixels, from car door
static const int ArrestDistance = 19; // pixels, for target on foot
static const int ArrestHeight = 8; // pixels, no arrest when target is this much higher or lower
static const int ArrestCarSpeed = 4; // pixels per tick, driver cannot be pulled out of faster car
static const int ArrestNearDistance = 64; // pixels, police officer runs slower when target on foot is nearer
static const int ArrestFarDistance = 200; // pixels, police officer runs faster when target on foot is further away
static const int ArrestRunSpeed = 4; // pixels per tick
static const int ArrestShootDistance = 32; // pixels, police officer does not shoot when target is nearer
static const int AttackDistance = 31; // pixels, attacker goes to this distance from target
static const int AttackDriverDistance = 95; // pixels, same for target pedestrian in car
static const int AttackCarDistance = 47; // pixels, same for target car
static const int AttackRunDistance = 64; // pixels, attacker always runs when target is farther
static const int ExactShotDistance = 32; // pixels, all shots from this distance or nearer are good
static const int StandShootDelayTicks = 50; // between shots of attacker that stands
static const int ChaseShootDelayTicks = 200; // between shots of attacker that chases target
static const int StandBurstShots = 6; // of machine gun
static const int ChaseBurstShots = 8;
static const int FastBurstShots = 3; // first shots of burst have no delay
static const int BurstShootDelayTicks = 20; // between last shots of burst
static const int ShootCarBoxHalfSize = 4; // pixels, attacker does not shoot when car is in this box in front of it
static const int BlockedShootDelayTicks = 20;
static const int ArrestShootDelayTicks = 100;
static const int BlockedFollowTurnTicks = 5; // blocked character tries to turn to its target once in this many ticks
static const int SlopeTurnTicks = 4; // character on slope tries to turn to its target once in this many ticks
static const int NarrowWayTicks = 4; // character with narrow way to its target keeps its direction
static const int SideWalkTicks = 2; // character goes to the side of its target
static const int KeepAxisDistance = 18; // pixels, character on axis does not turn when its target is less than this to the side
static const int SlopeCarDistance = 32; // pixels, character does not follow slope when car is in this box
static const int FollowStopDistance = 8; // pixels
static const int FollowSlowDistance = 12; // pixels
static const int FollowSameSpeedDistance = 32; // pixels, character runs when target is farther
static const int FollowHumanSameSpeedDistance = 24; // pixels
static const float FollowSlowFactor = 0.75f; // character that slows down does not stop and start again and again
static const int RandomTurnChance = 39; // percent, each tick
static const float MaxRandomTurnAngle = 11.25f; // degrees
static const int FindPavementDistance = 16; // pixels
static const int PavementEndDistance = 48; // pixels
static const int PavementSideDistance = 64; // pixels, from character to pavement around corner
static const int CornerOffsets[] = {0, 10, 26, 40}; // pixels, characters do not all go to same point around corner
static const int CornerReachDistance = 18; // pixels
static const int PavementEdgeDistance = 12; // pixels
static const float PavementEdgeTurnAngle = 45.0f; // degrees
static const int PavementGapDistance = 96; // pixels, walking character steps over road when pavement is there
static const int KerbFloorTile = 62; // one half is pavement, other half is road
static const float KerbAlongAngle = 45.0f; // degrees, character walks along road half
static const int MaxRoadWidth = 16 * PIXELS_PER_MAP_UNIT; // pixels
static const int CrossRoadTestTicks = 11; // character at traffic lights looks for road to cross once in this many ticks
static const int CrossRoadReachDistance = 8; // pixels
static const int CrossRoadSpeed = 4; // pixels per tick
static const int CrossRoadStandTicks = 100; // character stands after it goes across road
static const int PavementTurnTicks = 4; // character does not look for pavement edges this many ticks after turn
static const int NormalWalkSpeed = 1; // pixels per tick
static const int FastWalkSpeed = 2; // pixels per tick
static const int JogSpeed = 3; // pixels per tick
static const int FastWalkChance = 36; // percent, each time character chooses its speed
static const int JogChance = 6; // percent
static const int StandChance = 6; // percent
static const int NormalWalkChance = 12; // percent
static const int MaxKeepSpeedTicks = 400;
static const int MaxNewSpeedTicks = 200;
static const int BlockedWalkTicks = 3;
static const int TurnBackWalkTicks = 100; // character keeps its speed this many ticks after it turns back
static const int LookAroundChance = 26; // percent, each tick
static const float LookAroundAngle = 11.25f; // degrees

//////////////////////////////////////////////////////////////////////////

AiCharacterController::AiCharacterController(Pedestrian* character)
    : CharacterController(character, eCharacterControllerType_Ai)
{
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

    if (mCharacter->HasFear_CarsOnPavement() && ScanForCarsOnPavement())
        return true;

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

    // pedestrian on fire can only run around
    if (mCharacter->IsBurn() && mCharacter->IsIdle())
    {
        if (mAiMode == ePedestrianAiMode_Panic)
        {
            UpdatePanic();
        }
        else
        {
            StartPanic();
        }
        return;
    }

    if ((mAiMode == ePedestrianAiMode_EnteringCar) && !mCharacter->IsSlidingOverCar())
    {
        UpdateEnteringCar();
        return;
    }

    if ((mAiMode == ePedestrianAiMode_Arrest) && !mCharacter->IsSlidingOverCar())
    {
        UpdateArrest();
        return;
    }

    if (mAiMode == ePedestrianAiMode_WaitingInCar)
    {
        if (mCharacter->IsIdle()) // left the car
        {
            StartWandering();
        }
        else if (mCharacter->IsStunned()) // other pedestrian took the car
        {
            StartPanic();
        }
        return;
    }

    if (mCharacter->IsCarDriver())
    {
        StartDrivingCar();
        return;
    }

    if (mCharacter->IsSlidingOverCar())
    {
        UpdateSlideOverCar();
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

    if (mAiMode == ePedestrianAiMode_RunToPoint)
    {
        if (GetWalkTargetDistance() < PointReachDistance)
        {
            StandStill();
            return;
        }
        UpdateRunToPoint();
        return;
    }

    if (mAiMode == ePedestrianAiMode_Attack)
    {
        UpdateAttack();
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
    // danger is forgotten at traffic lights
    if (!mCharacter->IsBurn())
    {
        TryCrossRoad();
    }

    if (mAiMode != ePedestrianAiMode_Panic)
        return;

    if (++mTurnTicks == PanicTurnTicks)
    {
        mTurnTicks = 0;
        TurnAwayFromDanger();
    }

    if (TurnAtObstacle())
    {
        mTurnTicks = 0;
    }
    StopAtEdge();
}

bool AiCharacterController::TurnAtObstacle()
{
    mCtlState.mJump = false;
    --mCarCornerTicks;

    const cxx::angle_t direction = mCtlState.mDesiredRotationAngle;
    const bool isWayFree = IsSentToPoint() ?
        IsSentWayFree(direction) :
        IsWayFree(direction, BlockedDistance, BlockedBoxHalfSize, BlockedMaxDrop);
    if (!GetSlopeType() && (!isWayFree || !IsWalkGroundAhead(direction)))
    {
        if ((mAiMode == ePedestrianAiMode_Wandering) && !mIsCrossingRoad)
        {
            GoToDirection(direction + cxx::angle_t::from_degrees(BlockedTurnAngle));
        }
        else
        {
            TurnAlongWall();
        }
    }
    else if (Vehicle* carAhead = GetCarAhead(direction))
    {
        const bool isJump = TryJumpOverCar(carAhead);
        if (!isJump && (mAiMode == ePedestrianAiMode_Wandering) && !mIsCrossingRoad)
        {
            GoToDirection(direction + cxx::angle_t::from_degrees(CarTurnAngle));
        }
        else if (!isJump)
        {
            TurnAlongCar(carAhead);
        }
    }

    const glm::vec2 position = mCharacter->mTransform.GetPosition2();
    const bool isMoving = glm::distance(position, mLastPosition) >= Convert::PixelsToMeters(NormalWalkSpeed) * 0.5f;
    mStuckTicks = isMoving ? 0 : (mStuckTicks + 1);
    mLastPosition = position;
    if (mStuckTicks <= (mCharacter->IsHumanPlayerCharacter() ? MaxPlayerStuckTicks : MaxStuckTicks))
        return false;

    mStuckTicks = 0;
    mCarSide = 1;
    GoToDirection(mCtlState.mDesiredRotationAngle + cxx::angle_t::from_degrees(StuckTurnAngle));
    return true;
}

bool AiCharacterController::TurnAtHumanCharacters()
{
    bool isPushed = false;
    const bool isStandingAfterCrossing = (mWalkSpeed == 0) && (mTurnTicks > 0);
    for (HumanPlayer* currentPlayer: gCarnageGame.mHumanPlayers)
    {
        Pedestrian* humanCharacter = currentPlayer ? currentPlayer->mCharacter : nullptr;
        if (!IsTouchedByHumanCharacter(humanCharacter) || !humanCharacter->IsIdle())
            continue;

        const Transform& humanTransform = humanCharacter->mTransform;
        const glm::vec2 position = mCharacter->mTransform.GetPosition2();
        const glm::vec2 boxCenter = humanTransform.GetPosition2() + humanTransform.GetDirectionVector() * Convert::PixelsToMeters(BumpBoxDistance);
        const glm::vec2 offset = glm::abs(position - boxCenter);
        const float touchDistance = Convert::PixelsToMeters(BumpBoxHalfSize);
        if ((offset.x > touchDistance) || (offset.y > touchDistance))
            continue;

        // only center and corners of box touch character, so pushed character can get away
        const float cornerDistance = glm::length(offset - Convert::PixelsToMeters(BumpCornerDistance));
        if (std::min(glm::length(offset), cornerDistance) >= Convert::PixelsToMeters(BumpPointRadius))
            continue;

        gTrafficManager.TryShout(eShoutType_Angry, mCharacter->mTransform.mPosition);
        if (humanCharacter->GetCtlState().mRun)
        {
            humanCharacter->SlowDownAtBump();
            GoToDirection(GetPushDirection(humanTransform));
            isPushed = true;
        }
        else if (!mHasWalkTarget && (mEdgeTurnAngle == 0.0f) && !isStandingAfterCrossing)
        {
            const glm::vec2 toHuman = humanTransform.GetPosition2() - position;
            const cxx::angle_t humanDirection = cxx::angle_t::from_radians(atan2f(toHuman.y, toHuman.x));
            const bool isLeftTurn = (Convert::OrientationToFix16(humanDirection) / FIX16_EIGHTH_TURN) % 2 != 0;
            TurnAside(isLeftTurn);
        }
    }
    return isPushed;
}

void AiCharacterController::TurnAside(bool isLeftTurn)
{
    const float turnAngle = isLeftTurn ? -BumpTurnAngle : BumpTurnAngle;
    GoToDirection(mCtlState.mDesiredRotationAngle + cxx::angle_t::from_degrees(turnAngle));
    if (mWalkSpeed == 0)
    {
        // standing character chooses its speed again
        KeepWalkSpeed(0);
        return;
    }

    mEdgeTurnAngle = turnAngle;
    mTurnTicks = isLeftTurn ? BumpLeftTurnTicks : BumpRightTurnTicks;
    if (mWalkSpeed > NormalWalkSpeed)
    {
        mTurnTicks = BumpRightTurnTicks / mWalkSpeed;
    }
    KeepWalkSpeed(mTurnTicks + TurnBackWalkTicks);
}

void AiCharacterController::TurnAtMapObject()
{
    const cxx::angle_t direction = mCtlState.mDesiredRotationAngle;
    const glm::vec2 position = mCharacter->mTransform.GetPosition2();
    const glm::vec2 boxCenter = GetPositionAhead(direction, ObjectBoxDistance);
    const glm::vec2 boxExtents (Convert::PixelsToMeters(ObjectBoxHalfSize));
    PhysicsQueryResult queryResult;
    gPhysics.QueryObjectsWithinBox(glm::vec3(boxCenter.x, mCharacter->mTransform.mPosition.y, boxCenter.y), boxExtents, queryResult, CollisionGroup_Obstacle);
    if (queryResult.mElementsCount == 0)
        return;

    const Obstacle* obstacle = ToObstacle(queryResult.mElements[0].mPhysicsObject->mGameObject);
    const int objectType = obstacle ? obstacle->GetObjectType() : GameObjectType_Null;
    if ((obstacle == nullptr) || (objectType == GameObjectType_Phone))
        return;

    if ((objectType == GameObjectType_Barrier) || (objectType == GameObjectType_Barrier3) || (objectType == GameObjectType_Gravestone1))
    {
        GoToDirection(GetNearestAxis(direction + cxx::angle_t::from_degrees(90.0f)));
        mEdgeTurnAngle = 0.0f;
        mHasWalkTarget = false;
        mTurnTicks = PavementTurnTicks;
        return;
    }

    if (mHasWalkTarget || (mEdgeTurnAngle != 0.0f))
        return;

    const glm::vec2 toObject = obstacle->mTransform.GetPosition2() - position;
    const cxx::angle_t objectDirection = cxx::angle_t::from_radians(atan2f(toObject.y, toObject.x)) - obstacle->mTransform.mOrientation;
    const bool isLeftTurn = (Convert::OrientationToFix16(objectDirection) / FIX16_EIGHTH_TURN) % 2 != 0;
    const cxx::angle_t asideDirection = direction + cxx::angle_t::from_degrees(isLeftTurn ? -BumpTurnAngle : BumpTurnAngle);
    if (IsWayFree(asideDirection, BlockedDistance, BlockedBoxHalfSize, 0))
    {
        TurnAside(isLeftTurn);
    }
}

cxx::angle_t AiCharacterController::GetPushDirection(const Transform& humanTransform) const
{
    const glm::vec2 position = mCharacter->mTransform.GetPosition2();
    const glm::ivec2 blockPixel = glm::ivec2(Convert::MetersToPixels(position)) % PIXELS_PER_MAP_UNIT;
    if (blockPixel.y < BumpBlockNearEdge)
        return cxx::angle_t::from_degrees(90.0f);

    if (blockPixel.y > BumpBlockFarEdge)
        return cxx::angle_t::from_degrees(270.0f);

    if (blockPixel.x < BumpBlockNearEdge)
        return cxx::angle_t::from_degrees(0.0f);

    if (blockPixel.x > BumpBlockFarEdge)
        return cxx::angle_t::from_degrees(180.0f);

    const cxx::angle_t humanDirection = GetNearestAxis(humanTransform.mOrientation);
    const glm::vec2 heading = Transform(glm::vec3(0.0f), humanDirection).GetDirectionVector();
    const glm::vec2 toCharacter = position - humanTransform.GetPosition2();
    const bool isRightSide = (heading.x * toCharacter.y - heading.y * toCharacter.x) > 0.0f;
    return humanDirection + cxx::angle_t::from_degrees(isRightSide ? BumpTurnAngle : -BumpTurnAngle);
}

void AiCharacterController::UpdateWandering()
{
    if (ScanForThreats())
        return;

    const bool hasFear = (mCharacter->mFearFlags != PedestrianFearFlags_None);
    if (hasFear && CanBeScared() && IsOnRoad())
    {
        StartPanic(mDangerPedestrian);
        return;
    }

    mMoveTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mMoveTicks.NextTick())
    {
        UpdateWanderingTick();
    }
}

void AiCharacterController::UpdateWanderingTick()
{
    if (mTurnTicks > 0)
    {
        --mTurnTicks;
    }

    if (!mIsCrossingRoad && (mTurnTicks == 0))
    {
        TryCrossRoad();
    }

    if (mIsWaitingAtRoad)
        return;

    const int slopeType = GetSlopeType();
    if (!mIsCrossingRoad && !slopeType)
    {
        UpdateWalkSpeed();
    }

    if (mWalkSpeed == 0)
    {
        if (TurnAtHumanCharacters())
        {
            mCtlState.mMoveSpeed = Convert::PixelsPerTickToMetersPerSecond((float) BumpPushSpeed);
            StopAtEdge();
            return;
        }
        LookAround();
        return;
    }

    const cxx::angle_t oldDirection = mCtlState.mDesiredRotationAngle;
    TurnAtObstacle();

    const cxx::angle_t direction = mCtlState.mDesiredRotationAngle;
    if (direction != oldDirection)
    {
        mTurnTicks = PavementTurnTicks;
        mEdgeTurnAngle = 0.0f;
        mHasWalkTarget = false;
        KeepWalkSpeed(BlockedWalkTicks);
    }

    if (mIsCrossingRoad)
    {
        // does not turn back to wall or car at once
        if (mTurnTicks == 0)
        {
            GoToWalkTarget();
        }
    }
    else if (slopeType)
    {
        mEdgeTurnAngle = 0.0f;
        mHasWalkTarget = false;
        GoToDirection(GetSlopeDirection(slopeType, direction));
    }
    else if (mEdgeTurnAngle != 0.0f)
    {
        if (mTurnTicks == 0)
        {
            // turns back and goes along axis
            GoToDirection(GetNearestAxis(direction - cxx::angle_t::from_degrees(mEdgeTurnAngle)));
            mEdgeTurnAngle = 0.0f;
        }
    }
    else if (mHasWalkTarget)
    {
        GoToWalkTarget();
    }
    else if (IsOnRoad() && !GetCarAhead(direction))
    {
        GoToNearPavement();
    }
    else if (!IsOnKerb() && gCarnageGame.mGameRand.random_chance(RandomTurnChance))
    {
        // turns left and right alternately
        const float turnAngle = gCarnageGame.mGameRand.generate_float(0.0f, MaxRandomTurnAngle);
        mIsRandomTurnLeft = !mIsRandomTurnLeft;
        GoToDirection(direction + cxx::angle_t::from_degrees(mIsRandomTurnLeft ? -turnAngle : turnAngle));
    }

    if (!mIsCrossingRoad && (mTurnTicks == 0))
    {
        TurnAtPavementEdge();
    }

    if (!mIsCrossingRoad)
    {
        TurnAtMapObject();
    }

    const int pushSpeed = TurnAtHumanCharacters() ? BumpPushSpeed : 0;
    mCtlState.mMoveSpeed = Convert::PixelsPerTickToMetersPerSecond((float) (mWalkSpeed + pushSpeed));
    StopAtEdge();
}

void AiCharacterController::UpdateWalkSpeed()
{
    // passenger that gets off train goes off rails first
    if (GetBlockAhead(mCharacter->mTransform.mOrientation, 0)->mIsRailway)
    {
        mWalkSpeed = FastWalkSpeed;
        return;
    }

    if (--mWalkTicks > 0)
        return;

    mWalkSpeed = mNextWalkSpeed;

    cxx::randomizer& gameRand = gCarnageGame.mGameRand;
    const int chance = gameRand.generate_int(1, 100);
    const bool isGroupLeader = (mCharacter->mPedestrianTypeID == ePedestrianType_HareKrishnasGang) &&
        HasAiFlags(PedestrianAiFlags_FollowHumanCharacter);
    const int newSpeedChance = FastWalkChance + JogChance + StandChance;
    if (isGroupLeader || IsOnKerb() || (chance > newSpeedChance))
    {
        if (chance <= newSpeedChance + NormalWalkChance)
        {
            mWalkSpeed = NormalWalkSpeed;
        }
        KeepWalkSpeed(gameRand.generate_int(1, MaxKeepSpeedTicks));
        return;
    }

    mWalkTicks = gameRand.generate_int(1, MaxNewSpeedTicks);
    mNextWalkSpeed = NormalWalkSpeed;
    if (chance <= FastWalkChance)
    {
        mWalkSpeed = FastWalkSpeed;
    }
    else
    {
        mWalkSpeed = (chance <= FastWalkChance + JogChance) ? JogSpeed : 0;
    }
}

void AiCharacterController::KeepWalkSpeed(int walkTicks)
{
    mWalkTicks = walkTicks;
    mNextWalkSpeed = mWalkSpeed;
}

void AiCharacterController::LookAround()
{
    cxx::randomizer& gameRand = gCarnageGame.mGameRand;
    if (gameRand.random_chance(LookAroundChance))
    {
        const float lookAngle = gameRand.random_chance(50) ? LookAroundAngle : -LookAroundAngle;
        GoToDirection(mCtlState.mDesiredRotationAngle + cxx::angle_t::from_degrees(lookAngle));
    }
    mCtlState.mWalkForward = false;
    mCtlState.mRun = false;
}

void AiCharacterController::StopAtEdge()
{
    const bool canStopAtCar = (mIsCrossingRoad || (mAiMode != ePedestrianAiMode_Wandering)) && !mCtlState.mJump;
    const bool isCarAhead = canStopAtCar && GetCarAhead(mCtlState.mDesiredRotationAngle);
    const bool canMove = !isCarAhead && (GetSlopeType() || IsWalkGroundAhead(mCharacter->mTransform.mOrientation));
    mCtlState.mWalkForward = canMove;
    mCtlState.mRun = canMove && (mRunToTarget || (mWalkSpeed >= JogSpeed));
}

void AiCharacterController::GoToNearPavement()
{
    for (float angle: {270.0f, 0.0f, 90.0f, 180.0f})
    {
        const cxx::angle_t direction = cxx::angle_t::from_degrees(angle);
        if (GetGroundAhead(direction, FindPavementDistance) == eGroundType_Pawement)
        {
            GoToDirection(direction);
            return;
        }
    }
}

void AiCharacterController::GoToWalkTarget()
{
    const glm::vec2 toTarget = mWalkTarget - mCharacter->mTransform.GetPosition2();
    const float reachDistance = Convert::PixelsToMeters(mIsCrossingRoad ? CrossRoadReachDistance : CornerReachDistance);
    if ((std::fabs(toTarget.x) <= reachDistance) && (std::fabs(toTarget.y) <= reachDistance))
    {
        mHasWalkTarget = false;
        if (mIsCrossingRoad)
        {
            mIsCrossingRoad = false;
            mTurnTicks = CrossRoadStandTicks;
            mWalkSpeed = 0;
            KeepWalkSpeed(CrossRoadStandTicks);
            return;
        }

        GoToDirection(GetNearestAxis(mCtlState.mDesiredRotationAngle));
        return;
    }

    const cxx::angle_t direction = GetTargetDirection();
    if (mIsCrossingRoad && TryGoAroundCar(direction, Convert::MetersToPixels(glm::length(toTarget))))
        return;

    if (CanTurnTo(direction))
    {
        GoToDirection(direction);
    }
}

void AiCharacterController::TryCrossRoad()
{
    if (gCarnageGame.mGameRand.generate_int(1, CrossRoadTestTicks) != 1)
        return;

    if (!mIsWaitingAtRoad)
    {
        const MapBlockInfo* currentBlock = GetBlockAhead(mCrossDirection, 0);
        if ((currentBlock->mGroundType != eGroundType_Pawement) || (currentBlock->mTrafficHint != eTrafficHint_TrafficLights))
            return;

        mCrossDirection = cxx::angle_t::from_degrees(90.0f * gCarnageGame.mGameRand.generate_int(0, 3));
        if (GetBlockAhead(mCrossDirection, PIXELS_PER_MAP_UNIT)->mTrafficHint != eTrafficHint_TrafficLights)
            return;

        StartWandering();
        mCtlState.Clear();
        mIsWaitingAtRoad = true;
    }

    int junction = 0;
    TrafficLightsManager::eLightColor color = TrafficLightsManager::eLightColor_Green;
    const glm::ivec2 lightBlock = Convert::MetersToMapUnits(GetPositionAhead(mCrossDirection, PIXELS_PER_MAP_UNIT));
    gTrafficLights.GetLight(lightBlock.x, lightBlock.y, junction, color);
    if ((color != TrafficLightsManager::eLightColor_Red) && (color != TrafficLightsManager::eLightColor_Yellow))
        return;

    int distance = PIXELS_PER_MAP_UNIT;
    while ((distance < MaxRoadWidth) && (GetBlockAhead(mCrossDirection, distance)->mGroundType != eGroundType_Pawement))
    {
        distance += PIXELS_PER_MAP_UNIT;
    }

    mIsWaitingAtRoad = false;
    if (distance == MaxRoadWidth)
    {
        GoToDirection(mCrossDirection);
        return;
    }

    const glm::ivec2 pavementBlock = Convert::MetersToMapUnits(GetPositionAhead(mCrossDirection, distance));
    mWalkTarget = Convert::MapUnitsToMeters(glm::vec2(pavementBlock) + 0.5f);
    mIsCrossingRoad = true;
    mWalkSpeed = CrossRoadSpeed;
    GoToDirection(mCrossDirection);
}

void AiCharacterController::TurnAtPavementEdge()
{
    const cxx::angle_t direction = mCtlState.mDesiredRotationAngle;
    if (GetGroundAhead(direction, 0) != eGroundType_Pawement)
        return;

    const cxx::angle_t rightAngle = cxx::angle_t::from_degrees(90.0f);
    const bool isDiagonal = !Convert::IsFix16OnAxis(Convert::OrientationToFix16(direction));
    bool isLeftEdge = isDiagonal && (GetGroundAhead(direction - rightAngle, PavementEdgeDistance) != eGroundType_Pawement);
    bool isRightEdge = isDiagonal && (GetGroundAhead(direction + rightAngle, PavementEdgeDistance) != eGroundType_Pawement);
    if (!isLeftEdge && !isRightEdge && !mHasWalkTarget && IsOnKerb())
    {
        const cxx::angle_t roadDirection = cxx::angle_t::from_degrees(90.0f * GetBlockAhead(direction, 0, 1)->mLidRotation);
        const bool isOnRoadHalf = (GetBlockAhead(roadDirection, PIXELS_PER_MAP_UNIT / 2) != GetBlockAhead(direction, 0));
        const float roadAngle = (roadDirection - direction).to_degrees_normalize_180();
        const bool isAlongRoad = isOnRoadHalf && (fabsf(fabsf(roadAngle) - 90.0f) <= KerbAlongAngle);
        isLeftEdge = isAlongRoad && (roadAngle < 0.0f);
        isRightEdge = isAlongRoad && (roadAngle > 0.0f);
    }

    if (isLeftEdge || isRightEdge)
    {
        mEdgeTurnAngle = isLeftEdge ? PavementEdgeTurnAngle : -PavementEdgeTurnAngle;
        mTurnTicks = PavementTurnTicks;
        mHasWalkTarget = false;
        KeepWalkSpeed(PavementTurnTicks + TurnBackWalkTicks);
        GoToDirection(direction + cxx::angle_t::from_degrees(mEdgeTurnAngle));
        return;
    }

    const eGroundType endGround = GetGroundAhead(direction, PavementEndDistance);
    const bool isSlopeUp = GetSlopeType() && (endGround == eGroundType_Building);
    if (mHasWalkTarget || isSlopeUp || (endGround == eGroundType_Pawement))
        return;

    const cxx::angle_t walkAxis = GetNearestAxis(direction);
    GoToDirection(walkAxis);

    const cxx::angle_t leftDirection = walkAxis - rightAngle;
    const cxx::angle_t rightDirection = walkAxis + rightAngle;
    const bool canGoLeft = (GetGroundAhead(leftDirection, PavementSideDistance) == eGroundType_Pawement);
    const bool canGoRight = (GetGroundAhead(rightDirection, PavementSideDistance) == eGroundType_Pawement);
    if (!canGoLeft && !canGoRight)
        return;

    cxx::randomizer& gameRand = gCarnageGame.mGameRand;
    const bool isLeft = canGoLeft && (!canGoRight || gameRand.random_chance(50));
    const int cornerOffset = CornerOffsets[gameRand.generate_int(0, CountOf(CornerOffsets) - 1)];
    const glm::vec2 aheadOffset = GetPositionAhead(walkAxis, cornerOffset) - mCharacter->mTransform.GetPosition2();
    mWalkTarget = GetPositionAhead(isLeft ? leftDirection : rightDirection, PavementSideDistance) + aheadOffset;
    mHasWalkTarget = true;
}

cxx::angle_t AiCharacterController::GetNearestAxis(cxx::angle_t direction)
{
    return Convert::Fix16ToOrientation(Convert::SnapFix16ToAxis(Convert::OrientationToFix16(direction)));
}

void AiCharacterController::ScareFromPoint(const glm::vec3& point, Pedestrian* dangerPedestrian)
{
    const bool hasFear = dangerPedestrian ? mCharacter->HasFear_GunShots() : mCharacter->HasFear_Explosions();
    if ((dangerPedestrian == mCharacter) || !mCharacter->IsIdle() || !hasFear || !CanBeScared())
        return;

    const glm::vec3 distance = glm::abs(mCharacter->mTransform.mPosition - point);
    if ((distance.y <= Convert::MapUnitsToMeters(0.5f)) && (std::max(distance.x, distance.z) < gGameParams.mAiScareDistance))
    {
        StartScaredPanic(dangerPedestrian, glm::vec2(point.x, point.z));
    }
}

bool AiCharacterController::CanBeScared() const
{
    if (HasAiFlags(PedestrianAiFlags_IgnoreThreats) || (mRunToTarget && mCharacter->IsRunning()))
        return false;

    if (mIsWaitingAtRoad || mIsCrossingRoad)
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
    mIsWaitingAtRoad = false;
    mIsCrossingRoad = false;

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

    if (dangerPedestrian)
    {
        gTrafficManager.TryShout(dangerPedestrian->IsCarPassenger() ? eShoutType_FleeCar : eShoutType_FleePedestrian,
            mCharacter->mTransform.mPosition);
    }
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

void AiCharacterController::TurnAlongWall()
{
    const bool isPanic = (mAiMode == ePedestrianAiMode_Panic);
    mTurnTicks = isPanic ? -PanicBlockedTicks : 0;
    mCarSide = 0;
    if (IsSentToPoint())
    {
        mIsFollowBlocked = true;
    }

    const cxx::angle_t wallAxis = GetNearestAxis(mCtlState.mDesiredRotationAngle);
    if (CanTurnTo(wallAxis))
    {
        GoToDirection(wallAxis);
        return;
    }

    const cxx::angle_t rightAngle = cxx::angle_t::from_degrees(90.0f);
    const cxx::angle_t wantedDirection = isPanic ? GetDirectionAwayFromDanger() : GetTargetDirection();
    const bool isRightWanted = (wantedDirection - wallAxis).to_degrees_normalize_180() > 0.0f;
    const bool isRight = CanTurnTo(wallAxis + rightAngle) && (isRightWanted || !CanTurnTo(wallAxis - rightAngle));
    GoToDirection(isRight ? (wallAxis + rightAngle) : (wallAxis - rightAngle));
}

void AiCharacterController::TurnAwayFromDanger()
{
    const cxx::angle_t direction = GetDirectionAwayFromDanger();
    const float turnAngle = (direction - mCtlState.mDesiredRotationAngle).to_degrees_normalize_180();
    if (Convert::IsFix16OnAxis(Convert::OrientationToFix16(mCtlState.mDesiredRotationAngle)) && (std::fabs(turnAngle) < PanicKeepAxisAngle))
        return;

    if (!TryGoAroundCar(direction, PanicTargetDistance) && CanTurnTo(direction))
    {
        GoToDirection(direction);
    }
}

bool AiCharacterController::CanTurnTo(cxx::angle_t direction) const
{
    const glm::vec3 target (mWalkTarget.x, mCharacter->mTransform.mPosition.y, mWalkTarget.y);
    const bool isTargetOnRailway = IsSentToPoint() && gGameMap.GetBlockAtPosition(target)->mIsRailway;
    return (isTargetOnRailway || !GetBlockAhead(direction, RailwayDistance)->mIsRailway) && IsWayFree(direction, FreeWayDistance, FreeWayBoxHalfSize, 0);
}

void AiCharacterController::GoToDirection(cxx::angle_t direction)
{
    mDestinationPoint = GetPositionAhead(direction, PanicTargetDistance);
    mCtlState.mDesiredRotationAngle = direction;
    mCtlState.mRotateToDesiredAngle = true;
    mCtlState.mWalkForward = true;
    mCtlState.mRun = mRunToTarget;
}

cxx::angle_t AiCharacterController::GetTargetDirection() const
{
    const glm::vec2 targetPoint = (mAiMode == ePedestrianAiMode_FollowTarget) ? mFollowPedestrian->mTransform.GetPosition2() : mWalkTarget;
    const glm::vec2 toTarget = targetPoint - mCharacter->mTransform.GetPosition2();
    return cxx::angle_t::from_radians(::atan2f(toTarget.y, toTarget.x));
}

int AiCharacterController::GetWalkTargetDistance() const
{
    const glm::vec2 offset = glm::abs(mWalkTarget - mCharacter->mTransform.GetPosition2());
    return Convert::MetersToPixels(std::max(offset.x, offset.y));
}

glm::vec2 AiCharacterController::GetPositionAhead(cxx::angle_t direction, int distance) const
{
    const Transform transform (mCharacter->mTransform.mPosition, direction);
    return transform.GetPosition2() + transform.GetDirectionVector() * Convert::PixelsToMeters(distance);
}

bool AiCharacterController::IsOnRoof() const
{
    const glm::ivec2 mapBlock = Convert::MetersToMapUnits(mCharacter->mTransform.GetPosition2());
    const int layer = GameMapManager::GetLayerAtPosition(mCharacter->mTransform.mPosition);
    const bool isInAir = (layer >= MAP_LAYERS_COUNT) || (gGameMap.GetBlockInfo(mapBlock, layer)->mGroundType == eGroundType_Air);
    return isInAir && (gGameMap.GetBlockInfo(mapBlock, layer - 1)->mGroundType == eGroundType_Building);
}

int AiCharacterController::GetNavigationLayer() const
{
    return GameMapManager::GetLayerAtPosition(mCharacter->mTransform.mPosition) - (IsOnRoof() ? 1 : 0);
}

const MapBlockInfo* AiCharacterController::GetBlockAhead(cxx::angle_t direction, int distance, int drop) const
{
    const glm::ivec2 mapBlock = Convert::MetersToMapUnits(GetPositionAhead(direction, distance));
    return gGameMap.GetBlockInfo(mapBlock, GetNavigationLayer() - drop);
}

eGroundType AiCharacterController::GetGroundAhead(cxx::angle_t direction, int distance) const
{
    const MapBlockInfo* mapBlock = GetBlockAhead(direction, distance);
    if (mapBlock->mGroundType != eGroundType_Air)
        return mapBlock->mGroundType;

    for (int idrop = 1; (idrop <= BlockedMaxDrop) && (mapBlock->mGroundType == eGroundType_Air); ++idrop)
    {
        mapBlock = GetBlockAhead(direction, distance, idrop);
    }
    return mapBlock->mSlopeType ? eGroundType_Pawement : eGroundType_Air;
}

int AiCharacterController::GetSlopeType() const
{
    return GetBlockAhead(mCharacter->mTransform.mOrientation, 0)->mSlopeType;
}

bool AiCharacterController::IsOnRoad() const
{
    return GetBlockAhead(mCharacter->mTransform.mOrientation, 0)->mGroundType == eGroundType_Road;
}

bool AiCharacterController::IsWalkGroundAhead(cxx::angle_t direction) const
{
    if (mIsCrossingRoad || (mAiMode != ePedestrianAiMode_Wandering))
        return GetGroundAhead(direction, LedgeDistance) != eGroundType_Air;

    const eGroundType nextGround = GetGroundAhead(direction, BlockedDistance);
    if ((nextGround == eGroundType_Road) && !mHasWalkTarget && (mEdgeTurnAngle == 0.0f) &&
        (GetGroundAhead(direction, PavementGapDistance) == eGroundType_Pawement))
    {
        return true;
    }
    return (nextGround == eGroundType_Pawement) || (nextGround == GetGroundAhead(direction, 0));
}

bool AiCharacterController::IsOnKerb() const
{
    return GetBlockAhead(mCharacter->mTransform.mOrientation, 0, 1)->mFaces[eBlockFace_Lid] == KerbFloorTile;
}

cxx::angle_t AiCharacterController::GetSlopeDirection(int slopeType, cxx::angle_t direction)
{
    const float slopeX = GameMapHelpers::GetSlopeHeight(slopeType, 1.0f, 0.5f) - GameMapHelpers::GetSlopeHeight(slopeType, 0.0f, 0.5f);
    const float slopeY = GameMapHelpers::GetSlopeHeight(slopeType, 0.5f, 1.0f) - GameMapHelpers::GetSlopeHeight(slopeType, 0.5f, 0.0f);
    const float slopeAngle = (std::fabs(slopeX) > std::fabs(slopeY)) ? 0.0f : 90.0f;

    const glm::vec2 heading = Transform(glm::vec3(0.0f), direction).GetDirectionVector();
    const bool isBackward = (heading.x + heading.y) < 0.0f;
    return cxx::angle_t::from_degrees(isBackward ? (slopeAngle + 180.0f) : slopeAngle);
}

Vehicle* AiCharacterController::GetCarAhead(cxx::angle_t direction) const
{
    const glm::vec2 boxExtents (Convert::PixelsToMeters(CarBoxHalfSize));
    return mCharacter->GetCarInBox(GetPositionAhead(direction, CarBoxDistance), boxExtents);
}

float AiCharacterController::GetCarSideAngle(Vehicle* carObject) const
{
    const Transform& carTransform = carObject->mTransform;
    const VehicleInfo* carInfo = carObject->mCarInfo;
    const int doorPosition = (carInfo->mDoorsCount > 0) ? carInfo->mDoors[0].mRpy : 0;
    const glm::vec2 doorOffset = carTransform.GetDirectionVector() * Convert::PixelsToMeters(doorPosition + CarDoorOffset);
    const glm::vec2 toDoor = carTransform.GetPosition2() + doorOffset - mCharacter->mTransform.GetPosition2();
    const cxx::angle_t doorDirection = cxx::angle_t::from_radians(atan2f(toDoor.y, toDoor.x));
    return (carTransform.mOrientation - doorDirection).to_degrees_normalize_180();
}

void AiCharacterController::TurnAlongCar(Vehicle* carObject)
{
    const float sideAngle = GetCarSideAngle(carObject);
    float turnAngle = (sideAngle > 0.0f) ? 180.0f : 0.0f;
    if (std::fabs(sideAngle) < CarEndAngle)
    {
        turnAngle = -90.0f;
    }
    else if (std::fabs(sideAngle) > 180.0f - CarEndAngle)
    {
        turnAngle = 90.0f;
    }

    const cxx::angle_t oldDirection = mCtlState.mDesiredRotationAngle;
    const bool isNewCar = (mCarSide == 0);
    if (isNewCar)
    {
        mCarSide = (std::fabs(sideAngle) <= 90.0f) ? 1 : -1;
    }

    const cxx::angle_t halfTurn = cxx::angle_t::from_degrees(180.0f);
    cxx::angle_t direction = carObject->mTransform.mOrientation + cxx::angle_t::from_degrees(turnAngle);
    if (mCarSide < 0)
    {
        direction += halfTurn;
    }

    const cxx::angle_t wantedDirection = (mAiMode == ePedestrianAiMode_Panic) ? oldDirection : GetTargetDirection();
    if (isNewCar && (std::fabs((wantedDirection - direction).to_degrees_normalize_180()) > 90.0f))
    {
        direction += halfTurn;
        mCarSide = -mCarSide;
    }
    else if (!isNewCar && (std::fabs((oldDirection - direction).to_degrees_normalize_180()) < 1.0f))
    {
        direction += cxx::angle_t::from_degrees(CarTurnAngle);
    }

    mCarCornerTicks = 0;
    mCarCorners = 0;
    GoToDirection(direction);
}

bool AiCharacterController::TryGoAroundCar(cxx::angle_t targetDirection, int targetDistance)
{
    const glm::vec2 position = mCharacter->mTransform.GetPosition2();
    if (IsCarInBox(position, CarTouchDistance, CarTouchDistance))
        return true;

    if (!IsCarInBox(position, CarCornerDistance, CarCornerDistance))
    {
        mCarSide = 0;
        return false;
    }

    const int wayDistance = std::min(targetDistance / 2, CarWayDistance);
    if (!IsCarInBox(GetPositionAhead(targetDirection, wayDistance), CarWayBoxHalfSize, std::max(wayDistance - 2, 0)))
        return false;

    if ((mCarSide == 0) || (mCarCornerTicks > 0))
        return true;

    float turnAngle = 90.0f * mCarSide;
    if (++mCarCorners > MaxCarCorners)
    {
        mCarCorners = 0;
        turnAngle = -turnAngle;
    }

    const cxx::angle_t cornerDirection = mCtlState.mDesiredRotationAngle + cxx::angle_t::from_degrees(turnAngle);
    if (IsCarInBox(GetPositionAhead(cornerDirection, CarCornerFreeDistance), CarCornerFreeBoxHalfSize, CarCornerFreeBoxHalfSize))
    {
        mCarCornerTicks = CarCornerTicks;
        return true;
    }

    mCarCornerTicks = CarNextCornerTicks;
    GoToDirection(cornerDirection);
    return true;
}

bool AiCharacterController::IsCarInBox(const glm::vec2& boxCenter, int halfSizeX, int halfSizeY) const
{
    const glm::vec2 boxExtents (Convert::PixelsToMeters(halfSizeX), Convert::PixelsToMeters(halfSizeY));
    return mCharacter->GetCarInBox(boxCenter, boxExtents, mTargetCar) != nullptr;
}

bool AiCharacterController::TryJumpOverCar(Vehicle* carObject)
{
    const bool isRunning = mRunToTarget || mIsCrossingRoad || (mHasWalkTarget && (mWalkSpeed >= JogSpeed));
    if (!isRunning || mCharacter->IsHumanPlayerCharacter() || (carObject->mCarInfo->mDimensions.y >= gGameParams.mCarHeightSlideUnderThreshold))
        return false;

    // character jumps from right side of car only
    const float sideAngle = GetCarSideAngle(carObject);
    if ((sideAngle < JumpMinSideAngle) || (sideAngle > JumpMaxSideAngle))
        return false;

    const cxx::angle_t jumpDirection = carObject->mTransform.mOrientation - cxx::angle_t::from_degrees(90.0f);
    if (GetCarAhead(jumpDirection) != carObject)
        return false;

    const glm::vec2 boxExtents (Convert::PixelsToMeters(JumpFreeCarBoxHalfSize));
    if (mCharacter->GetCarInBox(GetPositionAhead(jumpDirection, JumpFreeCarDistance), boxExtents, carObject))
        return false;

    const eGroundType groundType = GetBlockAhead(jumpDirection, JumpFreeGroundDistance)->mGroundType;
    if ((groundType == eGroundType_Building) || (groundType == eGroundType_Air))
        return false;

    mCharacter->SetOrientation(jumpDirection);
    GoToDirection(jumpDirection);
    mCtlState.mJump = true;
    return true;
}

bool AiCharacterController::IsFenceAhead(cxx::angle_t direction) const
{
    const int layer = GameMapManager::GetLayerAtPosition(mCharacter->mTransform.mPosition);
    const glm::vec2 fenceExtents (Convert::PixelsToMeters(FenceBoxHalfSize));
    const glm::vec2 slopeSideExtents (Convert::PixelsToMeters(SlopeSideBoxHalfSize));
    return gGameMap.IsFenceInBox(GetPositionAhead(direction, FenceBoxHalfSize), fenceExtents, layer) ||
        gGameMap.IsSlopeSideInBox(GetPositionAhead(direction, SlopeSideBoxHalfSize), slopeSideExtents, layer, true);
}

bool AiCharacterController::IsWayFree(cxx::angle_t direction, int distance, int boxHalfSize, int maxDrop) const
{
    if (IsFenceAhead(direction))
        return false;

    const bool isOnRoof = IsOnRoof();
    const int layer = GetNavigationLayer();
    const glm::vec2 boxCenter = GetPositionAhead(direction, distance);
    const glm::vec2 boxExtents (Convert::PixelsToMeters(boxHalfSize));
    for (const glm::vec2& corner: {glm::vec2(-1, -1), glm::vec2(1, -1), glm::vec2(1, 1), glm::vec2(-1, 1)})
    {
        const glm::ivec2 mapBlock = Convert::MetersToMapUnits(boxCenter + corner * boxExtents);
        eGroundType groundType = eGroundType_Air;
        for (int idrop = 0; (idrop <= maxDrop) && (groundType == eGroundType_Air); ++idrop)
        {
            groundType = gGameMap.GetBlockInfo(mapBlock, layer - idrop)->mGroundType;
        }
        // character on roof can walk on it, higher building is a wall
        const bool isWall = (groundType == eGroundType_Building) && (!isOnRoof || gGameMap.IsBuildingInBox(boxCenter, boxExtents, layer + 1));
        if (isWall || (groundType == eGroundType_Air))
            return false;
    }
    return true;
}

bool AiCharacterController::IsSentWayFree(cxx::angle_t direction) const
{
    if (IsFenceAhead(direction))
        return false;

    const int layer = GameMapManager::GetLayerAtPosition(mCharacter->mTransform.mPosition);
    const glm::vec2 boxExtents (Convert::PixelsToMeters(SentBlockedDistance));
    return !gGameMap.IsBuildingInBox(GetPositionAhead(direction, SentBlockedDistance), boxExtents, layer);
}

bool AiCharacterController::IsWideWayFree(cxx::angle_t direction) const
{
    const int layer = (int) Convert::MetersToMapUnits(mCharacter->mTransform.mPosition.y);
    const glm::vec2 fenceExtents (Convert::PixelsToMeters(WideWayFenceBoxHalfSize));
    return IsWayFree(direction, WideWayDistance, WideWayBoxHalfSize, 0) &&
        !gGameMap.IsFenceInBox(GetPositionAhead(direction, WideWayFenceDistance), fenceExtents, layer);
}

bool AiCharacterController::IsSentToPoint() const
{
    return (mAiMode == ePedestrianAiMode_RunToPoint) && !mCharacter->IsHumanPlayerCharacter();
}

void AiCharacterController::StartWandering()
{
    mAiMode = ePedestrianAiMode_Wandering;
    mFollowPedestrian.reset();
    mRunToTarget = false;

    mLastPosition = mCharacter->mTransform.GetPosition2();
    mMoveTicks.Reset();
    mStuckTicks = 0;
    mTurnTicks = 0;
    mEdgeTurnAngle = 0.0f;
    mHasWalkTarget = false;
    mWalkTicks = 0;
    mWalkSpeed = NormalWalkSpeed;
    mNextWalkSpeed = NormalWalkSpeed;
    mIsWaitingAtRoad = false;
    mIsCrossingRoad = false;

    mCtlState.Clear();
    GoToDirection(mCharacter->mTransform.mOrientation);
}

void AiCharacterController::StartDrivingCar()
{
    mAiMode = ePedestrianAiMode_DrivingCar;
    mFollowPedestrian.reset();

    mCtlState.Clear();
    mTrafficDriver.Start(mCharacter->mCurrentCar);
}

void AiCharacterController::UpdateSlideOverCar()
{
    mMoveTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mMoveTicks.NextTick())
    {
        const cxx::angle_t direction = mCharacter->mTransform.mOrientation;
        if (!IsWayFree(direction, BlockedDistance, BlockedBoxHalfSize, BlockedMaxDrop))
        {
            GoToDirection(direction + cxx::angle_t::from_degrees(BlockedSlideTurnAngle));
        }
    }
}

void AiCharacterController::OnCarShot(Pedestrian* shooter)
{
    mDangerPedestrian = shooter;
}

void AiCharacterController::DriveToBlock(const glm::ivec3& mapBlock, int maxSpeed)
{
    if (mAiMode != ePedestrianAiMode_DrivingCar)
    {
        StartDrivingCar();
    }
    mTrafficDriver.SetRoute(mapBlock, maxSpeed);
}

void AiCharacterController::HuntPedestrian(Pedestrian* target, int maxSpeed)
{
    StartDrivingCar();
    mTrafficDriver.SetHuntTarget(target, maxSpeed);
}

bool AiCharacterController::IsGivingWay() const
{
    return (mAiMode == ePedestrianAiMode_DrivingCar) && mTrafficDriver.IsGivingWay();
}

bool AiCharacterController::IsOnRoute() const
{
    return (mAiMode == ePedestrianAiMode_DrivingCar) && mTrafficDriver.IsOnRoute();
}

const glm::ivec3* AiCharacterController::GetRouteTarget() const
{
    return (mAiMode == ePedestrianAiMode_DrivingCar) ? mTrafficDriver.GetRouteTarget() : nullptr;
}

bool AiCharacterController::HasDriveOrder() const
{
    return (mAiMode == ePedestrianAiMode_DrivingCar) && mTrafficDriver.HasOrder();
}

void AiCharacterController::UpdateDrivingCar()
{
    if (!mCharacter->IsCarDriver())
    {
        // driver who gets out runs only on road, driver who is pulled out always runs
        if (mCharacter->IsEnteringOrExitingCar())
        {
            StartWandering();
        }
        else
        {
            StartPanic();
        }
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
    mWalkSpeed = NormalWalkSpeed;
    mIsWaitingAtRoad = false;
    mIsCrossingRoad = false;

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

    mMoveTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mMoveTicks.NextTick())
    {
        const glm::vec2 toTarget = mFollowPedestrian->mTransform.GetPosition2() - mCharacter->mTransform.GetPosition2();
        const cxx::angle_t direction = GetTargetDirection();
        const float followSpeed = GetFollowSpeed(toTarget);
        if ((followSpeed == 0.0f) || (mFollowPedestrian->mCurrentCar && (GetCarAhead(direction) == mFollowPedestrian->mCurrentCar)))
        {
            mCtlState.Clear();
            mIsFollowBlocked = false;
            continue;
        }

        mRunToTarget = followSpeed >= Convert::PixelsPerTickToMetersPerSecond((float) JogSpeed);
        mCtlState.mMoveSpeed = followSpeed;
        UpdateFollowTick(toTarget, direction);
    }
}

float AiCharacterController::GetFollowSpeed(const glm::vec2& toTarget) const
{
    const bool isHumanTarget = mFollowPedestrian->IsHumanPlayerCharacter();
    const int distancePx = Convert::MetersToPixels(isHumanTarget ? std::max(std::fabs(toTarget.x), std::fabs(toTarget.y)) : glm::length(toTarget));
    if (distancePx > (isHumanTarget ? FollowHumanSameSpeedDistance : FollowSameSpeedDistance))
        return gGameParams.mPedestrianRunSpeed;

    const float targetSpeed = std::min(mFollowPedestrian->GetMoveSpeed(), gGameParams.mPedestrianRunSpeed);
    const bool isTargetMoving = targetSpeed > 0.0f;
    if ((distancePx < FollowStopDistance) || (!isHumanTarget && !isTargetMoving && (distancePx < FollowSlowDistance)))
        return 0.0f;

    const int walkSpeed = isHumanTarget ? FastWalkSpeed : NormalWalkSpeed;
    const float followSpeed = isTargetMoving ? targetSpeed : Convert::PixelsPerTickToMetersPerSecond((float) walkSpeed);
    return (distancePx < FollowSlowDistance) ? followSpeed * FollowSlowFactor : followSpeed;
}

cxx::angle_t AiCharacterController::GetSideDirection(const glm::vec2& toTarget) const
{
    const glm::vec2 heading = mCharacter->mTransform.GetDirectionVector();
    const bool isHeadingAlongX = std::fabs(heading.x) > std::fabs(heading.y);
    const glm::vec2 side = isHeadingAlongX ? glm::vec2(0.0f, toTarget.y) : glm::vec2(toTarget.x, 0.0f);
    return cxx::angle_t::from_radians(::atan2f(side.y, side.x));
}

void AiCharacterController::UpdateFollowTick(const glm::vec2& toTarget, cxx::angle_t direction)
{
    if (!mCtlState.mRotateToDesiredAngle) // character stood still
    {
        mStuckTicks = 0;
        GoToDirection(mCharacter->mTransform.mOrientation);
    }

    if (!mIsFollowBlocked)
    {
        const int distance = Convert::MetersToPixels(glm::length(toTarget));
        const bool canTurn = !TryGoAroundCar(direction, distance) && CanTurnTo(direction);
        GoToDirection(canTurn ? direction : mCtlState.mDesiredRotationAngle);
    }
    else if (++mTurnTicks == BlockedFollowTurnTicks)
    {
        mTurnTicks = 0;

        const cxx::angle_t sideDirection = GetSideDirection(toTarget);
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
    StopAtEdge();
}

void AiCharacterController::ArrestPedestrian(Pedestrian* target)
{
    PedestrianAttackParams attackParams {};
    attackParams.mIsChase = true;
    AttackTarget(target, attackParams);
    mAiMode = ePedestrianAiMode_Arrest;
    mFollowPedestrian = target;
    mCtlState.mHandBrake = true;
}

void AiCharacterController::DelayShot()
{
    mShootDelayTicks = ArrestShootDelayTicks;
}

void AiCharacterController::UpdateArrest()
{
    if (mCharacter->IsCarPassenger())
    {
        mCharacter->LeaveCar();
        return;
    }

    if (!mCharacter->IsIdle())
        return;

    if (!mFollowPedestrian || mFollowPedestrian->IsDeadOrArrested())
    {
        mCtlState.Clear();
        return;
    }

    const Vehicle* targetCar = mFollowPedestrian->mCurrentCar;
    mWalkTarget = targetCar ? targetCar->GetEnterPosition(mFollowPedestrian->mCurrentSeat) : mFollowPedestrian->mTransform.GetPosition2();

    const int distance = GetWalkTargetDistance();
    const float heightDifference = std::fabs(mFollowPedestrian->mTransform.mPosition.y - mCharacter->mTransform.mPosition.y);
    const bool canReach = (distance <= (targetCar ? EnterCarDistance : ArrestDistance)) &&
        (heightDifference < Convert::PixelsToMeters(ArrestHeight));
    const bool isCarClosed = targetCar && (targetCar->IsLocked() || (targetCar->GetSpeedPixels() >= ArrestCarSpeed));
    if (canReach && !isCarClosed && mFollowPedestrian->Arrest())
    {
        gPolice.PlayVoice(mCharacter, SfxVoice_PoliceArrest);
        mCtlState.Clear();
        return;
    }

    if (distance < ArrestShootDistance)
    {
        DelayShot();
    }

    const bool canShoot = (targetCar == nullptr) && (mCharacter->GetWeapon().mWeaponID != eWeapon_Fists);
    mMoveTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mMoveTicks.NextTick())
    {
        if (canShoot && !mIsFollowBlocked)
        {
            UpdateShooting(false);
        }
        if (!mCtlState.mShoot)
        {
            UpdateFollowTick(mWalkTarget - mCharacter->mTransform.GetPosition2(), GetTargetDirection());
        }
    }

    int runSpeed = ArrestRunSpeed;
    if (targetCar == nullptr)
    {
        runSpeed += (distance > ArrestFarDistance) ? 1 : 0;
        runSpeed -= (distance < ArrestNearDistance) ? 1 : 0;
    }
    mCtlState.mMoveSpeed = Convert::PixelsPerTickToMetersPerSecond((float) runSpeed);
}

void AiCharacterController::EnterCar(Vehicle* car, eCarSeat carSeat)
{
    RunToPoint(mCharacter->mTransform.GetPosition2());
    mAiMode = ePedestrianAiMode_EnteringCar;
    mEnterCar = car;
    mEnterCarSeat = carSeat;
}

void AiCharacterController::UpdateEnteringCar()
{
    if (mCharacter->IsCarPassenger())
    {
        WaitInCar();
        return;
    }

    if (!mCharacter->IsIdle())
        return;

    if (!mEnterCar || mEnterCar->IsWrecked())
    {
        StandStill();
        return;
    }

    mWalkTarget = mEnterCar->GetEnterPosition(mEnterCarSeat);
    if (GetWalkTargetDistance() <= EnterCarDistance)
    {
        mCtlState.Clear();
        mCharacter->EnterCar(mEnterCar, mEnterCarSeat);
        return;
    }

    UpdateRunToPoint();
}

void AiCharacterController::WaitInCar()
{
    mAiMode = ePedestrianAiMode_WaitingInCar;
    mFollowPedestrian.reset();

    mCtlState.Clear();
    mCtlState.mHandBrake = true;
}

void AiCharacterController::StandStill()
{
    mAiMode = ePedestrianAiMode_Standing;
    mFollowPedestrian.reset();

    mCtlState.Clear();
}

void AiCharacterController::RunToPoint(const glm::vec2& point, Vehicle* targetCar)
{
    mAiMode = ePedestrianAiMode_RunToPoint;
    mFollowPedestrian.reset();
    mWalkTarget = point;
    mTargetCar = targetCar;
    mRunToTarget = true;

    mLastPosition = mCharacter->mTransform.GetPosition2();
    mMoveTicks.Reset();
    mStuckTicks = 0;
    mTurnTicks = 0;
    mCarSide = 0;
    mIsFollowBlocked = false;
    mKeepDirectionTicks = 0;
    mWalkSpeed = NormalWalkSpeed;
    mIsWaitingAtRoad = false;
    mIsCrossingRoad = false;

    mCtlState.Clear();
    GoToDirection(mCharacter->mTransform.mOrientation);
}

void AiCharacterController::UpdateSentTick(const glm::vec2& toTarget, cxx::angle_t direction)
{
    const int slopeType = GetSlopeType();
    const bool isOnSlope = slopeType && !IsOnRoad() && !IsCarInBox(mCharacter->mTransform.GetPosition2(), SlopeCarDistance, SlopeCarDistance);
    if (isOnSlope)
    {
        GoToDirection(GetSlopeDirection(slopeType, mCtlState.mDesiredRotationAngle));
    }

    const bool isBlocked = mIsFollowBlocked || (mKeepDirectionTicks > 0);
    const bool isTurnTick = (mTurnTicks == (isBlocked ? BlockedFollowTurnTicks : SlopeTurnTicks));
    mTurnTicks = isTurnTick ? 1 : (mTurnTicks + 1);
    if (mTurnTicks > BlockedFollowTurnTicks)
    {
        mTurnTicks = 0;
    }

    const cxx::angle_t sideDirection = GetSideDirection(toTarget);
    if (!isBlocked)
    {
        if (!isOnSlope || isTurnTick)
        {
            TurnToPoint(toTarget, direction);
        }
    }
    else if (isTurnTick && CanTurnTo(sideDirection))
    {
        GoToDirection(sideDirection);
        mIsFollowBlocked = false;
        mKeepDirectionTicks = SideWalkTicks;
    }
    else if (mKeepDirectionTicks > 0)
    {
        --mKeepDirectionTicks;
    }

    if (TurnAtObstacle())
    {
        mIsFollowBlocked = true;
    }
    mCharacter->SetOrientation(mCtlState.mDesiredRotationAngle); // no step in old direction
    StopAtEdge();
}

void AiCharacterController::TurnToPoint(const glm::vec2& toTarget, cxx::angle_t direction)
{
    const cxx::angle_t heading = mCtlState.mDesiredRotationAngle;
    const float keepAxisDistance = Convert::PixelsToMeters(KeepAxisDistance);
    const bool isNearX = std::fabs(toTarget.x) < keepAxisDistance;
    const bool isNearY = std::fabs(toTarget.y) < keepAxisDistance;
    const bool isOnTargetAxis = Convert::OrientationToFix16(heading) == Convert::OrientationToFix16(GetNearestAxis(direction));
    if ((isNearX && isNearY) || ((isNearX || isNearY) && isOnTargetAxis))
        return;

    if (TryGoAroundCar(direction, Convert::MetersToPixels(glm::length(toTarget))) || !CanTurnTo(direction))
        return;

    const cxx::angle_t halfTurn = cxx::angle_t::from_degrees(45.0f);
    if (!IsWideWayFree(heading + halfTurn))
        return;

    if (IsWideWayFree(heading - halfTurn) && IsWideWayFree(direction))
    {
        GoToDirection(direction);
    }
    else
    {
        mKeepDirectionTicks = NarrowWayTicks;
    }
}

void AiCharacterController::UpdateRunToPoint()
{
    mMoveTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mMoveTicks.NextTick())
    {
        const glm::vec2 toTarget = mWalkTarget - mCharacter->mTransform.GetPosition2();
        if (IsSentToPoint())
        {
            UpdateSentTick(toTarget, GetTargetDirection());
        }
        else
        {
            UpdateFollowTick(toTarget, GetTargetDirection());
        }
    }
}

void AiCharacterController::AttackTarget(GameObject* target, const PedestrianAttackParams& attackParams)
{
    RunToPoint(mCharacter->mTransform.GetPosition2());
    mAiMode = ePedestrianAiMode_Attack;
    mAttackTarget = target;
    mAttackParams = attackParams;
    mBurstShots = 0;
}

void AiCharacterController::UpdateAttack()
{
    const Pedestrian* targetPedestrian = ToPedestrian(mAttackTarget);
    if (!mAttackTarget || (targetPedestrian && targetPedestrian->IsDead()))
    {
        mCtlState.Clear();
        return;
    }

    mMoveTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mMoveTicks.NextTick())
    {
        UpdateAttackTick(targetPedestrian);
    }
}

void AiCharacterController::UpdateAttackTick(const Pedestrian* targetPedestrian)
{
    const bool isCarTarget = (targetPedestrian == nullptr) || targetPedestrian->mCurrentCar;
    if (!mIsFollowBlocked)
    {
        UpdateShooting(isCarTarget);
    }
    if (mCtlState.mShoot || !mAttackParams.mIsChase)
        return;

    mWalkTarget = mAttackTarget->mTransform.GetPosition2();
    const int distance = GetWalkTargetDistance();
    const int pedestrianDistance = isCarTarget ? AttackDriverDistance : AttackDistance;
    if (distance <= (targetPedestrian ? pedestrianDistance : AttackCarDistance))
    {
        mCtlState.Clear();
        mIsFollowBlocked = false;
        return;
    }

    mRunToTarget = isCarTarget || targetPedestrian->IsRunning() || (distance > AttackRunDistance);
    UpdateFollowTick(mWalkTarget - mCharacter->mTransform.GetPosition2(), GetTargetDirection());
}

void AiCharacterController::UpdateShooting(bool isCarTarget)
{
    const bool isChase = mAttackParams.mIsChase;
    const Weapon& weapon = mCharacter->GetWeapon();
    if (mCtlState.mShoot)
    {
        if (weapon.mLastFireTime == mLastShotTime)
            return;

        mCtlState.mShoot = false;
        mShootDelayTicks = isChase ? ChaseShootDelayTicks : StandShootDelayTicks;
        if (weapon.mWeaponID == eWeapon_Machinegun)
        {
            mBurstShots = (mBurstShots % (isChase ? ChaseBurstShots : StandBurstShots)) + 1;
            mShootDelayTicks = (mBurstShots <= FastBurstShots) ? 0 : BurstShootDelayTicks;
        }
    }

    const glm::vec2 position = mCharacter->mTransform.GetPosition2();
    if (mAttackTarget->IsPedestrianClass() && !gCarnageGame.IsWithinPlayerView(position, false))
    {
        mShootDelayTicks = isChase ? StandShootDelayTicks : 0;
        return;
    }

    if (mShootDelayTicks > 0)
    {
        --mShootDelayTicks;
        return;
    }

    glm::vec2 toTarget = mAttackTarget->mTransform.GetPosition2() - position;
    const int distance = Convert::MetersToPixels(glm::length(toTarget));
    const bool isBadShot = !isCarTarget && (gCarnageGame.mGameRand.generate_int(mAttackParams.mMissedShots) > 0);
    if (isBadShot && (distance > ExactShotDistance))
    {
        const int missDistance = (distance > AttackRunDistance) ? mAttackParams.mMissDistance : (mAttackParams.mMissDistance / 2);
        const bool isOtherSide = !isChase && (gCarnageGame.mGameRand.generate_int(1) == 0);
        toTarget += glm::normalize(glm::vec2(-toTarget.y, toTarget.x)) * Convert::PixelsToMeters(isOtherSide ? -missDistance : missDistance);
    }

    const cxx::angle_t direction = cxx::angle_t::from_radians(::atan2f(toTarget.y, toTarget.x));
    if (isChase && IsCarInBox(GetPositionAhead(direction, CarBoxDistance), ShootCarBoxHalfSize, ShootCarBoxHalfSize))
    {
        mShootDelayTicks = BlockedShootDelayTicks;
        return;
    }

    mCtlState.Clear();
    mCtlState.mShoot = true;
    mLastShotTime = weapon.mLastFireTime;
    mCharacter->SetOrientation(direction);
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
    // human character on foot must touch the box around the character on same level
    if (humanCharacter == nullptr || !humanCharacter->IsHumanPlayerCharacter() || humanCharacter->mCurrentCar || humanCharacter->IsDead())
        return false;

    float maxSignDistance = Convert::MapUnitsToMeters(0.5f);
    glm::vec3 offset = glm::abs(humanCharacter->mTransform.mPosition - mCharacter->mTransform.mPosition);
    return (offset.x <= maxSignDistance) && (offset.z <= maxSignDistance) && (offset.y < gGameParams.mObjectsCollisionHeight);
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
