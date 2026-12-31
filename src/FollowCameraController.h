#pragma once

#include "CameraController.h"

//////////////////////////////////////////////////////////////////////////

class FollowCameraController final: public CameraController
{
public:
    FollowCameraController();

    void SetFollowTarget(Pedestrian* pedestrian);

    // Look at this position until target gets to edge of screen
    void HoldPosition(const glm::vec3& position);
    void ReleasePosition();
    void FollowVehicle(Vehicle* vehicle);

    // Go to target at once
    void ResetCamera(int zoomBaseExtra = 0);

    // reset scene camera to defaults
    void Setup(GameCamera* gameCamera) override;
    void PostConfigureViewArea() override;

    // process events and advance controller logic for single frame
    void UpdateFrame() override;

    // process input event
    // @param inputEvent: Event data
    void InputEvent(KeyInputEvent& inputEvent) override;
    void InputEvent(MouseButtonInputEvent& inputEvent) override;
    void InputEvent(MouseMovedInputEvent& inputEvent) override;
    void InputEvent(MouseScrollInputEvent& inputEvent) override;
    void InputEventLost() override;

private:
    void SetupCameraProjection();

    // car, train, pedestrian or held position that camera follows, pixels
    struct CameraTarget
    {
        GameObject* mObject = nullptr; // null when position is held
        glm::ivec2 mPosition {0, 0};
        int mDepth = 0; // pixels below top of map
        int mSize = 0; // cars only
        glm::ivec2 mLookAhead {0, 0};
        int mSpeedHeight = 0;
        int mSpeedZoom = 0;
    };

    // value that moves to its target, its step changes each tick
    struct SmoothValue
    {
        int mValue = 0;
        int mStep = 0;

        void MoveTo(int target, int stepUp, int stepDown);
    };

    // view of one tick, meters
    struct CameraView
    {
        glm::vec2 mOffset {0.0f}; // from target, so view does not jitter between ticks
        float mHeight = 0.0f;
        float mZoom = 1.0f; // sets view angle
    };

    GameObject* GetTargetObject() const;
    glm::vec3 GetTargetPosition() const;
    CameraTarget GetTarget() const;
    void ChangeTarget(const CameraTarget& target);
    void UpdateCamera(const CameraTarget& target);
    void UpdateView(const CameraTarget& target);

private:
    Pedestrian* mFollowPedestrian = nullptr;
    VehicleHandle mFollowVehicle; // optional, camera follows it instead of pedestrian
    bool mIsHeld = false;
    glm::vec3 mHeldPosition;
    GameObject* mTargetObject = nullptr;
    glm::ivec2 mTargetPosition {0, 0};
    bool mIsTargetChanged = false; // until look-ahead goes back to target
    SmoothValue mLookAheadX;
    SmoothValue mLookAheadY;
    SmoothValue mSpeedHeight;
    SmoothValue mSpeedZoom;
    SmoothValue mZoomBase;
    SmoothValue mTargetDepth;

    // each frame draws view between these two
    CameraView mPrevView;
    CameraView mLastView;
    GameTicksCounter mTicks;
};

//////////////////////////////////////////////////////////////////////////