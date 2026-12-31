#include "stdafx.h"
#include "FollowCameraController.h"
#include "PhysicsBody.h"
#include "CarnageGame.h"
#include "Pedestrian.h"
#include "GameObjectHelpers.h"
#include "TimeManager.h"
#include "Trains.h"

//////////////////////////////////////////////////////////////////////////

namespace
{
    // distances in pixels, speeds in pixels per tick
    const int CameraBase = 300; // base height and base zoom
    const int StartZoomBaseExtra = -204; // camera zooms in after level start
    const int MaxStep = 16;
    const int MinSpeed = 8;
    const int MaxSpeed = 48;
    const int CarSpeedScale = 3;
    const int TrainSpeedScale = 10;
    const std::vector<int> FastZoomCarModels = {eVehicle_Juggernaut, 33}; // speed of these cars counts 3 times
    const int LookAheadScale = 10;
    const int SpeedHeightScale = 4;
    const int SpeedZoomScale = 2;
    const int DeadZoomIn = 300;
    const int MinHeight = 16;
    const int MaxHeight = 716;
    const int MinZoom = 60;
    const int MaxZoom = 500;
    const int ViewHalfWidth = 160;
    const int ViewHalfHeight = 120;
    const int EdgeMarginScale = 2;
    const int MinEdgeSize = 64;
    const int LongCarLength = 100;
}

//////////////////////////////////////////////////////////////////////////

void FollowCameraController::SmoothValue::MoveTo(int target, int stepUp, int stepDown)
{
    int nextValue = mValue + (mStep >> 1);
    if ((mValue < target) && (nextValue < target))
    {
        mStep = std::min(mStep + stepUp, MaxStep);
    }
    else if ((mValue >= target) && (nextValue > target))
    {
        mStep = std::max(mStep - stepDown, -MaxStep);
    }
    else
    {
        nextValue = target;
        mStep = 0;
    }
    mValue = nextValue;
}

FollowCameraController::FollowCameraController()
{
}

void FollowCameraController::Setup(GameCamera* gameCamera)
{
    debug_assert(gameCamera);
    mCamera = gameCamera;
    mTicks.Reset();
    if (mFollowPedestrian)
    {
        ResetCamera(StartZoomBaseExtra);
    }

    // set camera defaults
    mCamera->SetIdentity();
    SetupCameraProjection();
    mCamera->SetTopDownOrientation();
}

void FollowCameraController::UpdateFrame()
{
    if (mFollowPedestrian == nullptr)
        return;

    if (mIsHeld && !mFollowVehicle)
    {
        cxx::aabbox2d_t heldArea = mCamera->mOnScreenMapArea;
        heldArea.mMin += METERS_PER_MAP_UNIT;
        heldArea.mMax -= METERS_PER_MAP_UNIT;
        mIsHeld = heldArea.contains(mFollowPedestrian->mTransformSmooth.GetPosition2());
    }

    const CameraTarget target = GetTarget();
    if (target.mObject != mTargetObject)
    {
        ChangeTarget(target);
    }

    mTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mTicks.NextTick())
    {
        UpdateCamera(target);
        UpdateView(target);
    }

    const float tickFraction = mTicks.GetTickFraction();
    const glm::vec3 targetPosition = GetTargetPosition();
    const glm::vec2 position = glm::vec2(targetPosition.x, targetPosition.z) + glm::lerp(mPrevView.mOffset, mLastView.mOffset, tickFraction);
    mCamera->SetPosition(glm::vec3(position.x, glm::lerp(mPrevView.mHeight, mLastView.mHeight, tickFraction), position.y));
    SetupCameraProjection();
}

void FollowCameraController::ResetCamera(int zoomBaseExtra)
{
    mIsHeld = false;

    const CameraTarget target = GetTarget();
    mTargetObject = target.mObject;
    mTargetPosition = target.mPosition;
    mLookAheadX = {0};
    mLookAheadY = {0};
    mSpeedHeight = {target.mSpeedHeight};
    mSpeedZoom = {target.mSpeedZoom};
    mZoomBase = {CameraBase + zoomBaseExtra};
    mTargetDepth = {target.mDepth};
    mIsTargetChanged = false;

    UpdateView(target);
    mPrevView = mLastView;
}

GameObject* FollowCameraController::GetTargetObject() const
{
    if (mIsHeld)
        return nullptr;

    if (mFollowVehicle)
        return mFollowVehicle;

    if (mFollowPedestrian->mRemoteCar)
        return mFollowPedestrian->mRemoteCar;

    if (mFollowPedestrian->IsCarPassenger())
        return mFollowPedestrian->mCurrentCar;

    if (mFollowPedestrian->IsTrainPassenger())
        return gTrains.GetFirstCarriage(mFollowPedestrian->mTrainCarriage);

    return mFollowPedestrian;
}

glm::vec3 FollowCameraController::GetTargetPosition() const
{
    return mIsHeld ? mHeldPosition : GetTargetObject()->mTransformSmooth.mPosition;
}

FollowCameraController::CameraTarget FollowCameraController::GetTarget() const
{
    CameraTarget target;
    const glm::vec3 position = GetTargetPosition();
    target.mObject = GetTargetObject();
    target.mPosition = Convert::MetersToPixels(glm::vec2(position.x, position.z));
    target.mDepth = MAP_LAYERS_COUNT * PIXELS_PER_MAP_UNIT - Convert::MetersToPixels(position.y);

    int speed = 0;
    if (Vehicle* car = ToVehicle(target.mObject))
    {
        target.mDepth -= car->mGroundClearancePixels;
        speed = car->GetSpeedPixels() * ((car == mFollowVehicle) ? 1 : CarSpeedScale);
        if (cxx::contains(FastZoomCarModels, (int) car->mCarInfo->mModelID))
        {
            speed *= CarSpeedScale;
        }

        int length = Convert::MetersToPixels(car->mCarInfo->mDimensions.z);
        if (length > LongCarLength)
        {
            length /= 2;
        }
        target.mSize = std::max(Convert::MetersToPixels(car->mCarInfo->mDimensions.x), length);
    }
    else if (target.mObject == mFollowPedestrian)
    {
        speed = (int) Convert::MetersPerSecondToPixelsPerTick(glm::length(mFollowPedestrian->mPhysicsBody->GetLinearVelocity()));
    }
    else if (target.mObject)
    {
        speed = gTrains.GetTrainSpeed(mFollowPedestrian->mTrainCarriage) * TrainSpeedScale;
    }

    if (target.mObject && (target.mObject != mFollowPedestrian))
    {
        // car that stands still has no look-ahead, car that drives back looks forward too
        const int direction = Convert::OrientationToFix16(target.mObject->mTransformSmooth.mOrientation);
        target.mLookAhead = (Convert::Fix16ToVector(direction) * std::min(speed, MaxSpeed) * LookAheadScale) >> 16;
    }
    speed = glm::clamp(speed, MinSpeed, MaxSpeed);
    target.mSpeedHeight = -speed * SpeedHeightScale;
    target.mSpeedZoom = speed * SpeedZoomScale;
    return target;
}

void FollowCameraController::ChangeTarget(const CameraTarget& target)
{
    mTargetObject = target.mObject;

    // view stays at same place
    const glm::ivec2 targetShift = mTargetPosition - target.mPosition;
    mLookAheadX.mValue += targetShift.x;
    mLookAheadY.mValue += targetShift.y;
    mPrevView.mOffset += Convert::PixelsToMeters(targetShift);
    mLastView.mOffset += Convert::PixelsToMeters(targetShift);
    for (SmoothValue* currValue: {&mLookAheadX, &mLookAheadY, &mSpeedHeight, &mSpeedZoom, &mZoomBase, &mTargetDepth})
    {
        currValue->mStep = 0;
    }
    mIsTargetChanged = true;
}

void FollowCameraController::UpdateCamera(const CameraTarget& target)
{
    mTargetPosition = target.mPosition;

    glm::ivec2 lookAhead (0, 0);
    int speedHeight = target.mSpeedHeight;
    int speedZoom = target.mSpeedZoom;
    int zoomBase = CameraBase;
    int targetDepth = target.mDepth;
    if (!mIsTargetChanged)
    {
        lookAhead = target.mLookAhead;
        if (mFollowPedestrian->IsDead() || mFollowPedestrian->IsDies())
        {
            speedHeight = mSpeedHeight.mValue;
            speedZoom -= DeadZoomIn;
        }
        else if ((target.mObject == mFollowPedestrian) && mFollowPedestrian->IsFalling())
        {
            zoomBase = mZoomBase.mValue;
            targetDepth = mTargetDepth.mValue;
        }
    }

    const int lookAheadStep = mIsTargetChanged ? 1 : 4;
    const int baseStep = mIsTargetChanged ? 1 : 2;
    mLookAheadX.MoveTo(lookAhead.x, lookAheadStep, lookAheadStep);
    mLookAheadY.MoveTo(lookAhead.y, lookAheadStep, lookAheadStep);
    mSpeedHeight.MoveTo(speedHeight, 2, 1);
    mSpeedZoom.MoveTo(speedZoom, 2, 1);
    mZoomBase.MoveTo(zoomBase, baseStep, 1);
    mTargetDepth.MoveTo(targetDepth, baseStep, 1);

    if ((mLookAheadX.mValue == 0) && (mLookAheadY.mValue == 0))
    {
        mIsTargetChanged = false;
    }
}

void FollowCameraController::UpdateView(const CameraTarget& target)
{
    glm::ivec2 offset (mLookAheadX.mValue, mLookAheadY.mValue);
    const int height = glm::clamp(CameraBase - mSpeedHeight.mValue - mTargetDepth.mValue, MinHeight, MaxHeight);
    const int zoom = glm::clamp(mZoomBase.mValue - mSpeedZoom.mValue, MinZoom, MaxZoom);

    // target stays inside view, away from its edges
    if (!mIsTargetChanged)
    {
        const int edgeMargin = EdgeMarginScale * std::max(MinEdgeSize, target.mSize);
        const int halfWidth = ((mTargetDepth.mValue + height) * ViewHalfWidth) / zoom;
        const glm::ivec2 halfSize = glm::max(glm::ivec2(halfWidth, (halfWidth * ViewHalfHeight) / ViewHalfWidth) - edgeMargin, 0);
        offset = glm::clamp(offset, -halfSize, halfSize);
    }

    mLookAheadX.mValue = offset.x;
    mLookAheadY.mValue = offset.y;
    mSpeedZoom.mValue = mZoomBase.mValue - zoom;
    mSpeedHeight.mValue = CameraBase - mTargetDepth.mValue - height;

    // camera is above top of map
    mPrevView = mLastView;
    mLastView.mOffset = Convert::PixelsToMeters(offset);
    mLastView.mHeight = Convert::MapUnitsToMeters(MAP_LAYERS_COUNT) + Convert::PixelsToMeters(height);
    mLastView.mZoom = (float) zoom;
}

void FollowCameraController::InputEvent(KeyInputEvent& inputEvent)
{
}

void FollowCameraController::InputEvent(MouseButtonInputEvent& inputEvent)
{
}

void FollowCameraController::InputEvent(MouseMovedInputEvent& inputEvent)
{
}

void FollowCameraController::InputEvent(MouseScrollInputEvent& inputEvent)
{
}

void FollowCameraController::SetFollowTarget(Pedestrian* pedestrian)
{
    mFollowPedestrian = pedestrian;
}

void FollowCameraController::HoldPosition(const glm::vec3& position)
{
    mIsHeld = true;
    mHeldPosition = position;
}

void FollowCameraController::ReleasePosition()
{
    mIsHeld = false;
}

void FollowCameraController::FollowVehicle(Vehicle* vehicle)
{
    mFollowVehicle = vehicle;
}

void FollowCameraController::InputEventLost()
{
}

void FollowCameraController::PostConfigureViewArea()
{
    cxx_assert(mCamera);

    if (mCamera)
    {
        SetupCameraProjection();
    }
}

void FollowCameraController::SetupCameraProjection()
{
    float screenAspect = (mCamera->mViewportRect.h > 0) ? ((mCamera->mViewportRect.w * 1.0f) / (mCamera->mViewportRect.h * 1.0f)) : 1.0f;
    // narrow view of split screen shows more map above and below target
    const float viewHalfHeight = std::max((float) ViewHalfHeight, ViewHalfWidth / screenAspect);
    const float zoom = glm::lerp(mPrevView.mZoom, mLastView.mZoom, mTicks.GetTickFraction());
    mCamera->SetPerspectiveProjection(screenAspect, glm::degrees(2.0f * std::atan(viewHalfHeight / zoom)), 0.1f, 300.0f);
}
