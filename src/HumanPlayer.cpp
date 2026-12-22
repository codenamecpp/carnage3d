#include "stdafx.h"
#include "HumanPlayer.h"
#include "Pedestrian.h"
#include "PhysicsManager.h"
#include "PhysicsBody.h"
#include "PhysicsDefs.h"
#include "Vehicle.h"
#include "GameObjectsManager.h"
#include "GameMapManager.h"
#include "CarnageGame.h"
#include "TimeManager.h"
#include "AudioDevice.h"
#include "DebugRenderer.h"
#include "RenderingManager.h"

//////////////////////////////////////////////////////////////////////////

static const float GamepadAxisDeadZone = 0.1f;

// Forward left stick deflection from which the character uses the run state and animation;
// below it the analog pace walks
static const float GamepadRunDeflection = 2.0f / 3.0f;

// Right stick deflection above which the stick aims at an absolute direction instead of being ignored
static const float GamepadAimDeflection = 0.5f;

// Removes the deadzone and rescales the remaining range to 0..1
static float ApplyGamepadDeadZone(float axisValue, float deadZone)
{
    const float magnitude = ::fabs(axisValue);
    if (magnitude <= deadZone)
        return 0.0f;

    return ((magnitude - deadZone) / (1.0f - deadZone)) * ((axisValue < 0.0f) ? -1.0f : 1.0f);
}

//////////////////////////////////////////////////////////////////////////

HumanPlayer::HumanPlayer(Pedestrian* character)
    : CharacterController(character, eCharacterControllerType_Human)
    , mLastDistrictIndex()
{
    mAudioListener = gAudioDevice.CreateAudioListener();
    debug_assert(mAudioListener);

    if (mCharacter)
    {
        Cheat_GiveAllAmmunitions();
    }
}

HumanPlayer::~HumanPlayer()
{
    if (mAudioListener)
    {
        gAudioDevice.DestroyAudioListener(mAudioListener);
        mAudioListener = nullptr;
    }
}

void HumanPlayer::EnterGameScenario()
{
    debug_assert(mCharacter);
    if (mCharacter)
    {
        mSpawnPosition = mCharacter->mTransform.mPosition;
        mFollowCameraController.SetFollowTarget(mCharacter);
        mHUD.InitHUD(this);
    }
    gRenderManager.AttachRenderView(&mViewCamera);
}

void HumanPlayer::LeaveGameScenario()
{
    mHUD.DeinitHUD();
    gRenderManager.DetachRenderView(&mViewCamera);
}

void HumanPlayer::SetCurrentCameraMode(ePlayerCameraMode cameraMode)
{
    CameraController* newController = (cameraMode == ePlayerCameraMode_Follow) ?
        (CameraController*) &mFollowCameraController :
        (CameraController*) &mFreeLookCameraController;

    if (mCameraController == newController)
        return;

    mCameraController = newController;
    if (mCameraController)
    {
        mCameraController->Setup(&mViewCamera);
    }
}

ePlayerCameraMode HumanPlayer::GetCurrentCameraMode() const
{
    if (mCameraController == &mFollowCameraController)
        return ePlayerCameraMode_Follow;

    debug_assert(mCameraController == &mFreeLookCameraController);
    return ePlayerCameraMode_FreeLook;
}

void HumanPlayer::OnCharacterUpdateFrame()
{
    UpdateRemoteCar();

    if (mCameraController)
    {
        mCameraController->UpdateFrame();
    }

    mViewCamera.ComputeViewBounds2();

    if (mCharacter->GetWeapon().IsOutOfAmmunition())
    {
        SwitchPrevWeapon();
    }

    if (mCharacter->IsDead())
    {
        UpdateRespawnTimer();
    }

    ProcessRepetitiveActions();

    UpdateDistrictLocation();

    // update audio listener location
    if (mAudioListener)
    {
        mAudioListener->SetPosition(mViewCamera.mPosition);
    }
}

void HumanPlayer::InputEvent(MouseButtonInputEvent& inputEvent)
{
    if (mCameraController)
    {
        mCameraController->InputEvent(inputEvent);
    }
}

void HumanPlayer::InputEvent(MouseMovedInputEvent& inputEvent)
{
    if (mCameraController)
    {
        mCameraController->InputEvent(inputEvent);
    }
}

void HumanPlayer::InputEvent(MouseScrollInputEvent& inputEvent)
{
    if (mCameraController)
    {
        mCameraController->InputEvent(inputEvent);
    }
}

void HumanPlayer::InputEvent(KeyInputEvent& inputEvent)
{
    debug_assert(mCharacter);

    if (mCameraController)
    {
        mCameraController->InputEvent(inputEvent);
    }

    eInputActionsGroup actionGroup = mCharacter->IsCarPassenger() ? eInputActionsGroup_InCar : eInputActionsGroup_OnFoot;
    eInputAction action = mActionsMapping.GetAction(actionGroup, inputEvent.mKeycode);
    if (action == eInputAction_null)
    {
        // try commons
        action = mActionsMapping.GetAction(eInputActionsGroup_Common, inputEvent.mKeycode);
    }

    if (action != eInputAction_null)
    {
        ProcessInputAction(action, inputEvent.mPressed);
        inputEvent.SetConsumed();
    }

    // handle special keys
    if (inputEvent.HasPressed(eKeycode_F9))
    {
        ShowLastDistrictLocation();
        inputEvent.SetConsumed();
    }
}

void HumanPlayer::InputEvent(GamepadInputEvent& inputEvent)
{
    debug_assert(mCharacter);

    if (inputEvent.mGamepad != mActionsMapping.mGamepadID)
        return;

    eInputActionsGroup actionGroup = mCharacter->IsCarPassenger() ? eInputActionsGroup_InCar : eInputActionsGroup_OnFoot;
    eInputAction action = mActionsMapping.GetAction(actionGroup, inputEvent.mButton);
    if (action == eInputAction_null)
    {
        // try commons
        action = mActionsMapping.GetAction(eInputActionsGroup_Common, inputEvent.mButton);
    }

    if (action != eInputAction_null)
    {
        ProcessInputAction(action, inputEvent.mPressed);
        inputEvent.SetConsumed();
    }
}

void HumanPlayer::InputEventLost()
{
    if (mCameraController)
    {
        mCameraController->InputEventLost();
    }

    // reset actions
    mCtlState.Clear();
    mUpdateInputs = false;
}

void HumanPlayer::ProcessInputAction(eInputAction action, bool isActivated)
{
    switch (action)
    {
        case eInputAction_SteerLeft:
        case eInputAction_TurnLeft:
        case eInputAction_SteerRight:
        case eInputAction_TurnRight:
        case eInputAction_Run:
        case eInputAction_Accelerate:
        case eInputAction_Reverse:
        case eInputAction_WalkBackward:
        case eInputAction_WalkForward:
        case eInputAction_Jump:
        case eInputAction_HandBrake:
        case eInputAction_Shoot:
        case eInputAction_Special:
            // those are updating in ProcessRepetitiveActions
        break;

        case eInputAction_Horn:
            if (isActivated && mCharacter->IsCarPassenger())
            {
                Vehicle* currentCar = mCharacter->mCurrentCar;
                if (currentCar->GetCarDriver() == mCharacter)
                {
                    currentCar->EnableEmergencyLights(!currentCar->IsEmergencyLightsEnabled());
                }
            }
        break;

        case eInputAction_FireCarWeapon:
            if (isActivated && mCharacter->mRemoteCar)
            {
                DamageInfo damageInfo;
                damageInfo.SetExplosionDamage(nullptr);
                mCharacter->mRemoteCar->ReceiveDamage(damageInfo);
            }
        break;

        case eInputAction_NextWeapon:
            if (isActivated)
            {
                SwitchNextWeapon();
            }
        break;

        case eInputAction_PrevWeapon:
            if (isActivated)
            {
                SwitchPrevWeapon();
            }
        break;

        case eInputAction_EnterCar:
        case eInputAction_LeaveCar:
        case eInputAction_EnterCarAsPassenger:
            if (isActivated)
            {
                EnterOrExitCar(action == eInputAction_EnterCarAsPassenger);
            }
        break;

        default:
            debug_assert(false);
        break;
    }

    mUpdateInputs = true;
}

int HumanPlayer::GetWantedLevel() const
{
    return mWantedLevel;
}

void HumanPlayer::SetWantedLevel(int wantedLevel)
{
    debug_assert(wantedLevel <= GAME_MAX_WANTED_LEVEL);
    mWantedLevel = wantedLevel;
}

void HumanPlayer::AddScore(int points)
{
    const long long score = (long long) mScore + points;
    mScore = (int) glm::clamp<long long>(score, 0, GAME_MAX_SCORE);
}

void HumanPlayer::AddScoreEvent(eScoreEvent scoreEvent, int basePoints, int weight, const glm::vec3& position)
{
    const bool isComboContinued = (mScoreComboCount > 0) && (mLastScoreEvent == scoreEvent) &&
        ((mLastScoreEventTime + gGameParams.mGameScoreComboTime) >= gTimeManager.mGameTime);

    mLastScoreEvent = scoreEvent;
    mLastScoreEventTime = gTimeManager.mGameTime;
    mScoreComboCount = isComboContinued ? (mScoreComboCount + 1) : 1;

    // pedestrian kills grow linearly, other events double on each repeat
    long long combo = (long long) mScoreComboCount * weight;
    if (scoreEvent != eScoreEvent_KillPedestrian)
    {
        combo = (long long) weight << std::min(mScoreComboCount - 1, 32);
    }
    const long long points = std::min<long long>(combo * basePoints * mScoreMultiplier, GAME_MAX_SCORE);
    AddScore((int) points);
    mHUD.ShowScorePoints((int) points, position);

    if ((scoreEvent == eScoreEvent_KillHareKrishna) && (mScoreComboCount == gGameParams.mTrafficHareKrishnasGroupSize))
    {
        const int bonusPoints = gGameParams.mBonusScoreForGouranga * mScoreMultiplier;
        AddScore(bonusPoints);
        mHUD.ShowScorePoints(bonusPoints, position);
        mHUD.ShowBigFontMessage(eHUDBigFontMessage_Gouranga);
    }
}

void HumanPlayer::OnKillPedestrian(Pedestrian* pedestrian)
{
    debug_assert(pedestrian);

    eScoreEvent scoreEvent = eScoreEvent_KillPedestrian;
    int basePoints = gGameParams.mScoreForKillPedestrian;
    switch (pedestrian->mPedestrianTypeID)
    {
        case ePedestrianType_Player1:
        case ePedestrianType_Player2:
        case ePedestrianType_Player3:
        case ePedestrianType_Player4:
            scoreEvent = eScoreEvent_KillPlayer;
            basePoints = gGameParams.mScoreForKillPlayer;
        break;
        case ePedestrianType_Police:
            scoreEvent = eScoreEvent_KillPolice;
            basePoints = gGameParams.mScoreForKillPolice;
        break;
        case ePedestrianType_HareKrishnasGang:
            scoreEvent = eScoreEvent_KillHareKrishna;
        break;
        default:
        break;
    }

    int weight = 1;
    const Vehicle* car = mCharacter->mCurrentCar;
    if (pedestrian->mDeathReason == ePedestrianDeathReason_BlownUp)
    {
        weight = 3;
    }
    else if (car && ((car->mCarInfo->mModelID == eVehicle_Police) || (car->mCarInfo->mModelID == eVehicle_Ambulance) || (car->mCarInfo->mModelID == eVehicle_FireTruck)))
    {
        weight = 2;
    }
    else if (pedestrian->mDeathReason == ePedestrianDeathReason_Fried)
    {
        weight = 10;
    }
    AddScoreEvent(scoreEvent, basePoints, weight, pedestrian->mTransform.mPosition);
}

void HumanPlayer::SwitchNextWeapon()
{
    int nextWeaponIndex = (mCharacter->mCurrentWeapon + 1) % eWeapon_COUNT;
    for (; nextWeaponIndex != mCharacter->mCurrentWeapon; )
    {
        eWeaponID weaponID = (eWeaponID) nextWeaponIndex;
        if (!mCharacter->mWeapons[weaponID].IsOutOfAmmunition())
        {
            mCharacter->ChangeWeapon(weaponID);
            return;
        }
        nextWeaponIndex = (nextWeaponIndex + 1) % eWeapon_COUNT;
    }
}

void HumanPlayer::SwitchPrevWeapon()
{
    int nextWeaponIndex = mCharacter->mCurrentWeapon == 0 ? (eWeapon_COUNT - 1) : (mCharacter->mCurrentWeapon - 1);
    for (; nextWeaponIndex != mCharacter->mCurrentWeapon; )
    {
        eWeaponID weaponID = (eWeaponID) nextWeaponIndex;
        if (!mCharacter->mWeapons[weaponID].IsOutOfAmmunition())
        {
            mCharacter->ChangeWeapon(weaponID);
            return;
        }
        nextWeaponIndex = nextWeaponIndex == 0 ? (eWeapon_COUNT - 1) : (nextWeaponIndex - 1);
    }
}

void HumanPlayer::EnterOrExitCar(bool alternative)
{
    if (Vehicle* remoteCar = mCharacter->mRemoteCar)
    {
        if (remoteCar->GetSpeedPixels() > 4)
            return;

        StopRemoteCar();
        remoteCar->MarkForDeletion();
    }

    if (mCharacter->IsCarPassenger())
    {
        mCharacter->LeaveCar();
        return;
    }

    PhysicsQueryResult queryResults;

    glm::vec3 pos = mCharacter->mPhysicsBody->GetPosition();
    glm::vec2 posA { pos.x, pos.z };
    glm::vec2 posB = posA + (mCharacter->mPhysicsBody->GetSignVector() * gGameParams.mPedestrianSpotTheCarDistance);

    gPhysics.QueryObjectsLinecast(posA, posB, queryResults, CollisionGroup_Car);

    // process all cars
    for (int iElement = 0; iElement < queryResults.mElementsCount; ++iElement)
    {
        PhysicsBody* physicsBody = queryResults.mElements[iElement].mPhysicsObject;
        debug_assert(physicsBody);
        debug_assert(physicsBody->mGameObject);
        debug_assert(physicsBody->mGameObject->IsVehicleClass());

        Vehicle* carObject = (Vehicle*) physicsBody->mGameObject;
        if (carObject->IsModelCar())
            continue;

        eCarSeat carSeat = alternative ? eCarSeat_Passenger : eCarSeat_Driver;
        if (carObject->IsSeatPresent(carSeat))
        {
            mCharacter->EnterCar(carObject, carSeat);
        }
        return;
    }
}

bool HumanPlayer::StartRemoteCar()
{
    if (mRemoteCarActive || !mCharacter->IsCarDriver())
        return false;

    Vehicle* ownCar = mCharacter->mCurrentCar;
    Vehicle* remoteCar = gGameObjectsManager.CreateVehicle(ownCar->mTransform.mPosition, ownCar->mTransform.mOrientation, eVehicle_ModelCar);
    if (remoteCar == nullptr)
        return false;

    ownCar->SetStatic(true);
    remoteCar->mGroundClearancePixels = 1;
    remoteCar->mRemoteDriver = mCharacter;
    mCharacter->mRemoteCar = remoteCar;
    mRemoteCarActive = true;
    mRemoteCarWaitTime = 0.0f;
    return true;
}

void HumanPlayer::StopRemoteCar()
{
    if (Vehicle* remoteCar = mCharacter->mRemoteCar)
    {
        remoteCar->mRemoteDriver = nullptr;
    }
    mCharacter->mRemoteCar.reset();
    mRemoteCarActive = false;
}

void HumanPlayer::UpdateRemoteCar()
{
    if (!mRemoteCarActive)
        return;

    if (mCharacter->IsDead())
    {
        StopRemoteCar();
        return;
    }

    Vehicle* remoteCar = mCharacter->mRemoteCar;
    if (remoteCar && !remoteCar->IsMarkedForDeletion() && !remoteCar->IsWrecked() && !remoteCar->IsCriticalDamageState())
        return;

    // control goes back after delay if model is destroyed
    mRemoteCarWaitTime += gTimeManager.mGameFrameDelta;
    if (mRemoteCarWaitTime < (100.0f / GTA_TICKS_PER_SECOND))
        return;

    StopRemoteCar();
    if (!mCharacter->IsCarPassenger())
        return;

    mCharacter->mCurrentCar->SetStatic(false);
    if (remoteCar && !remoteCar->IsMarkedForDeletion() && !remoteCar->IsBurn())
    {
        remoteCar->MarkForDeletion();
    }
}

void HumanPlayer::Respawn()
{
    SetWantedLevel(GAME_MAX_WANTED_LEVEL);//todo
    mLastDistrictIndex = 0;
    mRespawnTime = 0.0f;

    // todo : exit from car

    mCharacter->HandleDespawn();
    mCharacter->mObjectFlags = (mCharacter->mObjectFlags & ~GameObjectFlags_Invisible); // drowned player is hidden
    mCharacter->SetPosition(mSpawnPosition);
    mCharacter->HandleSpawn();

    Cheat_GiveAllAmmunitions();
}

void HumanPlayer::ProcessRepetitiveActions()
{
    const glm::vec2 leftStick = GetGamepadLeftStick();
    const glm::vec2 rightStick = GetGamepadRightStick();
    const float throttleTrigger = GetGamepadTrigger(GLFW_GAMEPAD_AXIS_RIGHT_TRIGGER);
    const float brakeTrigger = GetGamepadTrigger(GLFW_GAMEPAD_AXIS_LEFT_TRIGGER);

    // stick and trigger movement produce no button event, so they have to claim the inputs on their own
    if ((leftStick.x != 0.0f) || (leftStick.y != 0.0f) || (rightStick.x != 0.0f) || (rightStick.y != 0.0f) ||
        (throttleTrigger > 0.0f) || (brakeTrigger > 0.0f))
    {
        mUpdateInputs = true;
    }

    if (!mUpdateInputs)
        return;

    debug_assert(mCharacter);
    mCtlState.Clear();

    // update in car
    if (mCharacter->IsCarPassenger())
    {
        mCtlState.mSteerDirection = GetActionValue(eInputAction_SteerLeft, eInputAction_SteerRight, leftStick.x);

        // triggers are the analog throttle and brake, the mapped buttons stay the fallback
        if ((throttleTrigger > 0.0f) || (brakeTrigger > 0.0f))
        {
            mCtlState.mAcceleration = throttleTrigger - brakeTrigger;
        }
        else
        {
            mCtlState.mAcceleration = GetActionValue(eInputAction_Reverse, eInputAction_Accelerate, 0.0f);
        }

        mCtlState.mHandBrake = GetActionState(eInputAction_HandBrake);
        mCtlState.mHorn = GetActionState(eInputAction_Horn);
        const bool fireCarWeapon = GetActionState(eInputAction_FireCarWeapon);
        mCtlState.mShoot = fireCarWeapon;
        // the left stick Y leans the bike: pulled back lifts the front wheel, pushed forward lowers it;
        // the mapped button stays the full digital fallback
        mCtlState.mWheelie = (leftStick.y != 0.0f) ? leftStick.y : (fireCarWeapon ? 1.0f : 0.0f);
    }
    // update on foot
    else
    {
        // the left stick X turns the character gradually, the mapped buttons stay the fallback
        mCtlState.mTurnDirection = GetActionValue(eInputAction_TurnLeft, eInputAction_TurnRight, leftStick.x);

        // the left stick Y paces the character: forward travel scales the speed from standstill up to
        // the run speed, with the run state from the upper end of it; pulling down walks backwards;
        // the mapped buttons stay the fallback and pick the digital speeds
        const float forwardPace = -leftStick.y;
        const bool runAction = GetActionState(eInputAction_Run);
        const bool walkForwardAction = GetActionState(eInputAction_WalkForward);
        mCtlState.mRun = runAction || (forwardPace >= GamepadRunDeflection);
        mCtlState.mWalkForward = walkForwardAction || ((forwardPace > 0.0f) && !mCtlState.mRun);
        mCtlState.mWalkBackward = GetActionState(eInputAction_WalkBackward) || (leftStick.y > 0.0f);
        if ((forwardPace > 0.0f) && !runAction && !walkForwardAction)
        {
            mCtlState.mForwardPace = forwardPace;
        }
        mCtlState.mJump = GetActionState(eInputAction_Jump);
        mCtlState.mShoot = GetActionState(eInputAction_Shoot);
        mCtlState.mSpecial = GetActionState(eInputAction_Special);

        // the right stick pushed past half way aims at an absolute direction and overrides the relative turn,
        // otherwise the mouse aims while the character is not turning
        if ((glm::length(rightStick) >= GamepadAimDeflection) || (mCtlState.mTurnDirection == 0.0f))
        {
            UpdateAbsoluteAiming();
        }
    }
}

float HumanPlayer::GetActionValue(eInputAction negativeAction, eInputAction positiveAction, float analogValue) const
{
    if (analogValue != 0.0f)
        return analogValue;

    if (GetActionState(positiveAction))
        return 1.0f;

    if (GetActionState(negativeAction))
        return -1.0f;

    return 0.0f;
}

glm::vec2 HumanPlayer::GetGamepadLeftStick() const
{
    const GamepadState& gamepadState = gInputs.GetGamepadState(mActionsMapping.mGamepadID);
    if (!gamepadState.mPresent)
        return glm::vec2(0.0f);

    return glm::vec2(
        ApplyGamepadDeadZone(gamepadState.mAxes[GLFW_GAMEPAD_AXIS_LEFT_X], GamepadAxisDeadZone),
        ApplyGamepadDeadZone(gamepadState.mAxes[GLFW_GAMEPAD_AXIS_LEFT_Y], GamepadAxisDeadZone));
}

glm::vec2 HumanPlayer::GetGamepadRightStick() const
{
    const GamepadState& gamepadState = gInputs.GetGamepadState(mActionsMapping.mGamepadID);
    if (!gamepadState.mPresent)
        return glm::vec2(0.0f);

    return glm::vec2(
        ApplyGamepadDeadZone(gamepadState.mAxes[GLFW_GAMEPAD_AXIS_RIGHT_X], GamepadAxisDeadZone),
        ApplyGamepadDeadZone(gamepadState.mAxes[GLFW_GAMEPAD_AXIS_RIGHT_Y], GamepadAxisDeadZone));
}

float HumanPlayer::GetGamepadTrigger(int axis) const
{
    const GamepadState& gamepadState = gInputs.GetGamepadState(mActionsMapping.mGamepadID);
    if (!gamepadState.mPresent)
        return 0.0f;

    // glfw reports trigger travel as -1 fully released to 1 fully pressed
    return ApplyGamepadDeadZone((gamepadState.mAxes[axis] + 1.0f) * 0.5f, GamepadAxisDeadZone);
}

bool HumanPlayer::GetActionState(eInputAction action) const
{
    const auto& mapping = mActionsMapping.mActionToKeys[action];
    if (mapping.mKeycode != eKeycode_null)
    {
        if (gInputs.GetKeyState(mapping.mKeycode))
            return true;
    }
    if (mapping.mGpButton != eGamepadButton_null)
    {
        if (gInputs.GetGamepadButtonState(mActionsMapping.mGamepadID, mapping.mGpButton))
            return true;
    }
    return false;
}

void HumanPlayer::UpdateDistrictLocation()
{
    const DistrictInfo* currentDistrict = gGameMap.GetDistrictAtPosition2(mCharacter->mTransform.GetPosition2());
    if (currentDistrict == nullptr)
        return;

    if (currentDistrict->mSampleIndex != mLastDistrictIndex)
    {
        mLastDistrictIndex = currentDistrict->mSampleIndex;
        mHUD.ShowDistrictNameMessage(mLastDistrictIndex);
    }
}

void HumanPlayer::Cheat_GiveAllAmmunitions()
{
    debug_assert(mCharacter);
    for (int icurr = 0; icurr < eWeapon_COUNT; ++icurr)
    {
        mCharacter->mWeapons[icurr].AddAmmunition(99);
    }
    mCharacter->IncArmorMax();
}

void HumanPlayer::SetMouseAiming(bool isEnabled)
{
    mMouseAimingEnabled = isEnabled;

    // stop the turn to the last aim direction
    if (!isEnabled)
    {
        mCtlState.mRotateToDesiredAngle = false;
    }
}

bool HumanPlayer::IsMouseAmingEnabled() const
{
    return mMouseAimingEnabled;
}

void HumanPlayer::UpdateAbsoluteAiming()
{
    debug_assert(mCharacter);

    // right stick pushed past half way aims at a direction in map coordinates, the rest of its deflection is ignored
    const glm::vec2 rightStick = GetGamepadRightStick();
    if (glm::length(rightStick) >= GamepadAimDeflection)
    {
        mCtlState.mRotateToDesiredAngle = true;
        mCtlState.mDesiredRotationAngle = cxx::angle_t::from_radians(::atan2f(rightStick.y, rightStick.x));
        return;
    }

    if (!mMouseAimingEnabled)
        return;

    // get current mouse position in world space
    glm::ivec2 screenPosition(gInputs.mCursorPositionX, gInputs.mCursorPositionY);
    cxx::ray3d_t raycastResult;
    if (!mViewCamera.CastRayFromScreenPoint(screenPosition, raycastResult))
        return;

    float distanceFromCameraToCharacter = mViewCamera.mPosition.y - mCharacter->mTransform.mPosition.y;
    glm::vec2 worldPosition
    (
        raycastResult.mOrigin.x + (raycastResult.mDirection.x * distanceFromCameraToCharacter),
        raycastResult.mOrigin.z + (raycastResult.mDirection.z * distanceFromCameraToCharacter)
    );
    glm::vec2 toTarget = worldPosition - mCharacter->mTransform.GetPosition2();
    mCtlState.mRotateToDesiredAngle = true;
    mCtlState.mDesiredRotationAngle = cxx::angle_t::from_radians(::atan2f(toTarget.y, toTarget.x));
}

void HumanPlayer::UpdateRespawnTimer()
{
    if (mRespawnTime <= 0.0f)
        return;

    float deltaTime = gTimeManager.mGameFrameDelta;
    mRespawnTime -= deltaTime;
    if (mRespawnTime > 0.0f)
        return;

    Respawn();
}

void HumanPlayer::SetRespawnTimer()
{
    if (mCharacter && mCharacter->IsDead())
    {
        mRespawnTime = gGameParams.mGamePlayerRespawnTime;
    }
}

void HumanPlayer::ShowLastDistrictLocation()
{
    mHUD.ShowDistrictNameMessage(mLastDistrictIndex);
}

void HumanPlayer::SetScreenViewArea(const Rect& screenViewArea)
{
    mViewCamera.mViewportRect = screenViewArea;
    if (mCameraController)
    {
        mCameraController->PostConfigureViewArea();
    }
    mHUD.mScreenArea = screenViewArea;
}
