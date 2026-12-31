#include "stdafx.h"
#include "Obstacle.h"
#include "TimeManager.h"
#include "SpriteManager.h"
#include "PhysicsManager.h"
#include "GameMapManager.h"
#include "GameObjectsManager.h"
#include "CarnageGame.h"
#include "GameCheatsWindow.h"

static const int BlockFixed = MAP_BLOCK_TEXTURE_DIMS * FIXED_ONE;
static const int MapHeightFixed = MAP_LAYERS_COUNT * BlockFixed;
static const int MapLastBlockFixed = (MAP_DIMENSIONS - 1) * BlockFixed;
static const int MapLastPixelFixed = MAP_DIMENSIONS * BlockFixed - FIXED_ONE;
static const int MinGroundZ = BlockFixed - FIXED_ONE; // objects stay below top map layer
static const int FlySpeed = 5 * FIXED_ONE; // up or down, each tick
static const int MaxSpeed = 48; // pixels per tick
static const int MaxSlideSpeed = 4; // kicked object rolls when speed is more than this
static const int AirSpeed = 3; // pixels per tick, while object flies up and after fall
static const int SinkSpeed = 2;
static const int SpeedDrop = 2; // each tick
static const int PedestrianKickSpeed = 3;
static const int BriefcaseSpeed = 16;
static const int FallHeight = 8 * FIXED_ONE; // object falls when ground is lower
static const int LandHeight = 10 * FIXED_ONE; // falling object lands when ground is nearer
static const int MaxFlyUpTicks = 16; // heavier object flies up fewer ticks
static const int FlyUpRandomTicks = 7; // up to this many ticks less, at random
static const int SinkFrameTicks = 6;
static const int TumbleFrames = 6;
static const int SinkFirstFrame = 8;
static const int LightestWeight = 0;
static const int SolidWeight = 3;
static const int TumbleTurn = 64; // fix16 angle, each tick

// tumble states, each state also selects sprite frame
enum
{
    State_Sunk = 0,
    State_Stand = 1,
    State_RollFirst = 2,
    State_RollLast = 6,
    State_Lie = 7,
    State_FallFirst = 8,
    State_FallLast = 13,
    State_FlyUpFirst = 14,
    State_FlyUpLast = 19,
    State_FlyDownFirst = 20,
    State_FlyDownLast = 25,
    State_SinkFirst = 26,
    State_SinkLast = 31,
};

static bool IsStateInRange(int state, int firstState, int lastState)
{
    return (state >= firstState) && (state <= lastState);
}

// tumble states loop, sink states go on with tick counter
static int GetNextState(int state)
{
    switch (state)
    {
        case State_Sunk:
        case State_Stand:
        case State_Lie:
            return state;
        case State_RollLast: return State_RollFirst;
        case State_FallLast: return State_FallFirst;
        case State_FlyUpLast: return State_FlyUpFirst;
        case State_FlyDownLast: return State_FlyDownFirst;
    }
    return (state <= State_SinkFirst) ? (state + 1) : state;
}

static float ZToHeight(int positionZ)
{
    return Convert::FixedToMeters(MapHeightFixed - positionZ);
}

static int HeightToZ(float height)
{
    return MapHeightFixed - Convert::MetersToFixed(height);
}

static int GetHalfPixels(float meters)
{
    return Convert::MetersToPixels(meters) >> 1;
}

// position stays on map, position in last block goes to map edge
static int ClampPosition(int value)
{
    if (value < 0)
        return 0;

    return (value > MapLastBlockFixed) ? MapLastPixelFixed : value;
}

static glm::ivec2 GetNextPosition(const glm::ivec2& position, int direction, int speed)
{
    glm::ivec2 nextPosition = position + Convert::Fix16ToVector(direction) * speed;
    return { ClampPosition(nextPosition.x), ClampPosition(nextPosition.y) };
}

static const MapBlockInfo* GetBlockAt(const glm::ivec2& position, int positionZ)
{
    return gGameMap.GetBlockInfo(Convert::FixedToBlocks(position.x), Convert::FixedToBlocks(position.y), INVERT_MAP_LAYER(Convert::FixedToBlocks(positionZ)));
}

// ground search starts above positionZ and goes down
static int GetGroundZ(const glm::ivec2& position, int positionZ)
{
    int searchZ = positionZ - Convert::MetersToFixed(gGameParams.mGameGroundSearchHeight);
    int layer = std::min(INVERT_MAP_LAYER(Convert::FixedToBlocks(searchZ)), MAP_LAYERS_COUNT - 1);
    return HeightToZ(gGameMap.GetGroundHeight(Convert::FixedToMeters(position), layer, false));
}

// box length goes along direction, last point is center
static void GetBoxPoints(const glm::ivec2& center, int direction, int halfLength, int halfWidth, glm::ivec2 points[5])
{
    glm::ivec2 lengthOffset = Convert::Fix16ToVector(direction) * halfLength;
    glm::ivec2 widthOffset = Convert::Fix16ToVector(direction + FIX16_QUARTER_TURN) * halfWidth;
    points[0] = center + lengthOffset + widthOffset;
    points[1] = center + lengthOffset - widthOffset;
    points[2] = center - lengthOffset + widthOffset;
    points[3] = center - lengthOffset - widthOffset;
    points[4] = center;
}

static bool IsPointInBox(const glm::ivec2& point, const glm::ivec2& center, int direction, int halfLength, int halfWidth)
{
    glm::dvec2 offset(point - center);
    double length = glm::dot(offset, glm::dvec2(Convert::Fix16ToVector(direction))) / FIXED_ONE;
    double width = glm::dot(offset, glm::dvec2(Convert::Fix16ToVector(direction + FIX16_QUARTER_TURN))) / FIXED_ONE;
    return (std::fabs(length) <= halfLength * FIXED_ONE) && (std::fabs(width) <= halfWidth * FIXED_ONE);
}

static void KillPedestrian(Pedestrian* pedestrian, Obstacle* obstacle)
{
    if (pedestrian->IsDead())
        return;

    DamageInfo damageInfo;
    damageInfo.SetCarHitDamage(obstacle);
    pedestrian->DieFromDamage(damageInfo);
}

//////////////////////////////////////////////////////////////////////////

Obstacle::Obstacle(GameObjectID id, GameObjectInfo* desc) 
    : GameObject(eGameObjectClass_Obstacle, id)
    , mGameObjectDesc(desc)
{
    debug_assert(mGameObjectDesc);
    if (mGameObjectDesc)
    {
        mDrawSprite.mDrawOrder = mGameObjectDesc->mDrawOrder;
        mObjectFlags = mGameObjectDesc->mFlags;
    }
}

void Obstacle::UpdateFrame()
{
    float deltaTime = gTimeManager.mGameFrameDelta;
    if (mAnimationState.UpdateFrame(deltaTime))
    {
        SetSprite(mAnimationState.GetSpriteIndex(), 0);
    }
}

void Obstacle::DebugDraw(DebugRenderer& debugRender)
{
}

void Obstacle::HandleSpawn()
{
    debug_assert(mGameObjectDesc);

    mRemapClut = 0;

    mAnimationState.Clear();
    mAnimationState.mAnimDesc = mGameObjectDesc->mAnimationData;

    SetSprite(mAnimationState.GetSpriteIndex(), 0);

    mPosition = Convert::MetersToFixed(mTransform.GetPosition2());
    mPositionZ = HeightToZ(mTransform.mPosition.y);
    mRotation = Convert::OrientationToFix16(mTransform.mOrientation);
    mState = (mGameObjectDesc->mStatus == eGameObjectStatus_Ignorable) ? State_Lie : State_Stand;

    if (IsVehicleHitFlag())
    {
        // object with zero size is a point
        const float minHalfSize = 0.01f;
        glm::vec3 halfExtents(
            std::max(Convert::PixelsToMeters(GetHalfPixels(mGameObjectDesc->mHeight)), minHalfSize), 0.0f,
            std::max(Convert::PixelsToMeters(GetHalfPixels(mGameObjectDesc->mWidth)), minHalfSize));

        CollisionShape shapeData;
        shapeData.SetAsBox(halfExtents);

        PhysicsBody* physicsBody = gPhysics.CreateBody(this, shapeData, PhysicsMaterial(), CollisionGroup_Obstacle,
            CollisionGroup_Car, ColliderFlags_None, PhysicsBodyFlags_Static);
        debug_assert(physicsBody);
        SetPhysics(physicsBody);
    }
}

bool Obstacle::ShouldCollide(GameObject* otherObject) const
{
    return IsSolid() && gGameCheatsWindow.mEnableObjectCollisions;
}

void Obstacle::Kick(int speed, int direction)
{
    eGameObjectStatus status = mGameObjectDesc->mStatus;
    bool canMove = (status == eGameObjectStatus_Normal) || (status == eGameObjectStatus_Floating) || (status == eGameObjectStatus_Powerup);
    if (!canMove || IsSolid())
        return;

    mIsMoving = true;
    mDirection = Convert::WrapFix16(direction);
    mSpeed = ((speed * 2) >> mGameObjectDesc->mWeight) - 1;
    // objects with no depth slide less
    if (Convert::MetersToPixels(mGameObjectDesc->mDepth) == 0)
    {
        mSpeed >>= 2;
    }
    if (mSpeed == 0)
    {
        mSpeed = 1;
    }
    // weak push of heavy object moves it back
    if (mSpeed < 0)
    {
        mSpeed = -mSpeed;
        mDirection = Convert::WrapFix16(mDirection - FIX16_HALF_TURN);
    }
    if ((mSpeed > MaxSlideSpeed) && (mState == State_Stand))
    {
        mState = State_RollFirst;
        UpdateSprite();
    }
}

void Obstacle::UpdateMovement()
{
    const int halfLength = GetHalfPixels(mGameObjectDesc->mHeight);
    const int halfWidth = GetHalfPixels(mGameObjectDesc->mWidth);

    if (GetObjectType() == GameObjectType_Briefcase)
    {
        // game ignores direction of throw, briefcase always flies north
        mDirection = FIX16_NORTH;
        mSpeed = BriefcaseSpeed;
    }
    mSpeed = std::min(mSpeed, MaxSpeed);

    glm::ivec2 nextPosition = GetNextPosition(mPosition, mDirection, mSpeed);
    bool isInWater = (GetBlockAt(mPosition, mPositionZ)->mGroundType == eGroundType_Water);

    // buildings stop object
    glm::ivec2 nextPoints[5];
    GetBoxPoints(nextPosition, mDirection, halfLength, halfWidth, nextPoints);
    for (int icorner = 0; icorner < 4; ++icorner)
    {
        const glm::ivec2& corner = nextPoints[icorner];
        int cornerZ = GetGroundZ(corner, mPositionZ) - 1;
        if (GetBlockAt(corner, cornerZ)->mGroundType == eGroundType_Building)
        {
            mSpeed = 0;
            mState = State_Lie;
            break;
        }
    }

    // flying object kills pedestrian, lightest objects stop at pedestrian
    if (Pedestrian* pedestrian = FindPedestrian(nextPosition))
    {
        if (IsStateInRange(mState, State_FallFirst, State_FlyDownLast))
        {
            KillPedestrian(pedestrian, this);
        }
        if (!pedestrian->IsDead() && (mGameObjectDesc->mWeight == LightestWeight))
        {
            mSpeed = 0;
        }
    }

    int groundZ = std::max(GetGroundZ(mPosition, mPositionZ), MinGroundZ);
    mPosition = GetNextPosition(mPosition, mDirection, mSpeed);

    // object stays on ground, except while it flies up and on first fly down tick
    int prevState = mState;
    if ((prevState < State_FlyUpFirst) || (prevState > State_FlyDownFirst))
    {
        mPositionZ = groundZ;
    }

    // object turns while it rolls or falls, and turns back while it flies down
    if (prevState < State_FlyUpFirst)
    {
        mRotation = Convert::WrapFix16(mRotation + TumbleTurn);
    }
    else if (IsStateInRange(prevState, State_FlyDownFirst, State_FlyDownLast))
    {
        mRotation = Convert::WrapFix16(mRotation - TumbleTurn);
    }

    mState = GetNextState(prevState);
    // sinking object drifts slowly
    if (mState >= State_SinkFirst)
    {
        mSpeed = SinkSpeed;
        if (mTickCounter >= SinkFrameTicks)
        {
            mTickCounter = 0;
            ++mState;
        }
    }
    UpdateSprite();

    // fall down
    bool canFall = (mState < State_FlyUpFirst) || IsStateInRange(mState, State_FlyDownFirst, State_FlyDownLast);
    if (canFall && (mPositionZ + FallHeight < groundZ))
    {
        mPositionZ += FlySpeed;
        if (mState < State_FallFirst)
        {
            mState = State_FallFirst;
        }
    }

    // fly up
    if (IsStateInRange(mState, State_FlyUpFirst, State_FlyUpLast))
    {
        mSpeed = AirSpeed;
        ++mTickCounter;
        mPositionZ -= FlySpeed;
        if ((MaxFlyUpTicks - mGameObjectDesc->mWeight) - gCarnageGame.mGameRand.generate_int(FlyUpRandomTicks) <= mTickCounter)
        {
            mState = State_FlyDownFirst;
        }
        UpdateSprite();
    }

    // sinking ends, floating object shows sink frames again
    if (mState >= State_SinkLast)
    {
        if (mGameObjectDesc->mStatus == eGameObjectStatus_Floating)
        {
            mState = State_SinkFirst;
        }
        else
        {
            mState = State_Sunk;
            mSpeed = 0;
            SetPhysics(nullptr);
        }
    }

    // land
    bool isFalling = IsStateInRange(mState, State_FallFirst, State_FallLast) || IsStateInRange(mState, State_FlyDownFirst, State_FlyDownLast);
    if (isFalling && (groundZ <= mPositionZ + LandHeight))
    {
        if (isInWater)
        {
            StartSinking();
        }
        else
        {
            if (Pedestrian* pedestrian = FindPedestrian(nextPosition))
            {
                KillPedestrian(pedestrian, this);
            }
            if (mState >= State_FlyDownFirst)
            {
                if (mGameObjectDesc->mStatus == eGameObjectStatus_Normal)
                {
                    mState = State_Lie;
                }
            }
            else
            {
                mState = State_Lie;
                mSpeed = AirSpeed;
                mTickCounter = 0;
            }
            UpdateSprite();
        }
        mPositionZ = groundZ;
    }

    mSpeed = std::max(mSpeed - SpeedDrop, 0);

    // roll into water
    if (isInWater && IsStateInRange(mState, State_Stand, State_RollLast))
    {
        StartSinking();
    }

    if (mSpeed == 0)
    {
        mIsMoving = false;
        // object stops on ground, below top map layer
        int stopZ = GetGroundZ(mPosition, mPositionZ);
        mPositionZ = (stopZ > MinGroundZ + FIXED_ONE) ? stopZ : (MinGroundZ - 1);

        // pedestrian pushes lightest objects
        Pedestrian* pedestrian = FindPedestrian(nextPosition);
        if (pedestrian && (mGameObjectDesc->mWeight == LightestWeight))
        {
            Kick(PedestrianKickSpeed, Convert::OrientationToFix16(pedestrian->mTransform.mOrientation));
        }
    }
    ++mTickCounter;

    SyncTransform();
}

Pedestrian* Obstacle::FindPedestrian(const glm::ivec2& position) const
{
    const int halfLength = GetHalfPixels(mGameObjectDesc->mHeight);
    const int halfWidth = GetHalfPixels(mGameObjectDesc->mWidth);
    const int pedestrianHalfSize = 2;

    glm::ivec2 points[5];
    GetBoxPoints(position, mDirection, halfLength, halfWidth, points);

    for (Pedestrian* pedestrian: gGameObjectsManager.mPedestriansList)
    {
        if (pedestrian->mCurrentCar || (pedestrian->mPhysicsBody == nullptr) || pedestrian->IsMarkedForDeletion())
            continue;

        // skip pedestrians on other levels
        if (std::abs(HeightToZ(pedestrian->mPhysicsBody->mPositionY) - mPositionZ) >= Convert::MetersToFixed(gGameParams.mObjectsCollisionHeight))
            continue;

        glm::ivec2 pedestrianCenter = Convert::MetersToFixed(pedestrian->mTransform.GetPosition2());
        glm::ivec2 pedestrianPoints[5];
        GetBoxPoints(pedestrianCenter, 0, pedestrianHalfSize, pedestrianHalfSize, pedestrianPoints);
        for (int ipoint = 0; ipoint < 5; ++ipoint)
        {
            if (IsPointInBox(pedestrianPoints[ipoint], position, mDirection, halfLength, halfWidth) ||
                IsPointInBox(points[ipoint], pedestrianCenter, 0, pedestrianHalfSize, pedestrianHalfSize))
            {
                return pedestrian;
            }
        }
    }
    return nullptr;
}

void Obstacle::UpdateSprite()
{
    // frame 0 stands, frames 1-5 roll, frame 6 lies, frame 7 starts fall, frames 1-6 loop in air, frames 8-12 sink
    int frame = -1;
    if (IsStateInRange(mState, State_Stand, State_FallFirst))
    {
        frame = mState - State_Stand;
    }
    else if (IsStateInRange(mState, State_FallFirst + 1, State_SinkFirst))
    {
        frame = ((mState - State_FallFirst - 1) % TumbleFrames) + 1;
    }
    else if (IsStateInRange(mState, State_SinkFirst + 1, State_SinkLast))
    {
        frame = mState - (State_SinkFirst + 1) + SinkFirstFrame;
    }

    if (frame >= 0)
    {
        SetFrame(frame);
    }
}

void Obstacle::SetFrame(int frame)
{
    SetSprite(mGameObjectDesc->mBaseSprite + frame, 0);
}

void Obstacle::StartSinking()
{
    mState = State_SinkFirst;
    UpdateSprite();
    mTickCounter = 0;
    mRotation = FIX16_QUARTER_TURN;
}

void Obstacle::SyncTransform()
{
    glm::vec3 position(Convert::FixedToMeters(mPosition.x), ZToHeight(mPositionZ), Convert::FixedToMeters(mPosition.y));
    SetTransform(position, Convert::Fix16ToOrientation(mRotation));
}

int Obstacle::GetObjectType() const
{
    return mGameObjectDesc->mObjectType;
}

bool Obstacle::IsSolid() const
{
    return (mGameObjectDesc->mWeight == SolidWeight);
}

bool Obstacle::IsMoving() const
{
    return mIsMoving;
}

bool Obstacle::IsStanding() const
{
    return (mState == State_Stand);
}

void Obstacle::LieDown()
{
    mState = State_Lie;
    UpdateSprite();
}
