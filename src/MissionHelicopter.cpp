#include "stdafx.h"
#include "MissionHelicopter.h"
#include "GameMapManager.h"
#include "GameObjectsManager.h"
#include "HumanPlayer.h"
#include "PhysicsBody.h"
#include "Vehicle.h"

// distances in pixels, speeds in pixels per tick
static const int StartSpeed = 5;
static const int MaxSpeedToPlayer = 15;
static const int MaxSpeedAway = 39;
static const int VerticalSpeed = 2;
static const int TurnSpeed = 4; // Fix16 angle
static const int GroundDistance = 66; // helicopter does not land, it stops above ground
static const int RoofDistance = 2; // helicopter flies away over roofs of all buildings
static const int WaitTicks = 40;
static const int RotorStartTicks = 60; // rotor sound is at its fastest when helicopter starts

void MissionHelicopter::Start(HumanPlayer* player, const glm::vec3& position, int direction, const glm::vec3& playerPosition)
{
    if (mHelicopter)
        return;

    mPlayer = player;
    mPlayerPosition = playerPosition;
    mState = eMissionHelicopterState_TurnToPlayer;
    mWaitTicks = WaitTicks;
    mTransform = Transform(position, Convert::Fix16ToOrientation(direction));
    mPrevTransform = mTransform;
    mHelicopter = gGameObjectsManager.CreateVehicle(position, mTransform.mOrientation, eVehicle_Helicopter);
    if (mHelicopter)
    {
        mHelicopter->mPhysicsBody->ChangeFlags(PhysicsBodyFlags_Disabled, PhysicsBodyFlags_None);
        mHelicopter->mIsFlying = true;
        mHelicopter->UpdateRotorSpeed(true, RotorStartTicks);
    }
}

void MissionHelicopter::UpdateTick()
{
    if (!mHelicopter)
        return;

    glm::vec3& position = mTransform.mPosition;
    const glm::ivec2 blockDistance = GameMapManager::GetBlockDistance(position, GetTarget());
    const int distance = std::max(blockDistance.x, blockDistance.y);
    const float verticalStep = Convert::PixelsToMeters(VerticalSpeed);

    bool isDone = false;
    mPrevTransform = mTransform;
    switch (mState)
    {
        case eMissionHelicopterState_TurnToPlayer:
            isDone = TurnToTarget();
            mSpeed = isDone ? StartSpeed : 0;
        break;
        case eMissionHelicopterState_FlyToPlayer:
        case eMissionHelicopterState_FlyAway:
            isDone = (distance <= 1);
            if (!isDone)
            {
                mSpeed = std::min(mSpeed + 1, (mState == eMissionHelicopterState_FlyAway) ? MaxSpeedAway : MaxSpeedToPlayer);
            }
        break;
        case eMissionHelicopterState_GoDown:
            if (distance == 0)
            {
                mSpeed = std::max(mSpeed - 2, 0);
            }
            else if (mSpeed > StartSpeed)
            {
                --mSpeed;
            }
            if ((mSpeed == 0) && TurnToTarget())
            {
                isDone = (position.y <= gGameMap.GetHeightAtPosition(position) + Convert::PixelsToMeters(GroundDistance));
                position.y -= isDone ? 0.0f : verticalStep;
            }
        break;
        case eMissionHelicopterState_Wait:
            isDone = (--mWaitTicks < 0);
        break;
        case eMissionHelicopterState_GoUp:
        {
            const float maxHeight = Convert::MapUnitsToMeters(MAP_LAYERS_COUNT) + Convert::PixelsToMeters(RoofDistance);
            position.y = std::min(position.y + verticalStep, maxHeight);
            isDone = TurnToTarget() && (position.y == maxHeight);
            mSpeed = isDone ? StartSpeed : 0;
        }
        break;
        default:
        break;
    }

    if (isDone)
    {
        mState = (eMissionHelicopterState) (mState + 1);
        if (mState == eMissionHelicopterState_GoUp)
        {
            mPlayer->FollowVehicle(mHelicopter); // player stays and keeps control
        }
        else if (mState == eMissionHelicopterState_Finished)
        {
            mPlayer->HoldCamera(position);
        }
    }

    const glm::vec2 direction = mTransform.GetDirectionVector();
    position.x += direction.x * Convert::PixelsToMeters(mSpeed);
    position.z += direction.y * Convert::PixelsToMeters(mSpeed);
    mHelicopter->mPhysicsBody->SetLinearVelocity(direction * Convert::PixelsPerTickToMetersPerSecond((float) mSpeed)); // for camera

    const bool isGoingDown = (mState == eMissionHelicopterState_GoDown) || (mState == eMissionHelicopterState_Wait);
    mHelicopter->UpdateRotorSpeed(!isGoingDown, 1.0f);
}

void MissionHelicopter::UpdateFrame(float tickFraction)
{
    if (mHelicopter)
    {
        const Transform transform = InterpolateTransform(mPrevTransform, mTransform, tickFraction);
        mHelicopter->SetTransform(transform.mPosition, transform.mOrientation);
    }
}

bool MissionHelicopter::TurnToTarget()
{
    const glm::vec3 toTarget = GetTarget() - mTransform.mPosition;
    const int direction = Convert::OrientationToFix16(mTransform.mOrientation);
    const int targetDirection = Convert::VectorToFix16(Convert::MetersToFixed(glm::vec2(toTarget.x, toTarget.z)));
    const int difference = Convert::WrapFix16(targetDirection - direction + FIX16_HALF_TURN) - FIX16_HALF_TURN;
    mTransform.mOrientation = Convert::Fix16ToOrientation(direction + glm::clamp(difference, -TurnSpeed, TurnSpeed));
    return difference == 0;
}
