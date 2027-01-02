#include "stdafx.h"
#include "AiTrafficDriver.h"
#include "Vehicle.h"
#include "PhysicsBody.h"
#include "GameMapManager.h"
#include "GameMapHelpers.h"
#include "TimeManager.h"
#include "PhysicsManager.h"
#include "Pedestrian.h"
#include "GameObjectHelpers.h"
#include "TrafficLights.h"
#include "TrafficManager.h"
#include "CarnageGame.h"
#include "AiCharacterController.h"
#include "AiManager.h"
#include <climits>

//////////////////////////// HERE BE DRAGONS ////////////////////////////

// road direction bits of map block
enum
{
    RoadDirection_North = BIT(0),
    RoadDirection_South = BIT(1),
    RoadDirection_West = BIT(2),
    RoadDirection_East = BIT(3),
};

static const int TrafficSpeedLimit = 15; // pixels per tick, each car adds its own bonus
static const int TrafficTurnSpeed = 6; // pixels per tick
static const int TrafficTurnStep = 32; // steer angle in turn, 11.25 degrees
static const int LaneCenter = 31; // pixel in block where car drives
static const int LaneShift = 3; // pixels, lane tolerance and shift step
static const int RoadReturnShift = 8; // pixels, lane tolerance and shift step when car goes back to road
static const int LaneSideTest = 26; // pixels from car center to side, block there must allow shift
static const int SpeedFractionSteps = 16; // acceleration is in 1/16 pixel per tick
static const int SpeedChangeTicks = 4; // speed changes once in this many ticks
static const int MaxLookAhead = 3; // blocks
static const int BusLookAhead = 8; // pixels, bus tests road further ahead
static const int NoControlDamage = 98; // car with more damage does not speed up or steer
static const int SirenLightBlocks = 5; // car with siren stops traffic at lights this far ahead
static const int LongCarLightAhead = 32; // pixels, car with longer half length tests traffic light this much further ahead
static const int JunctionMaxSpeed = 8; // pixels per tick, max speed while car stops at junction
static const int GiveWayBrakeSpeed = 10; // pixels per tick, faster car brakes at give-way line
static const int JunctionStopSpeed = 4; // pixels per tick, slower car that waits at junction stops at once
static const int JunctionSearchBlocks = 10; // blocks behind new car where it finds junction that it passed
static const int GiveWayLids[] = {77, 81, 82};
static const int CrossLaneBlocks = 4; // blocks ahead and to side that car tests at give-way line
static const int MergeAheadBlocks = 3; // blocks ahead where car finds lane that it turns into
static const int MergeLaneBlocks = 5; // blocks of that lane that car tests
static const int BrakeFastSpeed = 20; // pixels per tick, braking car above this speed slows down twice as fast
static const int HornTicks = 40; // honk length
static const int RouteStartRadius = 3; // blocks, car can start off road
static const int RouteMaxStep = 2; // blocks
static const float RouteMaxHeightStep = 0.3f; // blocks, roads with larger height difference are not connected
static const int RouteLaneChangeCost = 5; // blocks
static const int RouteTurnCost = 3; // blocks
static const int RouteForcedTurnCost = 7; // blocks
static const int RouteStopTicks = 4; // car slows down before last block, wall can be close behind it
static const int RouteLostDistance = 320; // pixels
static const int RouteMaxTurnAngle = 170; // 60 degrees
static const float PassLongCarMinDot = 0.7f; // between directions of long car and other car
static const int QueueJumpBlocks = 10; // car in queue finds free place this far ahead
static const int HuntStepsCount = 3; // blocks that hunter plans ahead
static const int HuntNearDistance = 3; // blocks, car drives straight to near target
static const int HuntOnFootSpeed = 7; // pixels per tick, max speed when target is on foot
static const int HuntTurnSpeed = 5; // pixels per tick, faster hunter brakes at start of junction turn
static const int HuntTurnBrakeStep = 2; // pixels per tick
static const int HuntSpeedBonus = 11; // pixels per tick, car is this much faster than car of target
static const int HuntModelCarAcceleration = 3; // pixels per tick
static const int HuntModelCarSpeedLoss = 20; // pixels per tick, difference from max speed of model car
static const int HuntExplosionTicks = 30;
static const int PursuitRouteDistance = 15; // blocks, police car finds route to farther target
static const int PursuitNearDistance = 5; // blocks, police car drives slower when target is nearer
static const int PursuitStopSpeed = 4; // pixels per tick, police car stops near slower target
static const int PursuitBrakeStep = 2; // pixels per tick
static const int PursuitSpeedBonus = 10; // pixels per tick, police car is this much faster than car of target
static const int SirenHornBlocks = 2; // police car plays second siren when obstacle is this near
static const int SirenMinLookAhead = 5; // blocks
static const int SirenMaxLookAhead = 10; // blocks
static const int SirenFollowSpeed = 5; // pixels per tick, faster police car ignores cars ahead that are not slower
static const int BlockedRoadHonkChance = 49; // percent
static const int BlockedRoadShoutChance = 25; // percent

                                              // one character is one tick, horn sounds at #
static const char* const HornPatterns[] =
{
    "###############################.........",
    "#....####....####....##########.........",
    "#.............#################.........",
    "###...#####....################.........",
    "..###################...#######.........",
    "###############.....###########.........",
    "..######....####...############.........",
    ".#############..........................",
    "###..#######............................",
    "####...###..########..###...............",
};

// difference of directions
static int GetDirectionDistance(int directionA, int directionB)
{
    return std::abs(Convert::WrapFix16(directionA - directionB + FIX16_HALF_TURN) - FIX16_HALF_TURN);
}

static int GetSideDirection(int direction, bool isRight)
{
    return direction + (isRight ? -FIX16_QUARTER_TURN : FIX16_QUARTER_TURN);
}

static glm::ivec2 GetMiddle(const glm::ivec2& front, const glm::ivec2& rear)
{
    return front - ((front - rear) >> 1);
}

static glm::ivec2 GetMapBlock(const glm::ivec2& position)
{
    return {Convert::FixedToBlocks(position.x), Convert::FixedToBlocks(position.y)};
}

static int GetRoadDirections(const MapBlockInfo* mapBlock)
{
    return (mapBlock->mUpDirection ? RoadDirection_North : 0) |
        (mapBlock->mDownDirection ? RoadDirection_South : 0) |
        (mapBlock->mLeftDirection ? RoadDirection_West : 0) |
        (mapBlock->mRightDirection ? RoadDirection_East : 0);
}

static int GetRoadDirections(const glm::ivec3& mapBlock)
{
    return gGameMap.IsInsideMap(mapBlock) ? GetRoadDirections(gGameMap.GetBlockInfo(mapBlock)) : 0;
}

static int GetCompass(int direction)
{
    switch (Convert::SnapFix16ToAxis(direction))
    {
    case FIX16_EAST: return RoadDirection_East;
    case FIX16_NORTH: return RoadDirection_North;
    case FIX16_WEST: return RoadDirection_West;
    }
    return RoadDirection_South;
}

static glm::ivec2 GetCompassVector(int compass)
{
    switch (compass)
    {
    case RoadDirection_North: return {0, -1};
    case RoadDirection_South: return {0, 1};
    case RoadDirection_West: return {-1, 0};
    case RoadDirection_East: return {1, 0};
    }
    return {0, 0};
}

static bool IsNorthOrSouth(int compass)
{
    return (compass == RoadDirection_North) || (compass == RoadDirection_South);
}

static int GetRightCompass(int compass)
{
    switch (compass)
    {
    case RoadDirection_North: return RoadDirection_East;
    case RoadDirection_East: return RoadDirection_South;
    case RoadDirection_South: return RoadDirection_West;
    case RoadDirection_West: return RoadDirection_North;
    }
    return 0;
}

static int GetLeftCompass(int compass)
{
    switch (compass)
    {
    case RoadDirection_North: return RoadDirection_West;
    case RoadDirection_West: return RoadDirection_South;
    case RoadDirection_South: return RoadDirection_East;
    case RoadDirection_East: return RoadDirection_North;
    }
    return 0;
}

static int GetOppositeCompass(int compass)
{
    return GetRightCompass(GetRightCompass(compass));
}

static int GetLayer(Vehicle* car)
{
    return (int) Convert::MetersToMapUnits(car->mTransform.mPosition.y);
}

static int GetLengthPixels(Vehicle* car)
{
    return Convert::MetersToPixels(car->mCarInfo->mDimensions.z);
}

static bool IsAlmostWrecked(Vehicle* car)
{
    return car->GetCurrentDamage() > NoControlDamage;
}

// first ground layer at or below given layer
static int GetGroundLayer(const glm::ivec2& mapBlock, int layer)
{
    layer = glm::clamp(layer, 1, MAP_LAYERS_COUNT - 1);
    while ((layer > 1) && (gGameMap.GetBlockInfo(mapBlock, layer)->mGroundType == eGroundType_Air))
    {
        --layer;
    }
    return layer;
}

// first ground layer at or below half block above car
static int GetGroundLayerAt(const glm::ivec2& position, Vehicle* car)
{
    return GetGroundLayer(GetMapBlock(position), (int) (Convert::MetersToMapUnits(car->mTransform.mPosition.y) + 0.5f));
}

static const MapBlockInfo* GetGroundBlockAt(const glm::ivec2& position, Vehicle* car)
{
    return gGameMap.GetBlockInfo(GetMapBlock(position), GetGroundLayerAt(position, car));
}

// lid of road surface is in block below ground block
static bool IsGiveWayLine(const glm::ivec2& mapBlock, int groundLayer)
{
    const int lid = gGameMap.GetBlockInfo(mapBlock, groundLayer - 1)->mFaces[eBlockFace_Lid];
    return std::find(std::begin(GiveWayLids), std::end(GiveWayLids), lid) != std::end(GiveWayLids);
}

static bool IsLaneBlock(const MapBlockInfo* blockInfo, int laneCompass)
{
    return (blockInfo->mGroundType == eGroundType_Road) && (GetRoadDirections(blockInfo) & laneCompass);
}

// @returns height of ground at side of block, map units
static float GetSideHeight(const glm::ivec3& mapBlock, const glm::ivec2& side)
{
    const glm::vec2 point = glm::vec2(side) * 0.5f + 0.5f;
    return mapBlock.z + GameMapHelpers::GetSlopeHeight(gGameMap.GetBlockInfo(mapBlock)->mSlopeType, point.x, point.y);
}

// @returns false when road does not go on
static bool GetNextRoadBlock(const glm::ivec3& mapBlock, int compass, glm::ivec3& nextBlock)
{
    const glm::ivec2 direction = GetCompassVector(compass);
    // last block of bridge slope can have no direction
    for (int distance = 1; distance <= RouteMaxStep; ++distance)
        // road can go one layer up or down on slope
        for (int layer: {mapBlock.z, mapBlock.z + 1, mapBlock.z - 1})
        {
            nextBlock = glm::ivec3(glm::ivec2(mapBlock) + direction * distance, layer);
            const int directions = GetRoadDirections(nextBlock);
            const bool isRoad = (distance == 1) ? (directions != 0) : (directions == compass);
            // other road can go under end of slope
            if (isRoad && (std::fabs(GetSideHeight(mapBlock, direction) - GetSideHeight(nextBlock, -direction)) < RouteMaxHeightStep))
                return true;
        }
    return false;
}

// other car or pedestrian on foot in box
static GameObject* FindObstacleInBox(Vehicle* car, const glm::vec2& center, const glm::vec2& extents, CollisionGroup collisionMask, bool isMovingCarsOnly = false)
{
    PhysicsQueryResult queryResult;
    gPhysics.QueryObjectsWithinBox(glm::vec3(center.x, car->mPhysicsBody->mPositionY, center.y), extents, queryResult, collisionMask);
    for (int icurr = 0; icurr < queryResult.mElementsCount; ++icurr)
    {
        GameObject* gameObject = queryResult.mElements[icurr].mPhysicsObject->mGameObject;
        if (Vehicle* otherCar = ToVehicle(gameObject))
        {
            if ((otherCar != car) && (!isMovingCarsOnly || (otherCar->GetSpeedPixels() != 0)))
                return gameObject;
        }
        else if (Pedestrian* pedestrian = ToPedestrian(gameObject))
        {
            if (!pedestrian->IsDead() && (pedestrian->mCurrentCar == nullptr))
                return gameObject;
        }
    }
    return nullptr;
}

static glm::vec2 GetBoxExtents(Vehicle* car, int compass)
{
    const glm::vec2 halfSize = glm::vec2(car->mCarInfo->mDimensions.x, car->mCarInfo->mDimensions.z) * 0.5f;
    return IsNorthOrSouth(compass) ? halfSize : glm::vec2(halfSize.y, halfSize.x);
}

static bool IsMovingCarInBlock(Vehicle* car, const glm::ivec2& mapBlock)
{
    const glm::vec2 center = Convert::MapUnitsToMeters(glm::vec2(mapBlock) + 0.5f);
    return FindObstacleInBox(car, center, glm::vec2(0.0f), CollisionGroup_Car, true) != nullptr;
}

//////////////////////////////////////////////////////////////////////////

struct RouteSearchNode
{
    glm::ivec3 mMapBlock;
    int mCompass;
    int mPrevNode;
};

struct RouteSearch
{
    struct BlockState
    {
        unsigned int mSearchId; // cost is valid only for current search
        int mCost;
    };

    std::vector<BlockState> mBlocks;
    std::vector<RouteSearchNode> mNodes;
    std::vector<std::pair<int, int>> mQueue; // heap of cost / node index
    unsigned int mSearchId = 0;
};

static RouteSearch gRouteSearch;

//////////////////////////////////////////////////////////////////////////

void AiTrafficDriver::Start(Vehicle* car)
{
    SetPositionFromCar(car);
    mFrontDirection = mHeading;
    mSteer = 0;
    mCompass = GetCompass(mHeading);
    mTurnStartCompass = mCompass;
    mTurnOffset = 0;
    mShiftMode = eShiftMode_None;
    mLaneShift = LaneShift;
    mStartBlock = GetMapBlock(mPosition);
    mSpeed = car->GetSpeedPixels();
    mSpeedFraction = 0;
    mSpeedTicks = 0;
    mIsBraking = false;
    mHornTicks = 0;
    mHornPattern = gCarnageGame.mGameRand.generate_int(CountOf(HornPatterns) - 1);
    mLookAhead = 0;
    mJunctionWait = eJunctionWait_None;
    mLastJunction = FindJunctionBehind(car);
    mHasRoute = false;
    mIsRouteEnd = false;
    mRouteMaxSpeed = 0;
    mRouteSteps.clear();
    mHuntTarget.reset();
    mHuntMaxSpeed = 0;
    mIsTurning = false;
    mHuntExplosionTicks = 0;
}

void AiTrafficDriver::SetRoute(const glm::ivec3& targetBlock, int maxSpeed)
{
    mHasRoute = true;
    mIsRouteEnd = false;
    mRouteTarget = targetBlock;
    mRouteTarget.z = GetGroundLayer(glm::ivec2(targetBlock), targetBlock.z);
    mRouteMaxSpeed = maxSpeed;
    mRouteSteps.clear();
}

bool AiTrafficDriver::FindRouteStart(Vehicle* car, glm::ivec3& startBlock) const
{
    const glm::ivec3 carBlock (GetMapBlock(mPosition), GetGroundLayerAt(mPosition, car));
    int bestCost = INT_MAX;
    for (int offsetY = -RouteStartRadius; offsetY <= RouteStartRadius; ++offsetY)
        for (int offsetX = -RouteStartRadius; offsetX <= RouteStartRadius; ++offsetX)
        {
            const glm::ivec3 roadBlock = carBlock + glm::ivec3(offsetX, offsetY, 0);
            const int directions = GetRoadDirections(roadBlock);
            // lane that goes same direction as car is better
            const int cost = offsetX * offsetX + offsetY * offsetY + ((directions & GetCompass(mHeading)) ? 0 : RouteStartRadius);
            if ((directions != 0) && (cost < bestCost))
            {
                bestCost = cost;
                startBlock = roadBlock;
            }
        }
    return bestCost != INT_MAX;
}

bool AiTrafficDriver::IsOnRoute() const
{
    return mHasRoute && !mIsRouteEnd && (mRouteSteps.size() != 1);
}

bool AiTrafficDriver::HasOrder() const
{
    return mHuntTarget || (mHasRoute && (mRouteMaxSpeed > 0));
}

void AiTrafficDriver::FindRoute(Vehicle* car)
{
    glm::ivec3 startBlock;
    if (!FindRouteStart(car, startBlock))
        return;

    RouteSearch& search = gRouteSearch;
    search.mBlocks.resize(MAP_LAYERS_COUNT * MAP_DIMENSIONS * MAP_DIMENSIONS);
    search.mNodes.clear();
    search.mQueue.clear();
    ++search.mSearchId;

    const std::greater<std::pair<int, int>> queueOrder;

    auto get_block_cost = [&](const glm::ivec3& mapBlock) -> int&
    {
        RouteSearch::BlockState& state = search.mBlocks[(mapBlock.z * MAP_DIMENSIONS + mapBlock.y) * MAP_DIMENSIONS + mapBlock.x];
        if (state.mSearchId != search.mSearchId)
        {
            state = {search.mSearchId, INT_MAX};
        }
        return state.mCost;
    };
    auto add_node = [&](const glm::ivec3& mapBlock, int compass, int prevNode, int cost)
    {
        int& blockCost = get_block_cost(mapBlock);
        if (cost < blockCost)
        {
            blockCost = cost;
            search.mQueue.emplace_back(cost, (int) search.mNodes.size());
            std::push_heap(search.mQueue.begin(), search.mQueue.end(), queueOrder);
            search.mNodes.push_back({mapBlock, compass, prevNode});
        }
    };

    add_node(startBlock, GetCompass(mHeading), -1, 0);

    // target can be off road, so route goes to nearest block that car can reach
    int lastNode = -1;
    int lastDistance = INT_MAX;
    while (!search.mQueue.empty() && (lastDistance > 0))
    {
        std::pop_heap(search.mQueue.begin(), search.mQueue.end(), queueOrder);
        const int cost = search.mQueue.back().first;
        const int inode = search.mQueue.back().second;
        search.mQueue.pop_back();

        const RouteSearchNode step = search.mNodes[inode]; // copy, nodes grow below
        const glm::ivec3 mapBlock = step.mMapBlock;
        if (cost > get_block_cost(mapBlock))
            continue;

        const glm::ivec3 toTarget = mRouteTarget - mapBlock;
        const int distance = toTarget.x * toTarget.x + toTarget.y * toTarget.y + toTarget.z * toTarget.z;
        if (distance < lastDistance)
        {
            lastNode = inode;
            lastDistance = distance;
        }

        const int directions = GetRoadDirections(mapBlock);
        for (int compass: {RoadDirection_North, RoadDirection_South, RoadDirection_West, RoadDirection_East})
        {
            glm::ivec3 nextBlock;
            if ((directions & compass) && GetNextRoadBlock(mapBlock, compass, nextBlock))
            {
                // car must turn at once on block that has no such direction
                const bool isForcedTurn = (GetRoadDirections(nextBlock) & compass) == 0;
                const int turnCost = isForcedTurn ? RouteForcedTurnCost : (compass != step.mCompass) ? RouteTurnCost : 0;
                add_node(nextBlock, compass, inode, cost + 1 + turnCost);
            }

            // car goes forward while it changes lane
            const glm::ivec3 sideBlock = mapBlock + glm::ivec3(GetCompassVector(compass) + GetCompassVector(directions), 0);
            const bool isSideLane = (compass == GetLeftCompass(directions)) || (compass == GetRightCompass(directions));
            if (isSideLane && (GetRoadDirections(sideBlock) == directions))
            {
                add_node(sideBlock, directions, inode, cost + RouteLaneChangeCost);
            }
        }
    }

    for (int inode = lastNode; inode != -1; inode = search.mNodes[inode].mPrevNode)
    {
        mRouteSteps.push_back({search.mNodes[inode].mMapBlock, search.mNodes[inode].mCompass});
    }
}

void AiTrafficDriver::FollowRoute(Vehicle* car)
{
    if (mRouteSteps.empty())
    {
        FindRoute(car);
    }

    if (mRouteSteps.empty())
    {
        ChooseTurn(car);
        return;
    }

    const glm::ivec2 front = mPosition + Convert::Fix16ToVector(mHeading) * (GetLengthPixels(car) / 2);
    while (!mRouteSteps.empty())
    {
        const RouteStep& step = mRouteSteps.back();
        const glm::ivec2 mapBlock (step.mMapBlock);
        const glm::ivec2 compassVector = GetCompassVector(step.mCompass);
        // front of car goes over each block, center of car stops in last block
        const bool isLastStep = mHasRoute && (mRouteSteps.size() == 1);
        const glm::ivec2 toBlock = (mapBlock * PIXELS_PER_MAP_UNIT + LaneCenter) * FIXED_ONE - (isLastStep ? mPosition : front);
        const int distance = Convert::FixedToPixels(toBlock.x * compassVector.x + toBlock.y * compassVector.y); // along road

        if ((distance < 0) || (isLastStep && (GetMapBlock(mPosition) == mapBlock)))
        {
            mRouteSteps.pop_back();
            continue;
        }

        if (isLastStep)
        {
            mSpeed = std::min(mSpeed, std::max(distance - LaneCenter, 0) / RouteStopTicks + 1);
        }

        // direction to near step can look like turn, so car only shifts to center of its lane
        const int axis = Convert::SnapFix16ToAxis(mHeading);
        const glm::ivec2 toLane = mapBlock - GetMapBlock(mPosition);
        const bool isInLane = (mCompass == step.mCompass) && ((IsNorthOrSouth(mCompass) ? toLane.x : toLane.y) == 0);
        if (isInLane && (GetCompass(mHeading) == mCompass) && (GetDirectionDistance(mHeading, axis) <= TrafficTurnStep))
        {
            mSteer = 0;
            mIsTurning = false;
            mFrontDirection = axis;
            UpdateShiftMode();
            return;
        }

        mCompass = step.mCompass;
        SteerTo(toBlock);
        if (Convert::FixedToPixels(std::max(std::abs(toBlock.x), std::abs(toBlock.y))) > RouteLostDistance)
        {
            mRouteSteps.clear();
        }
        return;
    }

    mIsRouteEnd = true;
    mSpeed = 0;
}

void AiTrafficDriver::SteerTo(const glm::ivec2& direction)
{
    mSteer = 0;
    mTurnOffset = 0;
    mShiftMode = eShiftMode_None;

    const int turnAngle = Convert::WrapFix16(Convert::VectorToFix16(direction) - mHeading + FIX16_HALF_TURN) - FIX16_HALF_TURN;
    mFrontDirection = Convert::WrapFix16(mHeading + glm::clamp(turnAngle, -RouteMaxTurnAngle, RouteMaxTurnAngle));
    const bool wasTurning = mIsTurning;
    mIsTurning = std::abs(turnAngle) > TrafficTurnStep;
    // hunter speeds up again in turn
    if (!mIsTurning || (mHuntTarget && wasTurning))
        return;

    const bool isMissionHunter = mHuntTarget && (mHuntMaxSpeed == 0);
    if (!isMissionHunter)
    {
        mSpeed = std::min(mSpeed, TrafficTurnSpeed);
    }
    else if (!mRouteSteps.empty() && (mSpeed > HuntTurnSpeed))
    {
        mSpeed -= HuntTurnBrakeStep;
    }
}

void AiTrafficDriver::SetHuntTarget(Pedestrian* target, int maxSpeed)
{
    mHuntTarget = target;
    mHuntMaxSpeed = maxSpeed;
}

void AiTrafficDriver::HuntTarget(Vehicle* car)
{
    const glm::ivec2 targetPosition = Convert::MetersToFixed(mHuntTarget->mTransform.GetPosition2());
    const glm::ivec2 targetBlock = GetMapBlock(targetPosition);
    const glm::ivec2 toTarget = glm::abs(targetBlock - GetMapBlock(mPosition));
    const int targetDistance = std::max(toTarget.x, toTarget.y);

    if (car->mExplodesAtTarget && ((targetDistance == 0) || (mHuntExplosionTicks > 0)) && (++mHuntExplosionTicks == HuntExplosionTicks))
    {
        car->SetCurrentDamage(car->GetMaxDamage());
    }

    UpdateHuntSpeed(car, targetDistance);
    if (mHuntMaxSpeed > 0)
    {
        UpdateSirenHorn(car);
    }

    if (targetDistance < HuntNearDistance)
    {
        mRouteSteps.clear();
        SteerTo(targetPosition - mPosition);
        return;
    }

    if ((mHuntMaxSpeed > 0) && (targetDistance >= PursuitRouteDistance))
    {
        // search of route is slow, so route to farther target stays longer
        const glm::ivec2 targetOffset = glm::abs(targetBlock - glm::ivec2(mRouteTarget));
        if (!mHasRoute || (std::max(targetOffset.x, targetOffset.y) > targetDistance / 4))
        {
            SetRoute(glm::ivec3(targetBlock, GameMapManager::GetLayerAtPosition(mHuntTarget->mTransform.mPosition)));
        }

        if (mIsRouteEnd)
        {
            mSpeed = 0;
        }
        else
        {
            FollowRoute(car);
        }
        return;
    }

    if (mHasRoute)
    {
        mHasRoute = false;
        mRouteSteps.clear();
    }

    glm::ivec3 startBlock;
    if (mRouteSteps.empty() && FindRouteStart(car, startBlock))
    {
        mRouteSteps.push_back({startBlock, GetCompass(mHeading)});
    }
    while (!mRouteSteps.empty() && (mRouteSteps.size() < HuntStepsCount))
    {
        mRouteSteps.insert(mRouteSteps.begin(), GetHuntStep(mRouteSteps.front(), targetBlock));
    }
    FollowRoute(car);
}

AiTrafficDriver::RouteStep AiTrafficDriver::GetHuntStep(const RouteStep& prevStep, const glm::ivec2& targetBlock) const
{
    const glm::ivec3& mapBlock = prevStep.mMapBlock;
    const glm::ivec2 toTarget = targetBlock - glm::ivec2(mapBlock);
    int nextCompass = prevStep.mCompass;
    int bestDistance = INT_MIN;
    for (int compass: {prevStep.mCompass, GetLeftCompass(prevStep.mCompass), GetRightCompass(prevStep.mCompass)})
    {
        const glm::ivec2 compassVector = GetCompassVector(compass);
        const int distance = toTarget.x * compassVector.x + toTarget.y * compassVector.y;
        if ((GetRoadDirections(mapBlock) & compass) && (distance > bestDistance))
        {
            bestDistance = distance;
            nextCompass = compass;
        }
    }

    glm::ivec3 nextBlock;
    if (!GetNextRoadBlock(mapBlock, nextCompass, nextBlock))
    {
        nextBlock = mapBlock + glm::ivec3(GetCompassVector(nextCompass), 0);
    }
    return {nextBlock, nextCompass};
}

void AiTrafficDriver::UpdateHuntSpeed(Vehicle* car, int targetDistance)
{
    if (IsAlmostWrecked(car))
    {
        mSpeed = std::max(mSpeed - 1, 0);
        return;
    }

    const Vehicle* targetCar = mHuntTarget->mCurrentCar;
    if (mHuntMaxSpeed > 0)
    {
        const int maxSpeed = GetPursuitSpeed(targetDistance);
        if (mSpeed > maxSpeed)
        {
            mSpeed = std::max(mSpeed - PursuitBrakeStep, maxSpeed);
        }
        else if (!car->IsInAir())
        {
            const bool isSeen = gCarnageGame.IsWithinPlayerView(car->mTransform.GetPosition2(), true);
            if (isSeen || mIsTurning)
            {
                SpeedUp(car, car->mCarInfo->mAcceleration, maxSpeed);
            }
            else
            {
                mSpeed = maxSpeed;
            }
        }
    }
    else if (targetCar == nullptr)
    {
        // car that stands does not start until target is in car
        if (mSpeed > HuntOnFootSpeed)
        {
            --mSpeed;
        }
    }
    else if (!car->IsInAir())
    {
        int maxSpeed = car->mCarInfo->mMaxSpeed;
        int acceleration = 1;
        if (car->IsModelCar())
        {
            maxSpeed -= HuntModelCarSpeedLoss;
            acceleration = HuntModelCarAcceleration;
        }
        else if (car->mCarInfo->mClassID != eVehicleClass_Motorcycle)
        {
            maxSpeed = std::min(maxSpeed, targetCar->GetSpeedPixels() + HuntSpeedBonus);
        }

        if (mSpeed < maxSpeed)
        {
            mSpeed += acceleration;
        }
    }

    // hunter hits only its target, car that explodes does not wait for other cars
    if (car->mExplodesAtTarget || mRouteSteps.empty())
        return;

    const int aheadDistance = std::min(GetLengthPixels(car) / 2 + mSpeed, PIXELS_PER_MAP_UNIT);
    if (Vehicle* aheadCar = ToVehicle(FindObstacleAhead(car, aheadDistance, CollisionGroup_Car)))
    {
        const int aheadSpeed = aheadCar->GetSpeedPixels();
        if (mHuntMaxSpeed > 0)
        {
            mSpeed = std::min(mSpeed, aheadSpeed);
            PassQueue(car, aheadCar);
        }
        else
        {
            mSpeed = aheadSpeed;
        }
    }
}

int AiTrafficDriver::GetPursuitSpeed(int targetDistance) const
{
    if (targetDistance >= PursuitNearDistance)
        return mHuntMaxSpeed;

    const Vehicle* targetCar = mHuntTarget->mCurrentCar;
    if (targetCar == nullptr)
        return 0;

    const int targetSpeed = targetCar->GetSpeedPixels();
    if ((targetDistance < HuntNearDistance) && (targetSpeed < PursuitStopSpeed))
        return 0;

    return std::min(mHuntMaxSpeed, targetSpeed + PursuitSpeedBonus);
}

void AiTrafficDriver::UpdateSirenHorn(Vehicle* car)
{
    if ((mSpeed == 0) || (GetRoadDirections(GetGroundBlockAt(mPosition, car)) == 0))
        return;

    const glm::ivec2 frontVector = Convert::Fix16ToVector(mFrontDirection);
    const int lookAhead = glm::clamp(mSpeed, SirenMinLookAhead, SirenMaxLookAhead);
    for (int distance = 1; distance < lookAhead; ++distance)
    {
        const int pixels = distance * PIXELS_PER_MAP_UNIT;
        if (GetRoadDirections(GetGroundBlockAt(mPosition + frontVector * pixels, car)) == 0)
            return;

        GameObject* obstacle = FindObstacleAhead(car, pixels);
        if (obstacle == nullptr)
            continue;

        int obstacleDistance = distance;
        if (Vehicle* aheadCar = ToVehicle(obstacle))
        {
            if (aheadCar == mHuntTarget->mCurrentCar)
                return;

            // physics can make car a little slower than its driver wants
            const int aheadSpeed = (int) std::lround(Convert::MetersPerSecondToPixelsPerTick(glm::length(aheadCar->mPhysicsBody->GetLinearVelocity())));
            const int aheadCompass = GetCompass(Convert::OrientationToFix16(aheadCar->mTransform.mOrientation));
            if (aheadCompass == GetOppositeCompass(mCompass))
            {
                obstacleDistance = (aheadSpeed > 0) ? (distance / 2 + 1) : distance;
            }
            else if ((mSpeed > SirenFollowSpeed) && (aheadSpeed >= mSpeed))
                continue;
        }
        car->SetSirenHorn(obstacleDistance <= SirenHornBlocks);
        return;
    }
}

void AiTrafficDriver::PassQueue(Vehicle* car, Vehicle* aheadCar)
{
    if ((mSpeed > 0) || !JumpToFreePlace(car))
    {
        PassCar(car, aheadCar);
    }
}

bool AiTrafficDriver::JumpToFreePlace(Vehicle* car)
{
    if (gCarnageGame.IsWithinPlayerView(car->mTransform.GetPosition2(), true))
        return false;

    bool isFound = false;
    glm::vec3 freePosition;
    const int lastStep = std::max((int) mRouteSteps.size() - QueueJumpBlocks, 0);
    for (int istep = (int) mRouteSteps.size() - 1; istep >= lastStep; --istep)
    {
        const RouteStep& step = mRouteSteps[istep];
        const glm::vec3 position = Convert::MapBlockToMeters(step.mMapBlock);
        const glm::vec2 center (position.x, position.z);
        if ((step.mCompass != mCompass) || gCarnageGame.IsWithinPlayerView(center, true))
            break;

        if (!FindObstacleInBox(car, center, GetBoxExtents(car, mCompass), CollisionGroup_Car))
        {
            freePosition = position;
            isFound = true;
        }
    }

    if (isFound)
    {
        freePosition.y = gGameMap.GetHeightAtPosition(freePosition);
        const int heading = Convert::VectorToFix16(GetCompassVector(mCompass) * (PIXELS_PER_MAP_UNIT * FIXED_ONE));
        car->SetTransform(freePosition, Convert::Fix16ToOrientation(heading));
        SetPositionFromCar(car);
        mFrontDirection = mHeading;
    }
    return isFound;
}

void AiTrafficDriver::PassCar(Vehicle* car, Vehicle* otherCar)
{
    if (otherCar->mIsMissionCar || otherCar->IsLongVehicle() || otherCar->IsSirenOn())
        return;

    AiCharacterController* otherController = AiManager::GetAiController(otherCar->GetCarDriver());
    if (otherCar->HasPassengers() && !otherController)
        return;

    if (gCarnageGame.IsWithinPlayerView(car->mTransform.GetPosition2(), true) || gCarnageGame.IsWithinPlayerView(otherCar->mTransform.GetPosition2(), true))
        return;

    // long car takes place of car in same lane only
    const Transform transform = car->mTransform;
    const Transform otherTransform = otherCar->mTransform;
    const glm::vec2 direction = transform.GetDirectionVector();
    const glm::vec2 otherDirection = otherTransform.GetDirectionVector();
    if (car->IsLongVehicle() && (glm::dot(direction, otherDirection) < PassLongCarMinDot))
        return;

    // front of first car and rear of last car stay where they are
    const float lengthOffset = (car->mCarInfo->mDimensions.z - otherCar->mCarInfo->mDimensions.z) * 0.5f;
    car->SetTransform(otherTransform.mPosition, otherTransform.mOrientation);
    car->SetPosition2(otherTransform.GetPosition2() - otherDirection * lengthOffset);
    otherCar->SetTransform(transform.mPosition, transform.mOrientation);
    otherCar->SetPosition2(transform.GetPosition2() - direction * lengthOffset);
    if (otherController)
    {
        otherController->StartDrivingCar();
    }
    SetPositionFromCar(car);
    mFrontDirection = mHeading;
}

void AiTrafficDriver::SetPositionFromCar(Vehicle* car)
{
    mPosition = Convert::MetersToFixed(car->mTransform.GetPosition2());
    mHeading = Convert::OrientationToFix16(car->mTransform.mOrientation);
    mPrevPosition = mPosition;
    mPrevHeading = mHeading;
    mTicks.Reset();
}

void AiTrafficDriver::UpdateHorn()
{
    mHornTicksCounter.AddTime(gTimeManager.mGameFrameDelta);
    while (mHornTicksCounter.NextTick())
    {
        mHornTicks = std::max(mHornTicks - 1, 0);
    }
}

bool AiTrafficDriver::IsGivingWay() const
{
    return mJunctionWait == eJunctionWait_GiveWay;
}

bool AiTrafficDriver::IsHornOn() const
{
    return (mHornTicks > 0) && (HornPatterns[mHornPattern][HornTicks - mHornTicks] == '#');
}

void AiTrafficDriver::UpdateFrame(Vehicle* car)
{
    UpdateHorn();

    // hit slows down mission car, but does not push it off its path
    if (car->IsOutOfControl() && car->mIsMissionCar && HasOrder())
    {
        car->mIsOutOfControl = false;
        mSpeed = car->mMapContact ? 0 : mSpeed / 2;
        mPosition = Convert::MetersToFixed(car->mTransform.GetPosition2());
        mPrevPosition = mPosition;
    }

    // take over driving when car stops after hit
    if (car->IsOutOfControl())
    {
        SetPositionFromCar(car);
        mSpeed = 0;
        return;
    }

    mTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mTicks.NextTick())
    {
        UpdateTick(car);
    }

    // prevent jittering
    const float tickFraction = mTicks.GetTickFraction();
    const glm::vec2 prevPosition = Convert::FixedToMeters(mPrevPosition);
    const glm::vec2 moveOffset = Convert::FixedToMeters(mPosition) - prevPosition;
    const glm::vec2 pathPosition = prevPosition + moveOffset * tickFraction;
    const glm::vec2 pathError = pathPosition - car->mPhysicsBody->GetPosition2();
    car->mPhysicsBody->SetLinearVelocity((moveOffset + pathError) * GTA_TICKS_PER_SECOND);

    // heading turns other way than angle
    const cxx::angle_t prevAngle = Convert::Fix16ToOrientation(mPrevHeading);
    const float turnDegrees = cxx::wrap_angle_neg_180((Convert::Fix16ToOrientation(mHeading) - prevAngle).to_degrees());
    const float pathDegrees = prevAngle.to_degrees() + turnDegrees * tickFraction;
    const float angleError = cxx::wrap_angle_neg_180(pathDegrees - car->mPhysicsBody->GetOrientation().to_degrees());
    car->mPhysicsBody->SetAngularVelocity(cxx::angle_t::from_degrees((turnDegrees + angleError) * GTA_TICKS_PER_SECOND));
}

void AiTrafficDriver::UpdateTick(Vehicle* car)
{
    mPrevPosition = mPosition;
    mPrevHeading = mHeading;

    if (car->IsSirenOn())
    {
        StopJunctionAhead(car);
    }

    if (mHuntTarget)
    {
        HuntTarget(car);
        MoveCar(car);
        return;
    }

    if (car->IsTrafficFlag() && !gCarnageGame.IsWithinPlayerView(car->mTransform.GetPosition2(), true))
        return;

    if (mIsRouteEnd)
        return;

    if (mHasRoute)
    {
        FollowRoute(car);
    }
    else
    {
        ChooseTurn(car);
    }
    UpdateSpeed(car, CheckRoadAhead(car));
    if (mHasRoute && (mSpeed == 0))
    {
        const int halfLength = std::min(GetLengthPixels(car) / 2, PIXELS_PER_MAP_UNIT);
        Vehicle* aheadCar = ToVehicle(FindObstacleAhead(car, halfLength, CollisionGroup_Car));
        if (aheadCar == nullptr)
        {
            aheadCar = ToVehicle(FindObstacleAhead(car, halfLength + PIXELS_PER_MAP_UNIT, CollisionGroup_Car));
        }
        if (aheadCar)
        {
            PassQueue(car, aheadCar);
        }
    }
    MoveCar(car);
}

void AiTrafficDriver::ChooseTurn(Vehicle* car)
{
    int aheadDistance = GetLengthPixels(car) / 4 + mSpeed;
    if (car->mCarInfo->mClassID == eVehicleClass_Bus)
    {
        aheadDistance += BusLookAhead;
    }
    const MapBlockInfo* aheadBlock = GetGroundBlockAt(mPosition + Convert::Fix16ToVector(mFrontDirection) * aheadDistance, car);
    const bool isBuildingAhead = (aheadBlock->mGroundType == eGroundType_Building);
    if (isBuildingAhead)
    {
        --mSpeed;
    }

    const MapBlockInfo* carBlock = GetGroundBlockAt(mPosition, car);
    const bool isOnRoad = (carBlock->mGroundType == eGroundType_Road);
    // car off road shifts to road at its side
    if (!isOnRoad)
    {
        const bool isRoadRight = (GetSideBlock(car, true)->mGroundType == eGroundType_Road);
        if (isRoadRight || (GetSideBlock(car, false)->mGroundType == eGroundType_Road))
        {
            mShiftMode = isRoadRight ? eShiftMode_RoadRight : eShiftMode_RoadLeft;
            mLaneShift = RoadReturnShift;
        }
    }

    if (isBuildingAhead || (mSteer != 0))
        return;

    // car in lane of opposite direction shifts right, car off road shifts left
    if (GetRoadDirections(carBlock) & GetOppositeCompass(mCompass))
    {
        mShiftMode = eShiftMode_RoadRight;
    }

    if (!isOnRoad)
    {
        mShiftMode = eShiftMode_RoadLeft;
    }

    const int aheadCompass = GetRoadDirections(aheadBlock);
    const int rightCompass = GetRightCompass(mCompass);
    int turnCompass = aheadCompass;
    if (aheadCompass & mCompass)
    {
        turnCompass = 0;
        if ((car->mObjectID & mCompass) && (aheadCompass & rightCompass))
        {
            const int layer = GetLayer(car);
            const glm::ivec2 rightBlock = GetMapBlock(mPosition) + GetCompassVector(rightCompass);
            const glm::ivec2 cornerBlock = rightBlock + GetCompassVector(mCompass);
            if ((GetRoadDirections(gGameMap.GetBlockInfo(rightBlock, layer)) == 0) &&
                (gGameMap.GetBlockInfo(cornerBlock, layer)->mGroundType == eGroundType_Road))
            {
                turnCompass = rightCompass;
            }
        }
    }

    const bool isRightTurn = (turnCompass == rightCompass);
    if (!isRightTurn && (turnCompass != GetLeftCompass(mCompass)))
        return;

    if (mSpeed > TrafficTurnSpeed)
    {
        --mSpeed;
    }

    if (GetRoadDirections(GetSideBlock(car, isRightTurn)) & mCompass)
        return;

    mSteer = isRightTurn ? -TrafficTurnStep : TrafficTurnStep;
    mTurnStartCompass = mCompass;
}

AiTrafficDriver::eRoadAhead AiTrafficDriver::CheckRoadAhead(Vehicle* car)
{
    // negative speed stops the car (eg buildings ahead logic)
    if (mSpeed < 0)
    {
        mSpeed = 0;
        mSpeedFraction = 0;
    }

    const int halfLength = std::min(GetLengthPixels(car) / 2, PIXELS_PER_MAP_UNIT);

    // box right ahead of car
    if (FindObstacleAhead(car, halfLength))
    {
        mSpeed = std::max(mSpeed - 1, 0);
        return eRoadAhead_BlockedNear;
    }

    const eRoadAhead roadAhead = CheckRoadFurtherAhead(car, halfLength);
    if (!car->IsSirenOn())
    {
        CheckJunctionAhead(car, halfLength);
    }
    return roadAhead;
}

AiTrafficDriver::eRoadAhead AiTrafficDriver::CheckRoadFurtherAhead(Vehicle* car, int halfLength)
{
    // box further ahead, its distance changes each tick while road is free
    if (!FindObstacleAhead(car, halfLength + mLookAhead * PIXELS_PER_MAP_UNIT))
    {
        mLookAhead = (mLookAhead % MaxLookAhead) + 1;
        mIsBraking = false;
        return eRoadAhead_Free;
    }

    if (mSpeed > mLookAhead * 2)
    {
        --mSpeed;
    }

    eRoadAhead roadAhead = eRoadAhead_BlockedNear;
    if (mLookAhead >= 2)
    {
        --mLookAhead;
        roadAhead = eRoadAhead_BlockedFar;
    }
    else if ((mSpeed > 5) && (mTurnOffset > 0))
    {
        mSpeed -= 2;
    }
    ReactToBlockedRoad(car);
    return roadAhead;
}

void AiTrafficDriver::ReactToBlockedRoad(Vehicle* car)
{
    const bool isTooFast = (mSpeed > 10) || ((mSpeed > 4) && (mLookAhead < 2)) || ((mSpeed > 0) && (mLookAhead == 0));
    if (!isTooFast)
        return;

    const int roll = gCarnageGame.mGameRand.generate_int(99);
    if (roll < BlockedRoadHonkChance)
    {
        mHornTicks = HornTicks;
        mIsBraking = true;
    }
    else if (roll < BlockedRoadHonkChance + BlockedRoadShoutChance)
    {
        gTrafficManager.TryShout(eShoutType_Angry, car->mTransform.mPosition);
    }
}

GameObject* AiTrafficDriver::FindObstacleAhead(Vehicle* car, int distance, CollisionGroup collisionMask) const
{
    const glm::vec2 center = Convert::FixedToMeters(mPosition + Convert::Fix16ToVector(mFrontDirection) * distance);
    return FindObstacleInBox(car, center, GetBoxExtents(car, mCompass), collisionMask);
}

void AiTrafficDriver::CheckJunctionAhead(Vehicle* car, int boxDistance)
{
    const glm::ivec2 frontVector = Convert::Fix16ToVector(mFrontDirection);

    bool isLightStop = false;
    const int halfLength = GetLengthPixels(car) / 2;
    const int lightDistance = mSpeed + ((halfLength > LongCarLightAhead) ? LongCarLightAhead : 0);
    const glm::ivec2 lightPoint = mPosition + frontVector * lightDistance;
    if (GetGroundBlockAt(lightPoint, car)->mTrafficHint == eTrafficHint_TrafficLights)
    {
        const glm::ivec2 mapBlock = GetMapBlock(lightPoint);
        int junction = 0;
        TrafficLightsManager::eLightColor color = TrafficLightsManager::eLightColor_Green;
        if (gTrafficLights.GetLight(mapBlock.x, mapBlock.y, junction, color) && (junction != mLastJunction))
        {
            mLastJunction = junction;
            if ((color == TrafficLightsManager::eLightColor_Red) || (color == TrafficLightsManager::eLightColor_Yellow))
            {
                isLightStop = true;
                mJunctionWait = eJunctionWait_Light;
            }
        }
    }

    const glm::ivec2 boxPoint = mPosition + frontVector * boxDistance;
    if (!isLightStop && IsGiveWayLine(GetMapBlock(boxPoint), GetGroundLayerAt(boxPoint, car)))
    {
        if (IsGiveWayLine(GetMapBlock(mPosition), GetLayer(car)))
        {
            mJunctionWait = eJunctionWait_GiveWay;
        }
        if ((mJunctionWait == eJunctionWait_GiveWay) && (mSpeed > 0))
        {
            mIsBraking = mIsBraking || (mSpeed > GiveWayBrakeSpeed);
            --mSpeed;
        }
        return;
    }

    // slow down to stop at junction
    if (mJunctionWait != eJunctionWait_None)
    {
        mSpeed = (mSpeed < 1) ? 0 : std::min(mSpeed - 1, JunctionMaxSpeed);
    }
}

void AiTrafficDriver::StopJunctionAhead(Vehicle* car) const
{
    for (int distance = 0; distance <= SirenLightBlocks; ++distance)
    {
        const glm::ivec2 position = mPosition + Convert::Fix16ToVector(mFrontDirection) * (distance * PIXELS_PER_MAP_UNIT);
        if (GetGroundBlockAt(position, car)->mTrafficHint == eTrafficHint_TrafficLights)
        {
            const glm::ivec2 mapBlock = GetMapBlock(position);
            gTrafficLights.StopJunction(mapBlock.x, mapBlock.y);
            return;
        }
    }
}

void AiTrafficDriver::UpdateSpeed(Vehicle* car, eRoadAhead roadAhead)
{
    const int maxSpeed = car->mCarInfo->mMaxSpeed;
    const int speedLimit = (mRouteMaxSpeed > 0) ? mRouteMaxSpeed : (TrafficSpeedLimit + (maxSpeed % 8) - 4);

    // speed up on empty lanes, slow down to take turns
    int acceleration = 0;
    if (mJunctionWait != eJunctionWait_None)
    {
        if (mSpeed < JunctionStopSpeed)
        {
            mSpeed = 0;
        }

        if ((mJunctionWait == eJunctionWait_Light) && CanPassTrafficLight(car))
        {
            mJunctionWait = eJunctionWait_None;
            mIsBraking = false;
            mSpeed = 1;
            acceleration = car->mCarInfo->mAcceleration;
        }
        else if ((mJunctionWait == eJunctionWait_GiveWay) && IsGiveWayFree(car))
        {
            mJunctionWait = eJunctionWait_None;
            mIsBraking = false;
            acceleration = car->mCarInfo->mAcceleration;
        }
    }
    else if (roadAhead == eRoadAhead_BlockedNear)
    {
        if ((mSteer != 0) && (mSpeed > 0))
        {
            --mSpeed;
        }
    }
    else if (mSteer == 0)
    {
        if (mSpeed >= maxSpeed)
        {
            --mSpeed;
            mIsBraking = false;
        }
        else if (roadAhead == eRoadAhead_Free)
        {
            acceleration = car->mCarInfo->mAcceleration;
        }
    }
    else if (mSpeed > TrafficTurnSpeed)
    {
        mSpeed = TrafficTurnSpeed - 1;
        mIsBraking = false;
    }
    else if (roadAhead == eRoadAhead_Free)
    {
        acceleration = car->mCarInfo->mAcceleration;
    }

    // update speed only while accelerating
    if (acceleration != 0)
    {
        SpeedUp(car, acceleration, speedLimit);
    }

    // roll to stop
    if (IsAlmostWrecked(car) && (mSpeedTicks >= SpeedChangeTicks) && (mSpeed > 0))
    {
        --mSpeed;
    }
}

void AiTrafficDriver::SpeedUp(Vehicle* car, int acceleration, int speedLimit)
{
    const int maxSpeed = car->mCarInfo->mMaxSpeed;
    if (!IsAlmostWrecked(car) && (mSpeedTicks >= SpeedChangeTicks) && (mSpeed < maxSpeed))
    {
        if (!car->IsInAir())
        {
            if (mSpeed <= speedLimit)
            {
                mSpeedFraction += acceleration;
            }

            mSpeed += mSpeedFraction / SpeedFractionSteps;
            if (mSpeedFraction > SpeedFractionSteps)
            {
                mSpeedFraction %= SpeedFractionSteps;
            }
        }
        mSpeedTicks = 0;
    }

    ++mSpeedTicks;
    if (mSpeedTicks > SpeedChangeTicks * 2)
    {
        mSpeedTicks = SpeedChangeTicks;
    }
    mSpeed = std::min({mSpeed, maxSpeed, speedLimit});
}

int AiTrafficDriver::FindJunctionBehind(Vehicle* car) const
{
    int junction = -1;
    const int layer = GetLayer(car);
    const glm::ivec2 step = GetCompassVector(GetOppositeCompass(mCompass));
    glm::ivec2 mapBlock = GetMapBlock(mPosition);
    for (int iblock = 0; iblock < JunctionSearchBlocks; ++iblock, mapBlock += step)
    {
        if ((mapBlock.x < 1) || (mapBlock.x >= MAP_DIMENSIONS) || (mapBlock.y < 1) || (mapBlock.y >= MAP_DIMENSIONS))
            break;

        const MapBlockInfo* blockInfo = gGameMap.GetBlockInfo(mapBlock, layer);
        if (GetRoadDirections(blockInfo) == 0)
            break;

        if (blockInfo->mTrafficHint == eTrafficHint_TrafficLights)
        {
            TrafficLightsManager::eLightColor color = TrafficLightsManager::eLightColor_Green;
            gTrafficLights.GetLight(mapBlock.x, mapBlock.y, junction, color);
        }
    }
    return junction;
}

bool AiTrafficDriver::CanPassTrafficLight(Vehicle* car)
{
    const glm::ivec2 mapBlock = GetMapBlock(mPosition);
    int junction = -1;
    if (gGameMap.GetBlockInfo(mapBlock, GetLayer(car))->mTrafficHint == eTrafficHint_TrafficLights)
    {
        TrafficLightsManager::eLightColor color = TrafficLightsManager::eLightColor_Green;
        gTrafficLights.GetLight(mapBlock.x, mapBlock.y, junction, color);
        if (color != TrafficLightsManager::eLightColor_Green)
            return false;
    }

    if (mSpeed != 0)
        return false;

    mLastJunction = junction;
    return true;
}

bool AiTrafficDriver::IsGiveWayFree(Vehicle* car) const
{
    const int layer = GetLayer(car);
    const int rightCompass = GetRightCompass(mCompass);

    // block behind car on north and south lanes, block ahead on west and east lanes
    const glm::ivec2 testBlock = GetMapBlock(mPosition) + GetCompassVector(IsNorthOrSouth(mCompass) ? GetOppositeCompass(mCompass) : mCompass);
    if ((car->mObjectID & mCompass) && (GetRoadDirections(gGameMap.GetBlockInfo(testBlock, layer)) == rightCompass))
        return IsRightTurnFree(car);

    // near lanes go to right, far lanes go to left
    const int leftCompass = GetLeftCompass(mCompass);
    glm::ivec2 aheadBlock = GetMapBlock(mPosition);
    for (int iahead = 0; iahead < CrossLaneBlocks; ++iahead)
    {
        aheadBlock += GetCompassVector(mCompass);
        const MapBlockInfo* aheadInfo = gGameMap.GetBlockInfo(aheadBlock, layer);
        if (aheadInfo->mGroundType != eGroundType_Road)
            continue;

        // cars come from opposite side of lane direction
        const bool isFarLane = (GetRoadDirections(aheadInfo) & leftCompass) != 0;
        const int laneCompass = isFarLane ? leftCompass : rightCompass;
        glm::ivec2 laneBlock = aheadBlock;
        for (int iside = 0; iside < CrossLaneBlocks; ++iside)
        {
            laneBlock -= GetCompassVector(laneCompass);
            if (IsLaneBlock(gGameMap.GetBlockInfo(laneBlock, layer), laneCompass) && IsMovingCarInBlock(car, laneBlock))
                return false;
        }

        if (isFarLane)
            break;
    }
    return true;
}

bool AiTrafficDriver::IsRightTurnFree(Vehicle* car) const
{
    const int layer = GetLayer(car);
    const int laneCompass = GetRightCompass(mCompass);
    glm::ivec2 aheadBlock = GetMapBlock(mPosition);
    for (int iahead = 0; iahead < MergeAheadBlocks; ++iahead)
    {
        aheadBlock += GetCompassVector(mCompass);
        if (!IsLaneBlock(gGameMap.GetBlockInfo(aheadBlock, layer), laneCompass))
            continue;

        glm::ivec2 laneBlock = aheadBlock;
        for (int ilane = 0; ilane < MergeLaneBlocks; ++ilane, laneBlock += GetCompassVector(laneCompass))
        {
            if (IsLaneBlock(gGameMap.GetBlockInfo(laneBlock, layer), laneCompass) && IsMovingCarInBlock(car, laneBlock))
                return false;
        }
        return true;
    }
    return true;
}

void AiTrafficDriver::MoveCar(Vehicle* car)
{
    const int steer = mSteer;
    if (IsAlmostWrecked(car) || car->IsInAir())
    {
        mSteer = 0;
    }

    if ((mSteer == 0) && mRouteSteps.empty() && !mHuntTarget)
    {
        UpdateShiftMode();
    }

    if (mSpeed < 1)
    {
        if (steer != 0)
        {
            mTurnOffset = mHeading % FIX16_EIGHTH_TURN;
        }
        return;
    }

    // front and rear points at half length from center
    glm::ivec2 front = mPosition + Convert::Fix16ToVector(mHeading) * (GetLengthPixels(car) / 2);
    const glm::ivec2 rear = mPosition - (front - mPosition);

    int rearDirection = mHeading;
    if ((mSteer == 0) && (mShiftMode != eShiftMode_None))
    {
        ShiftToLaneCenter(car, front, rear);
    }
    const bool isLongVehicle = car->IsLongVehicle();
    if (isLongVehicle && !mRouteSteps.empty())
    {
        // rear goes to outer side of turn, so it does not cut corner
        const int turnAngle = Convert::WrapFix16(mFrontDirection - mHeading + FIX16_HALF_TURN) - FIX16_HALF_TURN;
        rearDirection = Convert::WrapFix16(mHeading - turnAngle * 3 / 4);
    }
    if (steer != 0)
    {
        if ((mTurnOffset == 0) || !Convert::IsFix16OnAxis(mFrontDirection))
        {
            mFrontDirection = Convert::WrapFix16(mHeading + steer * (isLongVehicle ? 4 : 3));
        }
        else if (!isLongVehicle && !Convert::IsFix16OnAxis(mHeading))
        {
            mFrontDirection = Convert::WrapFix16(mFrontDirection + steer);
        }
        mTurnOffset = mHeading % FIX16_QUARTER_TURN;
        rearDirection = Convert::WrapFix16(mHeading - steer * (isLongVehicle ? 3 : 2));
    }

    const glm::ivec2 nextFront = front + Convert::Fix16ToVector(mFrontDirection) * mSpeed;
    const glm::ivec2 nextRear = rear + Convert::Fix16ToVector(rearDirection) * mSpeed;
    const int nextHeading = Convert::VectorToFix16(nextFront - nextRear);

    UpdateTurnEnd();

    mPosition = GetMiddle(nextFront, nextRear);
    mHeading = nextHeading;

    if (mIsBraking)
    {
        UpdateBrake();
    }
}

void AiTrafficDriver::UpdateBrake()
{
    mShiftMode = eShiftMode_None;
    if ((mSteer != 0) || (mSpeed < 1))
        return;

    --mSpeed;
    if (mSpeed > BrakeFastSpeed)
    {
        --mSpeed;
    }
    mIsBraking = (mSpeed > 0);
}

void AiTrafficDriver::UpdateShiftMode()
{
    // position in block across lane
    const int lanePosition = Convert::FixedToPixels(IsNorthOrSouth(mCompass) ? mPosition.x : mPosition.y) % PIXELS_PER_MAP_UNIT;
    const int laneOffset = lanePosition - LaneCenter;

    if (mShiftMode != eShiftMode_None)
    {
        const bool isRoadReturn = (mShiftMode == eShiftMode_RoadRight) || (mShiftMode == eShiftMode_RoadLeft);
        if ((!isRoadReturn || (GetMapBlock(mPosition) != mStartBlock)) && (std::abs(laneOffset) <= mLaneShift))
        {
            mShiftMode = eShiftMode_None;
        }
    }
    else
    {
        mLaneShift = LaneShift;

        // right side has higher lane position when car goes north or east
        const bool isRightHigher = (mCompass == RoadDirection_North) || (mCompass == RoadDirection_East);
        if (laneOffset < -mLaneShift - 1)
        {
            mShiftMode = isRightHigher ? eShiftMode_Right : eShiftMode_Left;
        }
        else if (laneOffset > mLaneShift + 1)
        {
            mShiftMode = isRightHigher ? eShiftMode_Left : eShiftMode_Right;
        }
    }
}

void AiTrafficDriver::ShiftToLaneCenter(Vehicle* car, glm::ivec2& front, const glm::ivec2& rear)
{
    // car shifts inside its block or to road block that goes same direction
    const bool isRight = (mShiftMode == eShiftMode_Right) || (mShiftMode == eShiftMode_RoadRight);
    const int sideDirection = GetSideDirection(mFrontDirection, isRight);
    const glm::ivec2 sidePosition = (front + rear) / 2 + Convert::Fix16ToVector(sideDirection) * LaneSideTest;
    const glm::ivec2 sideMapBlock = GetMapBlock(sidePosition);
    const MapBlockInfo* sideBlock = gGameMap.GetBlockInfo(sideMapBlock, GetLayer(car));
    const bool isSideRoad = (sideBlock->mGroundType == eGroundType_Road);
    const bool isSameBlock = (sideMapBlock == GetMapBlock(mPosition));
    if (!isSideRoad)
    {
        mShiftMode = eShiftMode_None;
    }

    // car slows down while other car is at side
    if (FindObstacleInBox(car, Convert::FixedToMeters(sidePosition), glm::vec2(0.0f), CollisionGroup_Car))
    {
        --mSpeed;
    }

    if (!isSameBlock && !(isSideRoad && (GetRoadDirections(sideBlock) & mCompass)))
    {
        mShiftMode = eShiftMode_None;
        return;
    }

    front += Convert::Fix16ToVector(sideDirection) * mLaneShift;
}

void AiTrafficDriver::UpdateTurnEnd()
{
    mCompass = GetCompass(mFrontDirection);
    if ((mSteer == 0) || (mTurnStartCompass == mCompass))
        return;

    const int steerSize = std::abs(mSteer);
    const int axis = Convert::SnapFix16ToAxis(mFrontDirection);
    if (GetDirectionDistance(mFrontDirection, axis) <= steerSize * 2)
    {
        mFrontDirection = axis;
    }

    if ((mFrontDirection == axis) && (GetDirectionDistance(mHeading, axis) < steerSize))
    {
        mSteer = 0;
        mTurnOffset = 0;
    }
}

const MapBlockInfo* AiTrafficDriver::GetSideBlock(Vehicle* car, bool isRight) const
{
    const int sideDirection = GetSideDirection(mFrontDirection, isRight);
    return GetGroundBlockAt(mPosition + Convert::Fix16ToVector(sideDirection) * PIXELS_PER_MAP_UNIT, car);
}