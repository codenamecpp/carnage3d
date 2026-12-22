#pragma once

#include "GameDefs.h"
#include "CharacterController.h"
#include "InputActionsMapping.h"
#include "AudioListener.h"
#include "FollowCameraController.h"
#include "FreeLookCameraController.h"
#include "HUD.h"

//////////////////////////////////////////////////////////////////////////

enum ePlayerCameraMode
{
    ePlayerCameraMode_Follow, // default
    ePlayerCameraMode_FreeLook, // debug
};

//////////////////////////////////////////////////////////////////////////

// Contains human player related information but also processes character controller logic
class HumanPlayer final: public CharacterController
{
public:
    // readonly
    InputActionsMapping mActionsMapping;
    glm::vec3 mSpawnPosition;
    AudioListener* mAudioListener = nullptr;
    GameCamera mViewCamera;
    HUD mHUD;

public:
    HumanPlayer(Pedestrian* character);
    ~HumanPlayer();

    void EnterGameScenario();
    void LeaveGameScenario();

    // override CharacterController
    void OnCharacterUpdateFrame() override;

    // Get or set current police attention level
    int GetWantedLevel() const;
    void SetWantedLevel(int wantedLevel);

    // score is also money of player
    int GetScore() const { return mScore; }
    int GetScoreMultiplier() const { return mScoreMultiplier; }
    // @param points: Negative value takes points, score stays in range from 0 to GAME_MAX_SCORE
    void AddScore(int points);

    void OnKillPedestrian(Pedestrian* pedestrian);

    // Mouse aiming control
    void SetMouseAiming(bool isEnabled);
    bool IsMouseAmingEnabled() const;

    void SetRespawnTimer();
    void SetScreenViewArea(const Rect& screenViewArea);

    // process players inputs
    // @param inputEvent: Event data
    void InputEvent(KeyInputEvent& inputEvent);
    void InputEvent(GamepadInputEvent& inputEvent);
    void InputEvent(MouseButtonInputEvent& inputEvent);
    void InputEvent(MouseMovedInputEvent& inputEvent);
    void InputEvent(MouseScrollInputEvent& inputEvent);
    void InputEventLost();

    // public for debug purposes
    void SetCurrentCameraMode(ePlayerCameraMode cameraMode);
    ePlayerCameraMode GetCurrentCameraMode() const;

    // cheats
    void Cheat_GiveAllAmmunitions();

    // Deploy remote car from your current one
    bool StartRemoteCar();

private:
    void SwitchNextWeapon();
    void SwitchPrevWeapon();
    void EnterOrExitCar(bool alternative);

    void Respawn();

    void StopRemoteCar();
    void UpdateRemoteCar();

    void ProcessRepetitiveActions();
    void ProcessInputAction(eInputAction action, bool isActivated);
    bool GetActionState(eInputAction action) const;
    // Value of two opposite actions in -1..1, the analog stick overrides the mapped buttons when deflected
    float GetActionValue(eInputAction negativeAction, eInputAction positiveAction, float analogValue) const;
    // Left stick of the gamepad assigned to this player with the deadzone applied
    glm::vec2 GetGamepadLeftStick() const;
    // Right stick of the gamepad assigned to this player with the deadzone applied
    glm::vec2 GetGamepadRightStick() const;
    // Travel of a trigger axis in 0..1
    float GetGamepadTrigger(int axis) const;

    void ShowLastDistrictLocation();

    void AddScoreEvent(eScoreEvent scoreEvent, int basePoints, int weight, const glm::vec3& position);

    void UpdateDistrictLocation();
    void UpdateAbsoluteAiming();
    void UpdateRespawnTimer();

private:
    int mLastDistrictIndex = 0; // district index where character was last time
    int mWantedLevel = 0; // current police attention level

    int mScore = 0;
    int mScoreMultiplier = 1;
    eScoreEvent mLastScoreEvent = eScoreEvent_KillPedestrian;
    int mScoreComboCount = 0; // score events of same kind in a row
    float mLastScoreEventTime = 0.0f;

    float mRespawnTime = 0.0f;
    float mRemoteCarWaitTime = 0.0f; // time since RC car is destroyed
    bool mRemoteCarActive = false;
    bool mUpdateInputs = false;
    bool mMouseAimingEnabled = false;

    FollowCameraController mFollowCameraController;
    FreeLookCameraController mFreeLookCameraController;
    CameraController* mCameraController = nullptr;
};
