#include "stdafx.h"
#include "FreeLookCameraController.h"
#include "TimeManager.h"

void FreeLookCameraController::Setup(GameCamera* gameCamera)
{
    debug_assert(gameCamera);
    mCamera = gameCamera;

    glm::vec3 cameraPosition = mCamera->mPosition;
    // set camera defaults
    mCamera->SetIdentity();
    SetupCameraProjection();
    mCamera->SetTopDownOrientation();
    mCamera->SetPosition(cameraPosition);

    ClearConstrols();
}

void FreeLookCameraController::UpdateFrame()
{
    float deltaTime = gTimeManager.mSystemFrameDelta;

    if (mMoveBackward || mMoveForward || mMoveLeft || mMoveRight)
    {
        glm::vec3 moveDirection {0.0f};
        if (mMoveForward)
        {
            moveDirection -= glm::normalize(glm::cross(mCamera->mRightDirection, SceneAxisY));
        }
        else if (mMoveBackward)
        {
            moveDirection += glm::normalize(glm::cross(mCamera->mRightDirection, SceneAxisY));
        }

        if (mMoveRight)
        {
            moveDirection += mCamera->mRightDirection;
        }
        else if (mMoveLeft)
        {
            moveDirection -= mCamera->mRightDirection;
        }
        moveDirection = glm::normalize(moveDirection) * mMoveSpeed * deltaTime;
        mCamera->Translate(moveDirection);
    }

    if (mMouseRotateCamera)
    {
        const float rotationAngle = 90.0f;
        if (mRotateDeltaY)
        {
            float angleRads = -glm::radians(glm::sign(mRotateDeltaY) * rotationAngle * deltaTime);
            glm::vec3 frontdir = glm::rotate(mCamera->mFrontDirection, angleRads, mCamera->mRightDirection);
            glm::vec3 updir = glm::normalize(glm::cross(mCamera->mRightDirection, frontdir)); 
            mCamera->SetOrientation(frontdir, mCamera->mRightDirection, updir);
        }

        if (mRotateDeltaX)
        {
            float angleRads = -glm::radians(glm::sign(mRotateDeltaX) * rotationAngle * deltaTime);
            glm::vec3 rightdir = glm::rotate(mCamera->mRightDirection, angleRads, SceneAxisY);
            glm::vec3 frontdir = glm::rotate(mCamera->mFrontDirection, angleRads, SceneAxisY);
            glm::vec3 updir = glm::normalize(glm::cross(rightdir, frontdir)); 
            mCamera->SetOrientation(frontdir, rightdir, updir);
        }   

        mRotateDeltaX = 0;
        mRotateDeltaY = 0;
    }

    if (mMousePanCamera && (mPanDeltaX || mPanDeltaY))
    {
        // move map with cursor, speed scales with camera height
        const float panScale = 0.002f * mCamera->mPosition.y;
        glm::vec3 rightDirection = mCamera->mRightDirection;
        rightDirection.y = 0.0f;
        if (glm::length(rightDirection) > 0.0f)
        {
            rightDirection = glm::normalize(rightDirection);
            const glm::vec3 forwardDirection = glm::cross(SceneAxisY, rightDirection);
            mCamera->Translate((-rightDirection * (float) mPanDeltaX + forwardDirection * (float) mPanDeltaY) * panScale);
        }
        mPanDeltaX = 0;
        mPanDeltaY = 0;
    }
}

void FreeLookCameraController::InputEvent(KeyInputEvent& inputEvent)
{
    if (inputEvent.mConsumed)
        return;

    if (inputEvent.mKeycode == eKeycode_W)
    {
        mMoveForward = inputEvent.mPressed;
    }

    if (inputEvent.mKeycode == eKeycode_S)
    {
        mMoveBackward = inputEvent.mPressed;
    }

    if (inputEvent.mKeycode == eKeycode_D)
    {
        mMoveRight = inputEvent.mPressed;
    }

    if (inputEvent.mKeycode == eKeycode_A)
    {
        mMoveLeft = inputEvent.mPressed;
    }
}

void FreeLookCameraController::InputEvent(MouseButtonInputEvent& inputEvent) 
{
    if (inputEvent.mConsumed)
        return;

    if (inputEvent.mButton == eMButton_LEFT)
    {
        mMouseRotateCamera = inputEvent.mPressed;
        if (mMouseRotateCamera)
        {
            mLastMouseX = gInputs.mCursorPositionX;
            mLastMouseY = gInputs.mCursorPositionY;
            mRotateDeltaX = 0;
            mRotateDeltaY = 0;
        }
    }
    else if (inputEvent.mButton == eMButton_RIGHT)
    {
        mMousePanCamera = inputEvent.mPressed;
        if (mMousePanCamera)
        {
            mLastMouseX = gInputs.mCursorPositionX;
            mLastMouseY = gInputs.mCursorPositionY;
            mPanDeltaX = 0;
            mPanDeltaY = 0;
        }
    }
}

void FreeLookCameraController::InputEvent(MouseMovedInputEvent& inputEvent)
{
    if (inputEvent.mConsumed)
        return;

    if (!mMouseRotateCamera && !mMousePanCamera)
        return;

    const int deltaX = inputEvent.mCursorPositionX - mLastMouseX;
    const int deltaY = inputEvent.mCursorPositionY - mLastMouseY;
    if (mMouseRotateCamera)
    {
        mRotateDeltaX = deltaX;
        mRotateDeltaY = deltaY;
    }
    if (mMousePanCamera)
    {
        mPanDeltaX += deltaX;
        mPanDeltaY += deltaY;
    }

    mLastMouseX = inputEvent.mCursorPositionX;
    mLastMouseY = inputEvent.mCursorPositionY;
}

void FreeLookCameraController::InputEvent(MouseScrollInputEvent& inputEvent)
{
    if (inputEvent.mConsumed)
        return;

    glm::vec3 position = mCamera->mPosition;
    position.y = glm::max(position.y + (0.5f * -inputEvent.mScrollY), MAP_LAYERS_COUNT * 1.0f);
    mCamera->SetPosition(position);
}

void FreeLookCameraController::InputEventLost()
{
    ClearConstrols();
}

void FreeLookCameraController::ClearConstrols()
{
    mMoveLeft = false;
    mMoveRight = false;
    mMoveForward = false;
    mMoveBackward = false;
    mMouseRotateCamera = false;
    mMousePanCamera = false;
    mRotateDeltaX = 0;
    mRotateDeltaY = 0;
    mPanDeltaX = 0;
    mPanDeltaY = 0;
}

void FreeLookCameraController::PostConfigureViewArea()
{
    cxx_assert(mCamera);

    if (mCamera)
    {
        SetupCameraProjection();
    }
}

void FreeLookCameraController::SetupCameraProjection()
{
    float screenAspect = (mCamera->mViewportRect.h > 0) ? ((mCamera->mViewportRect.w * 1.0f) / (mCamera->mViewportRect.h * 1.0f)) : 1.0f;
    mCamera->SetPerspectiveProjection(screenAspect, 60.0f, 0.1f, 1000.0f);
}
