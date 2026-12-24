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

private:
    Pedestrian* mFollowPedestrian = nullptr;
    bool mIsHeld = false;
    glm::vec3 mHeldPosition;
};

//////////////////////////////////////////////////////////////////////////