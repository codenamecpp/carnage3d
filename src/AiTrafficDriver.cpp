#include "stdafx.h"
#include "AiTrafficDriver.h"
#include "Vehicle.h"
#include "PhysicsBody.h"
#include "GameMapManager.h"
#include "TimeManager.h"
#include "PhysicsManager.h"
#include "Pedestrian.h"
#include "GameObjectHelpers.h"

//////////////////////////// HERE BE DRAGONS ////////////////////////////

// road direction bits of map block
enum
{
    RoadDirection_North = BIT(0),
    RoadDirection_South = BIT(1),
    RoadDirection_West = BIT(2),
    RoadDirection_East = BIT(3),
};

// direction is 0..1023 for full circle, it turns from south to east
static const int DirectionCount = 1024;
static const int QuarterTurn = DirectionCount / 4;
static const int HalfTurn = DirectionCount / 2;
static const int EighthTurn = DirectionCount / 8;
static const int Direction_South = 0;
static const int Direction_East = QuarterTurn;
static const int Direction_North = QuarterTurn * 2;
static const int Direction_West = QuarterTurn * 3;

// positions keep fraction of pixel: 65536 is 1 pixel
static const int FixedOne = 65536;
static const double TwoPi = 6.283185308; // rounded, sin and tan tables depend on it

static const int TrafficSpeedLimit = 15; // pixels per tick, each car adds its own bonus
static const int TrafficTurnSpeed = 6; // pixels per tick
static const int TrafficTurnStep = 32; // steer angle in turn, 11.25 degrees
static const int LaneCenter = 31; // pixel in block where car drives
static const int LaneShift = 3; // pixels
static const int LaneSideTest = 26; // pixels from car center to side, block there must allow shift
static const int SpeedFractionSteps = 16; // acceleration is in 1/16 pixel per tick
static const int SpeedChangeTicks = 4;
static const int MaxLookAhead = 3; // blocks
static const int BusLookAhead = 8; // pixels, bus tests road further ahead
static const int NoControlDamage = 98; // car with more damage does not speed up or steer

static int WrapDirection(int direction)
{
    return direction & (DirectionCount - 1);
}

static bool IsOnAxis(int direction)
{
    return (WrapDirection(direction) % QuarterTurn) == 0;
}

static int GetNearestAxis(int direction)
{
    return WrapDirection(direction + EighthTurn) / QuarterTurn * QuarterTurn;
}

// difference of directions
static int GetDirectionDistance(int directionA, int directionB)
{
    return std::abs(WrapDirection(directionA - directionB + HalfTurn) - HalfTurn);
}

static int GetSideDirection(int direction, bool isRight)
{
    return direction + (isRight ? -QuarterTurn : QuarterTurn);
}

static int GetSin(int direction)
{
    return (int) (std::sin(WrapDirection(direction) * TwoPi / DirectionCount) * FixedOne);
}

static glm::ivec2 GetDirectionVector(int direction)
{
    return {GetSin(direction), GetSin(direction + QuarterTurn)};
}

static int FixedToPixels(int value)
{
    return value >> 16;
}

static int FixedToBlocks(int value)
{
    return value >> 22;
}

static glm::ivec2 GetMiddle(const glm::ivec2& front, const glm::ivec2& rear)
{
    return front - ((front - rear) >> 1);
}

static float FixedToMeters(int value)
{
    return (float) (value / (double) FixedOne * MAP_SPRITE_SCALE);
}

static glm::vec2 FixedToMeters(const glm::ivec2& position)
{
    return {FixedToMeters(position.x), FixedToMeters(position.y)};
}

static int MetersToFixed(float meters)
{
    return (int) std::lround(meters / MAP_SPRITE_SCALE * FixedOne);
}

static glm::ivec2 MetersToFixed(const glm::vec2& position)
{
    return {MetersToFixed(position.x), MetersToFixed(position.y)};
}

static int GetDirectionTo(const glm::ivec2& delta)
{
    static const std::array<int, QuarterTurn> tanTable = []()
    {
        std::array<int, QuarterTurn> table;
        for (int icurr = 0; icurr < QuarterTurn; ++icurr)
        {
            table[icurr] = (int) (std::tan(icurr * TwoPi / DirectionCount) * FixedOne);
        }
        return table;
    }();

    const int pixelsX = FixedToPixels(delta.x);
    const int pixelsY = FixedToPixels(delta.y);
    if (pixelsX == 0)
        return (delta.y < 0) ? Direction_North : Direction_South;

    if (pixelsY == 0)
        return (pixelsX < 0) ? Direction_West : Direction_East;

    const int ratio = std::abs(delta.y / pixelsX);
    const unsigned int lastIndex = QuarterTurn - 1;
    int index = -1;
    unsigned int low = 0;
    unsigned int high = lastIndex;
    unsigned int middle = 0;
    do
    {
        middle = (low + high) / 2;
        if (ratio < tanTable[middle])
        {
            high = middle - 1;
        }
        else if (ratio == tanTable[middle])
        {
            index = middle;
            break;
        }
        else
        {
            low = middle + 1;
        }
    } while (low <= high);

    if (index < 0)
    {
        index = low;
        if ((middle == 1) && (ratio < tanTable[1]))
        {
            index = 0;
        }
        if ((middle == lastIndex) && (tanTable[lastIndex] < ratio))
        {
            index = lastIndex;
        }
    }

    if (pixelsY < 0)
        return (pixelsX < 0) ? (Direction_West - index) : (Direction_East + index);

    if (pixelsX >= 0)
        return Direction_East - index;

    return WrapDirection(Direction_West + index);
}

static glm::ivec2 GetMapBlock(const glm::ivec2& position)
{
    return {FixedToBlocks(position.x), FixedToBlocks(position.y)};
}

static const MapBlockInfo* GetBlockInfo(const glm::ivec2& mapBlock, int layer)
{
    return gGameMap.GetBlockInfo(mapBlock.x, mapBlock.y, layer);
}

static int GetRoadDirections(const MapBlockInfo* mapBlock)
{
    return (mapBlock->mUpDirection ? RoadDirection_North : 0) |
        (mapBlock->mDownDirection ? RoadDirection_South : 0) |
        (mapBlock->mLeftDirection ? RoadDirection_West : 0) |
        (mapBlock->mRightDirection ? RoadDirection_East : 0);
}

static int GetCompass(int direction)
{
    switch (GetNearestAxis(direction))
    {
        case Direction_East: return RoadDirection_East;
        case Direction_North: return RoadDirection_North;
        case Direction_West: return RoadDirection_West;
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

// first ground block at or below half block above car
static const MapBlockInfo* GetGroundBlockAt(const glm::ivec2& position, Vehicle* car)
{
    int layer = glm::clamp((int) (Convert::MetersToMapUnits(car->mTransform.mPosition.y) + 0.5f), 1, MAP_LAYERS_COUNT - 1);
    const glm::ivec2 mapBlock = GetMapBlock(position);
    const MapBlockInfo* blockInfo = GetBlockInfo(mapBlock, layer);
    while ((layer > 1) && (blockInfo->mGroundType == eGroundType_Air))
    {
        blockInfo = GetBlockInfo(mapBlock, --layer);
    }
    return blockInfo;
}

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
    mSpeed = car->GetSpeedPixels();
    mSpeedFraction = 0;
    mSpeedTicks = 0;
    mLookAhead = 0;
}

void AiTrafficDriver::SetPositionFromCar(Vehicle* car)
{
    mPosition = MetersToFixed(car->mTransform.GetPosition2());
    mHeading = Convert::AngleToFix16(-car->mTransform.mOrientation);
    mPrevPosition = mPosition;
    mPrevHeading = mHeading;
    mTickTime = 0.0f;
}

void AiTrafficDriver::UpdateFrame(Vehicle* car)
{
    // take over driving when car stops after hit
    if (car->IsOutOfControl())
    {
        SetPositionFromCar(car);
        mSpeed = 0;
        return;
    }

    const float tickTime = 1.0f / GTA_TICKS_PER_SECOND;
    mTickTime += gTimeManager.mGameFrameDelta;
    while (mTickTime >= tickTime)
    {
        mTickTime -= tickTime;
        UpdateTick(car);
    }

    // prevent jittering
    const float tickFraction = mTickTime / tickTime;
    const glm::vec2 prevPosition = FixedToMeters(mPrevPosition);
    const glm::vec2 moveOffset = FixedToMeters(mPosition) - prevPosition;
    const glm::vec2 pathPosition = prevPosition + moveOffset * tickFraction;
    const glm::vec2 pathError = pathPosition - car->mPhysicsBody->GetPosition2();
    car->mPhysicsBody->SetLinearVelocity((moveOffset + pathError) * GTA_TICKS_PER_SECOND);

    // heading turns other way than angle
    const cxx::angle_t prevAngle = -Convert::Fix16ToAngle(mPrevHeading);
    const float turnDegrees = cxx::wrap_angle_neg_180((-Convert::Fix16ToAngle(mHeading) - prevAngle).to_degrees());
    const float pathDegrees = prevAngle.to_degrees() + turnDegrees * tickFraction;
    const float angleError = cxx::wrap_angle_neg_180(pathDegrees - car->mPhysicsBody->GetOrientation().to_degrees());
    car->mPhysicsBody->SetAngularVelocity(cxx::angle_t::from_degrees((turnDegrees + angleError) * GTA_TICKS_PER_SECOND));
}

void AiTrafficDriver::UpdateTick(Vehicle* car)
{
    mPrevPosition = mPosition;
    mPrevHeading = mHeading;

    ChooseTurn(car);
    UpdateSpeed(car, CheckRoadAhead(car));
    MoveCar(car);
}

void AiTrafficDriver::ChooseTurn(Vehicle* car)
{
    if (mSteer != 0)
        return;

    int aheadDistance = GetLengthPixels(car) / 4 + mSpeed;
    if (car->mCarInfo->mClassID == eVehicleClass_Bus)
    {
        aheadDistance += BusLookAhead;
    }
    const MapBlockInfo* aheadBlock = GetGroundBlockAt(mPosition + GetDirectionVector(mFrontDirection) * aheadDistance, car);
    if (aheadBlock->mGroundType == eGroundType_Building)
    {
        --mSpeed;
        return;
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
            if ((GetRoadDirections(GetBlockInfo(rightBlock, layer)) == 0) &&
                (GetBlockInfo(cornerBlock, layer)->mGroundType == eGroundType_Road))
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

    const int sideDirection = GetSideDirection(mFrontDirection, isRightTurn);
    const MapBlockInfo* sideBlock = GetGroundBlockAt(mPosition + GetDirectionVector(sideDirection) * PIXELS_PER_MAP_UNIT, car);
    if (GetRoadDirections(sideBlock) & mCompass)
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
    if (IsBlockedAt(car, halfLength))
    {
        mSpeed = std::max(mSpeed - 1, 0);
        return eRoadAhead_BlockedNear;
    }

    // box further ahead, its distance changes each tick while road is free
    if (!IsBlockedAt(car, halfLength + mLookAhead * PIXELS_PER_MAP_UNIT))
    {
        mLookAhead = (mLookAhead % MaxLookAhead) + 1;
        return eRoadAhead_Free;
    }

    if (mSpeed > mLookAhead * 2)
    {
        --mSpeed;
    }
    if (mLookAhead >= 2)
    {
        --mLookAhead;
        return eRoadAhead_BlockedFar;
    }
    if ((mSpeed > 5) && (mTurnOffset > 0))
    {
        mSpeed -= 2;
    }
    return eRoadAhead_BlockedNear;
}

bool AiTrafficDriver::IsBlockedAt(Vehicle* car, int distance) const
{
    const glm::vec2 center = FixedToMeters(mPosition + GetDirectionVector(mFrontDirection) * distance);
    const glm::vec2 halfSize = glm::vec2(car->mCarInfo->mDimensions.x, car->mCarInfo->mDimensions.z) * 0.5f;
    const glm::vec2 extents = IsNorthOrSouth(mCompass) ? halfSize : glm::vec2(halfSize.y, halfSize.x);

    PhysicsQueryResult queryResult;
    gPhysics.QueryObjectsWithinBox(center, extents, queryResult, CollisionGroup_Car | CollisionGroup_Pedestrian);
    for (int icurr = 0; icurr < queryResult.mElementsCount; ++icurr)
    {
        PhysicsBody* physicsBody = queryResult.mElements[icurr].mPhysicsObject;
        if (std::fabs(physicsBody->mPositionY - car->mPhysicsBody->mPositionY) >= METERS_PER_MAP_UNIT)
            continue;

        GameObject* gameObject = physicsBody->mGameObject;
        if (Vehicle* otherCar = ToVehicle(gameObject))
        {
            if ((otherCar != car) && otherCar->IsChassisOverlappingBox(center, extents))
                return true;
        }
        else if (Pedestrian* pedestrian = ToPedestrian(gameObject))
        {
            if (!pedestrian->IsDead() && (pedestrian->mCurrentCar == nullptr))
                return true;
        }
    }
    return false;
}

void AiTrafficDriver::UpdateSpeed(Vehicle* car, eRoadAhead roadAhead)
{
    const int maxSpeed = car->mCarInfo->mMaxSpeed;
    const int speedLimit = TrafficSpeedLimit + (maxSpeed % 8) - 4;

    // speed up on empty lanes, slow down to take turns
    int acceleration = 0;
    if (roadAhead == eRoadAhead_BlockedNear)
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
        }
        else if (roadAhead == eRoadAhead_Free)
        {
            acceleration = car->mCarInfo->mAcceleration;
        }
    }
    else if (mSpeed > TrafficTurnSpeed)
    {
        mSpeed = TrafficTurnSpeed - 1;
    }
    else if (roadAhead == eRoadAhead_Free)
    {
        acceleration = car->mCarInfo->mAcceleration;
    }

    // update speed only while accelerating
    if (acceleration != 0)
    {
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

    // roll to stop
    if (IsAlmostWrecked(car) && (mSpeedTicks >= SpeedChangeTicks) && (mSpeed > 0))
    {
        --mSpeed;
    }
}

void AiTrafficDriver::MoveCar(Vehicle* car)
{
    const int steer = mSteer;
    if (IsAlmostWrecked(car) || car->IsInAir())
    {
        mSteer = 0;
    }

    if (mSpeed < 1)
    {
        if (steer != 0)
        {
            mTurnOffset = mHeading % EighthTurn;
        }
        return;
    }

    // front and rear points at half length from center
    glm::ivec2 front = mPosition + GetDirectionVector(mHeading) * (GetLengthPixels(car) / 2);
    const glm::ivec2 rear = mPosition - (front - mPosition);

    int rearDirection = mHeading;
    if (mSteer == 0)
    {
        ShiftToLaneCenter(front, rear, GetLayer(car));
    }
    if (steer != 0)
    {
        const bool isLongVehicle = car->IsLongVehicle();
        if ((mTurnOffset == 0) || !IsOnAxis(mFrontDirection))
        {
            mFrontDirection = WrapDirection(mHeading + steer * (isLongVehicle ? 4 : 3));
        }
        else if (!isLongVehicle && !IsOnAxis(mHeading))
        {
            mFrontDirection = WrapDirection(mFrontDirection + steer);
        }
        mTurnOffset = mHeading % QuarterTurn;
        rearDirection = WrapDirection(mHeading - steer * (isLongVehicle ? 3 : 2));
    }

    const glm::ivec2 nextFront = front + GetDirectionVector(mFrontDirection) * mSpeed;
    const glm::ivec2 nextRear = rear + GetDirectionVector(rearDirection) * mSpeed;
    const int nextHeading = GetDirectionTo(nextFront - nextRear);

    UpdateTurnEnd();

    mPosition = GetMiddle(nextFront, nextRear);
    mHeading = nextHeading;
}

void AiTrafficDriver::ShiftToLaneCenter(glm::ivec2& front, const glm::ivec2& rear, int layer)
{
    // position in block across lane
    const int lanePosition = FixedToPixels(IsNorthOrSouth(mCompass) ? mPosition.x : mPosition.y) % PIXELS_PER_MAP_UNIT;
    const int laneOffset = lanePosition - LaneCenter;

    if ((mShiftMode != eShiftMode_None) && (std::abs(laneOffset) <= LaneShift))
    {
        mShiftMode = eShiftMode_None;
    }
    else if (mShiftMode == eShiftMode_None)
    {
        // right side has higher lane position when car goes north or east
        const bool isRightHigher = (mCompass == RoadDirection_North) || (mCompass == RoadDirection_East);
        if (laneOffset < -LaneShift - 1)
        {
            mShiftMode = isRightHigher ? eShiftMode_Right : eShiftMode_Left;
        }
        else if (laneOffset > LaneShift + 1)
        {
            mShiftMode = isRightHigher ? eShiftMode_Left : eShiftMode_Right;
        }
    }
    if (mShiftMode == eShiftMode_None)
        return;

    // car shifts inside its block or to road block that goes same direction
    const int sideDirection = GetSideDirection(mFrontDirection, mShiftMode == eShiftMode_Right);
    const glm::ivec2 sidePosition = (front + rear) / 2 + GetDirectionVector(sideDirection) * LaneSideTest;
    const glm::ivec2 sideMapBlock = GetMapBlock(sidePosition);
    const MapBlockInfo* sideBlock = GetBlockInfo(sideMapBlock, layer);
    const bool isSideRoad = (sideBlock->mGroundType == eGroundType_Road);
    const bool isSameBlock = (sideMapBlock == GetMapBlock(mPosition));
    if (!isSideRoad)
    {
        mShiftMode = eShiftMode_None;
    }
    if (!isSameBlock && !(isSideRoad && (GetRoadDirections(sideBlock) & mCompass)))
    {
        mShiftMode = eShiftMode_None;
        return;
    }

    front += GetDirectionVector(sideDirection) * LaneShift;
}

void AiTrafficDriver::UpdateTurnEnd()
{
    mCompass = GetCompass(mFrontDirection);
    if ((mSteer == 0) || (mTurnStartCompass == mCompass))
        return;

    const int steerSize = std::abs(mSteer);
    const int axis = GetNearestAxis(mFrontDirection);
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
