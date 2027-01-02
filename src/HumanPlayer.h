#pragma once

#include "GameDefs.h"
#include "CharacterController.h"
#include "AiCharacterController.h"
#include "InputActionsMapping.h"
#include "AudioListener.h"
#include "FollowCameraController.h"
#include "FreeLookCameraController.h"
#include "HUD.h"
#include "SfxDefs.h"
#include "Weapon.h"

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
    int mPhoneDelayTicks = 0; // mission phones do not ring for some time after player takes one
    int mRemoteCarWantedPoints = 0; // wanted points at start of remote control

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
    int GetWantedPoints() const { return mWantedPoints; }
    void AddWantedPoints(int points);
    void AddCrime(eCrime crime);
    int GetCrimesCount(eCrime crime) const { return mCrimes[crime]; }

    // Next crime of this type in this car counts later, one player can have only one delayed crime
    void SetDelayedCrime(Vehicle* car, eCrime crime, int ticks);
    // @returns true when crime does not count now
    bool TryDelayCrime(eCrime crime);

    glm::ivec2 GetMapBlock() const;

    // score is also money of player
    int GetScore() const { return mScore; }
    int GetScoreMultiplier() const { return mScoreMultiplier; }
    void IncScoreMultiplier() { ++mScoreMultiplier; }
    // @param points: Negative value takes points, score stays in range from 0 to GAME_MAX_SCORE
    void AddScore(int points);
    // Multiply points, add them to score and show them on map
    void AddScorePoints(long long points, const glm::vec3& position);

    int GetLives() const { return mLives; }
    void AddLife();
    // @returns false when player has no more lives
    bool LoseLife();

    bool HasJailCard() const { return mHasJailCard; }
    void GiveJailCard() { mHasJailCard = true; }

    // @param attacker: Can be other pedestrian or null
    void OnKillPedestrian(Pedestrian* pedestrian, const Pedestrian* attacker, ePedestrianDeathReason deathReason);
    void OnCrashCar(Vehicle* otherCar);
    void OnDestroyCar(const Vehicle* car);
    void OnStealCar(const Vehicle* car);
    // Player starts to drive a train, theft counts once per ride
    void OnStealTrain();
    void OnArrested();
    void OnDie();

    // Give weapon without ammunition limit, player cannot change it until time is over
    void StartKillFrenzy(eWeaponID weaponID, int ticks);
    bool IsKillFrenzy() const;
    // Kill frenzy with weapon or in car
    bool IsAnyKillFrenzy() const;
    int GetKillFrenzyTicks() const;
    void StopKillFrenzy();

    // Show big mission text and play its voice
    void ShowMissionMessage(int textID);
    void ShowPagerMessage(const std::string& messageText);
    // @param iconID: Arrow sprite
    void ShowMissionBriefing(const std::string& messageText, int iconID);
    void PlayVoice(SfxSampleIndex voiceIndex);

    void SetMissionTimer(eMissionTimer timer, int seconds);
    void StopMissionTimer(eMissionTimer timer);
    // @returns negative value when timer is off
    int GetMissionTimerTicks(eMissionTimer timer) const { return mMissionTimers[timer]; }
    // Call this on each game tick
    void UpdateMissionTimers();

    // Player cannot get in or out of cars
    void SetEnterExitLocked(bool isLocked) { mIsEnterExitLocked = isLocked; }

    // Mouse aiming control
    void SetMouseAiming(bool isEnabled);

    void SetRespawnTimer();
    void SetScreenViewArea(const Rect& screenViewArea);

    // Camera stays at this position while player is near it
    void HoldCamera(const glm::vec3& position) { mFollowCameraController.HoldPosition(position); }
    // Camera follows this vehicle instead of player
    void FollowVehicle(Vehicle* vehicle) { mFollowCameraController.FollowVehicle(vehicle); }
    void ReleaseCamera() { mFollowCameraController.ReleasePosition(); }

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
    void ApplyCheats(const GameCheats& cheats);

    // Deploy remote car from your current one
    bool StartRemoteCar();
    // Player controls own car again
    void ReturnRemoteControl();
    bool IsRemoteCarActive() const { return mRemoteCarActive; }

private:
    // Take next weapon that has ammo
    // @param step: 1 or -1
    void SwitchWeapon(int step);
    void EnterOrExitCar(bool alternative);

    // Find nearest car, character looks around from its own direction
    Vehicle* FindCarNearby() const;
    bool CanEnterCar(Vehicle* car, eCarSeat carSeat) const;
    // Get next point on way to door, it is corner of car when door is on other side
    glm::vec2 GetWayToCarDoor(const Vehicle* car, const glm::vec2& doorPosition) const;
    bool IsWayBesideCarFree(const Vehicle* car, const glm::vec2& start, const glm::vec2& end) const;
    // Get in when character is at door, else run to it
    void EnterOrWalkToCar(Vehicle* car, eCarSeat carSeat);
    void UpdateWalkToCar();
    void UpdateSlideOverCar();
    bool IsNearPoint(const glm::vec2& point, int distance) const;

    void Respawn();
    void ShowCrimesSinceArrest();

    // Find free pavement near base of service
    // @returns false when there is no such place
    bool FindRespawnPlace(eAccidentServise service, glm::vec3& outPosition, cxx::angle_t& outHeading) const;

    void StopRemoteCar();
    void UpdateRemoteCar();

    void ProcessRepetitiveActions();
    void ProcessInputAction(eInputAction action, bool isActivated);
    bool GetActionState(eInputAction action) const;
    // Get direction from stick, or from two opposite actions when stick is released, -1..1
    float GetActionsDirection(eInputAction negativeAction, eInputAction positiveAction, float stickDirection) const;
    // Get stick position without dead zone, -1..1
    float GetGamepadAxis(int axis, float deadZone) const;
    // Get trigger position without dead zone, 0..1
    float GetGamepadTrigger(int axis) const;

    void ShowLastDistrictLocation();
    void ChangeRadioTrack();

    void AddScoreEvent(eScoreEvent scoreEvent, int weight, const glm::vec3& position);

    void AddCrimeReport(eCrime crime);
    void UpdateDelayedCrime();
    void UpdateCrimeReports();
    void UpdateDistrictLocation();
    void UpdateMouseAiming();
    void UpdateRespawnTimer();
    void UpdateKillFrenzy();
    void UpdateCarAlarm();
    void UpdateRadioPreset();
    void UpdateRadioNoise();

private:
    int mRadioTuningSound = 0; // next radio tuning sound, 0 to 3
    int mRadioNoise = 0; // volume of radio noise, percent
    float mRadioNoiseTime = 0.0f; // game time of next change of radio noise
    int mLastDistrictIndex = -1; // district index where character was last time, -1 if there is no district
    std::string mLastDistrictSide;

    // report on police radio
    struct CrimeReport
    {
        SfxSampleIndex mCrimeSound;
        int mDistrictIndex;
        std::string mDistrictSide;
        float mTime; // game time when report starts
    };
    std::vector<CrimeReport> mCrimeReports;

    int mWantedPoints = 0;
    int mCrimesSinceArrest[eCrime_COUNT] = {};
    int mCrimes[eCrime_COUNT] = {}; // since start of level

    struct DelayedCrime
    {
        VehicleHandle mCar;
        VehicleHandle mHitCar; // only for crash
        eCrime mCrime = eCrime_COUNT;
        int mTicks = 0; // time from crime until it counts
        bool mIsCommitted = false;
    };
    std::optional<DelayedCrime> mDelayedCrime;

    int mScore = 0;
    int mScoreMultiplier = 1;
    int mLives = 4;
    bool mHasUnlimitedLives = false;
    bool mHasJailCard = false;
    eScoreEvent mLastScoreEvent = eScoreEvent_KillPedestrian;
    int mScoreComboCount = 0; // score events of same kind in a row
    float mLastScoreEventTime = 0.0f;

    float mKillFrenzyTime = 0.0f; // seconds left
    Weapon mWeaponBeforeKillFrenzy;
    float mCarAlarmTime = gGameParams.mCarAlarmDuration; // seconds left, next car gets rest of time after early exit
    int mMissionTimers[eMissionTimer_COUNT] { -1, -1 }; // ticks left

    float mRespawnTime = 0.0f;
    float mRemoteCarWaitTime = 0.0f; // time since RC car is destroyed
    bool mRemoteCarActive = false;
    bool mIsEnterExitLocked = false;
    bool mIsTrainStolen = false; // in current ride
    bool mUpdateInputs = false;
    bool mMouseAimingEnabled = false;

    AiCharacterController mWalkController; // moves character of player to car
    VehicleHandle mWalkCar; // optional, character goes to this car
    eCarSeat mWalkCarSeat = eCarSeat_Driver;
    glm::vec2 mWalkCarDoor; // position of door when car was seen last time

    FollowCameraController mFollowCameraController;
    FreeLookCameraController mFreeLookCameraController;
    CameraController* mCameraController = nullptr;
};
