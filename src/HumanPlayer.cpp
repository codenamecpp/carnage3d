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
#include "GameTextsManager.h"
#include "TimeManager.h"
#include "Trains.h"
#include "AudioDevice.h"
#include "AudioManager.h"
#include "DebugRenderer.h"
#include "RenderingManager.h"

static const int FindCarRings = 7;
static const int FindCarRingDistance = 24; // pixels
static const int FindCarHalfTurnSteps = 16;
static const int FindCarBoxHalfSize = 2; // pixels
static const int CarDoorReachDistance = 18; // pixels
static const int MaxWalkToCarDistance = 5 * PIXELS_PER_MAP_UNIT; // pixels
static const int MaxWalkToCarSpeed = 4; // pixels per tick
static const int WayAroundCarDistance = 16; // pixels, from side of car
static const int WayBesideCarBoxHalfSize = 8; // pixels
static const int BlockedWayExtraDistance = 4 * PIXELS_PER_MAP_UNIT; // pixels
static const int MaxEnterSpeed = 8; // pixels per tick
static const int MaxEnterReverseSpeed = 4; // pixels per tick

//////////////////////////////////////////////////////////////////////////

static const float GamepadAxisDeadZone = 0.1f;

// Both stick Y axes have a wider rest area: turning or steering with a horizontal stick tilt should not
// walk the character or lift the wheel, and a resting stick should not creep the character
static const float GamepadVerticalAxisDeadZone = 0.35f;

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
    , mWalkController(nullptr)
{
    mAudioListener = gAudioDevice.CreateAudioListener();
    debug_assert(mAudioListener);
}

HumanPlayer::~HumanPlayer()
{
    mWalkController.mCharacter = nullptr; // it does not own the character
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
    if (this == gCarnageGame.mHumanPlayers[0])
    {
        gAudioManager.SetRadioPreset(-1);
    }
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

    // keep after weapon switch, which can replace old weapon that comes back
    UpdateKillFrenzy();
    UpdateCarAlarm();
    UpdateRadioPreset();
    UpdateRadioNoise();

    if (mCharacter->IsDeadOrArrested())
    {
        UpdateRespawnTimer();
    }

    ProcessRepetitiveActions();
    UpdateWalkToCar();
    UpdateSlideOverCar();

    UpdateDistrictLocation();
    UpdateCrimeReports();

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
    mWalkCar.reset();
    mCtlState.Clear();
    mUpdateInputs = false;
}

void HumanPlayer::ProcessInputAction(eInputAction action, bool isActivated)
{
    // player can still release keys during pause
    if (isActivated && gCarnageGame.IsPaused() && (action != eInputAction_PauseGame))
        return;

    if (isActivated && mCharacter->IsTrainPassenger())
    {
        gTrains.ControlTrain(mCharacter, action);
    }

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
                damageInfo.SetExplosionDamage(mCharacter);
                mCharacter->mRemoteCar->ReceiveDamage(damageInfo);
            }
            else if (isActivated && mCharacter->IsCarDriver())
            {
                mCharacter->mCurrentCar->ArmBomb();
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

        case eInputAction_NextRadioStation:
            if (isActivated)
            {
                ChangeRadioTrack();
            }
        break;

        case eInputAction_RepeatPagerMessage:
            if (isActivated)
            {
                mHUD.RepeatPagerMessage();
            }
        break;

        case eInputAction_ShowLocation:
            if (isActivated)
            {
                ShowLastDistrictLocation();
            }
        break;

        case eInputAction_RepeatMissionMessage:
            if (isActivated)
            {
                mHUD.RepeatMissionMessage();
            }
        break;

        case eInputAction_PauseGame:
            if (isActivated)
            {
                gCarnageGame.SetPaused(!gCarnageGame.IsPaused());
            }
        break;

        case eInputAction_EnterCar:
        case eInputAction_LeaveCar:
        case eInputAction_EnterCarAsPassenger:
            if (isActivated && !mIsEnterExitLocked)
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
    int wantedLevel = 0;
    for (int levelPoints: gCarnageGame.GetCurrentCity()->mWantedLevelPoints)
    {
        if (mWantedPoints > levelPoints)
        {
            ++wantedLevel;
        }
    }
    return wantedLevel;
}

void HumanPlayer::SetWantedLevel(int wantedLevel)
{
    wantedLevel = std::min(wantedLevel, GAME_MAX_WANTED_LEVEL);
    mWantedPoints = 0;
    if (wantedLevel > 0)
    {
        mWantedPoints = gCarnageGame.GetCurrentCity()->mWantedLevelPoints[wantedLevel - 1] + 2; // level starts at +1, the extra point is an original rule
    }
}

void HumanPlayer::OnArrested()
{
    PlayVoice(SfxVoice_PlayerDies);
    mHUD.ShowBigFontMessage(eHUDBigFontMessage_Busted);
    SetRespawnTimer();
}

void HumanPlayer::AddWantedPoints(int points)
{
    mWantedPoints = std::min(mWantedPoints + points, gGameParams.mMaxWantedPoints);
}

void HumanPlayer::ShowCrimesSinceArrest()
{
    std::string crimesList;
    for (int icrime = 0; icrime < eCrime_COUNT; ++icrime)
    {
        if (mCrimesSinceArrest[icrime] > 0)
        {
            crimesList += cxx::va(" %d %s,", mCrimesSinceArrest[icrime], gGameTexts.GetCrimeText((eCrime) icrime).c_str());
            mCrimesSinceArrest[icrime] = 0;
        }
    }
    if (!crimesList.empty())
    {
        crimesList.back() = '.';
        mHUD.PushArrestMessage(gGameTexts.GetText("crimes") + crimesList);
    }
}

void HumanPlayer::AddCrime(eCrime crime)
{
    ++mCrimesSinceArrest[crime];
    AddWantedPoints(gGameParams.mWantedPointsForCrime[crime]);
    AddCrimeReport(crime);
}

void HumanPlayer::AddCrimeReport(eCrime crime)
{
    static const SfxSampleIndex CrimeSounds[] =
    {
        SfxLevel_ReportCrashCar,
        SfxLevel_ReportRunOver,
        SfxLevel_ReportStealCar, // train
        SfxLevel_ReportStealCar,
        SfxLevel_ReportHitCar,
        SfxLevel_ReportKill,
        SfxLevel_ReportRobBank,
    };
    static_assert(CountOf(CrimeSounds) == eCrime_COUNT, "Crime sounds count mismatch");

    const size_t MaxCrimeReports = 3;
    const float CrimeReportDelay = 100.0f / GTA_TICKS_PER_SECOND;

    const glm::vec2 position = mCharacter->mTransform.GetPosition2();
    const DistrictInfo* district = gGameMap.GetDistrictAtPosition2(position);
    const bool hasDistrictSound = district && (district->mSampleIndex > 0);
    if (!hasDistrictSound || (gCarnageGame.GetHumanPlayersCount() > 1) || (mCrimeReports.size() == MaxCrimeReports))
        return;

    const CrimeReport newReport {CrimeSounds[crime], district->mSampleIndex, gGameMap.GetDistrictSide(*district, position),
        gTimeManager.mGameTime + CrimeReportDelay};
    for (const CrimeReport& currReport: mCrimeReports)
    {
        if ((currReport.mCrimeSound == newReport.mCrimeSound) && (currReport.mDistrictIndex == newReport.mDistrictIndex) &&
            (currReport.mDistrictSide == newReport.mDistrictSide))
        {
            return;
        }
    }
    mCrimeReports.push_back(newReport);
}

void HumanPlayer::UpdateCrimeReports()
{
    const int ReportStartsCount = 3;
    const int ReportDistrictsCount = 20;

    if (mCrimeReports.empty() || (gTimeManager.mGameTime < mCrimeReports.front().mTime))
        return;

    const CrimeReport report = mCrimeReports.front();
    mCrimeReports.erase(mCrimeReports.begin());

    std::vector<SfxSampleIndex> reportSounds {SfxLevel_ReportStart + gCarnageGame.mGameRand.generate_int(ReportStartsCount),
        SfxLevel_ReportCrime, report.mCrimeSound, SfxLevel_ReportPlace};
    for (char side: report.mDistrictSide)
    {
        switch (side)
        {
            case 'n': reportSounds.push_back(SfxLevel_ReportNorth); break;
            case 's': reportSounds.push_back(SfxLevel_ReportSouth); break;
            case 'w': reportSounds.push_back(SfxLevel_ReportWest); break;
            case 'e': reportSounds.push_back(SfxLevel_ReportEast); break;
            case 'c': reportSounds.push_back(SfxLevel_ReportCentral); break;
        }
    }
    reportSounds.push_back(SfxLevel_ReportDistrict + (report.mDistrictIndex - 1) % ReportDistrictsCount);
    reportSounds.push_back(SfxLevel_ReportEnd);

    if (SfxSample* reportSound = gAudioManager.CreateRadioSpeechSound(reportSounds))
    {
        mCharacter->StartGameObjectSound(ePedSfxChannelIndex_Speech, reportSound, SfxFlags_None);
    }
}

glm::ivec2 HumanPlayer::GetMapBlock() const
{
    const Vehicle* car = mCharacter->GetControlledCar();
    const glm::vec3& position = car ? car->mTransform.mPosition : mCharacter->mTransform.mPosition;
    return Convert::MetersToMapUnits(glm::vec2(position.x, position.z));
}

void HumanPlayer::AddScore(int points)
{
    const long long score = (long long) mScore + points;
    mScore = (int) glm::clamp<long long>(score, 0, GAME_MAX_SCORE);
}

void HumanPlayer::AddLife()
{
    mLives = std::min(mLives + 1, GAME_MAX_LIVES);
}

void HumanPlayer::LoseLife()
{
    if (mHasUnlimitedLives)
        return;

    mLives = std::max(mLives - 1, 1); // todo: end game after last life
}

void HumanPlayer::AddScorePoints(long long points, const glm::vec3& position)
{
    const int score = (int) std::min<long long>(points * mScoreMultiplier, GAME_MAX_SCORE);
    AddScore(score);
    mHUD.ShowScorePoints(score, position);
}

void HumanPlayer::AddScoreEvent(eScoreEvent scoreEvent, int weight, const glm::vec3& position)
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
    AddScorePoints(combo * gGameParams.mScoreForEvent[scoreEvent], position);

    if ((scoreEvent == eScoreEvent_KillHareKrishna) && (mScoreComboCount == gGameParams.mTrafficHareKrishnasGroupSize))
    {
        AddScorePoints(gGameParams.mBonusScoreForGouranga, position);
        mHUD.ShowBigFontMessage(eHUDBigFontMessage_Gouranga);
    }
}

void HumanPlayer::OnKillPedestrian(Pedestrian* pedestrian, const Pedestrian* attacker, ePedestrianDeathReason deathReason)
{
    debug_assert(pedestrian);

    eScoreEvent scoreEvent = eScoreEvent_KillPedestrian;
    switch (pedestrian->mPedestrianTypeID)
    {
        case ePedestrianType_Player1:
        case ePedestrianType_Player2:
        case ePedestrianType_Player3:
        case ePedestrianType_Player4:
            scoreEvent = eScoreEvent_KillPlayer;
        break;
        case ePedestrianType_Police:
            scoreEvent = eScoreEvent_KillPolice;
        break;
        case ePedestrianType_HareKrishnasGang:
            scoreEvent = eScoreEvent_KillHareKrishna;
        break;
        default:
            scoreEvent = pedestrian->mKillScoreEvent;
        break;
    }

    int weight = 1;
    const Vehicle* car = attacker ? attacker->mCurrentCar : nullptr;
    if ((deathReason == ePedestrianDeathReason_Electrocuted) || (attacker && (attacker->mPedestrianTypeID == ePedestrianType_Police)))
    {
        weight = 10;
    }
    else if (car && (car->mTrafficDriver == pedestrian))
    {
        weight = 7; // driver of the car that player has stolen
    }
    else if ((deathReason == ePedestrianDeathReason_Shot) && (attacker == mCharacter))
    {
        weight = 2;
    }
    else if (deathReason == ePedestrianDeathReason_BlownUp)
    {
        weight = 3;
    }
    else if (car && car->IsEmergencyCar())
    {
        weight = 2;
    }
    else if (deathReason == ePedestrianDeathReason_Fried)
    {
        weight = 10;
    }
    if (pedestrian->mTeam == ePedestrianTeam_Friends)
    {
        AddScore(-gGameParams.mScoreLossForKillFriend);
    }
    else
    {
        AddScoreEvent(scoreEvent, weight, pedestrian->mTransform.mPosition);
    }

    if (IsAnyKillFrenzy() && !mCharacter->CheckGameObjectSoundPlaying(ePedSfxChannelIndex_Voice))
    {
        PlayVoice(SfxVoice_FrenzyKill + gCarnageGame.mGameRand.generate_int(3));
    }

    if ((attacker != mCharacter) && (deathReason != ePedestrianDeathReason_BlownUp))
        return;

    // no wanted points for people in exploded car and for flamethrower hit on player
    const bool isBlownUpOnFoot = (deathReason == ePedestrianDeathReason_BlownUp) && !pedestrian->mCurrentCar;
    const bool isBurned = (deathReason == ePedestrianDeathReason_Fried) && !pedestrian->IsHumanPlayerCharacter();
    if (isBlownUpOnFoot || isBurned || (deathReason == ePedestrianDeathReason_Shot))
    {
        AddCrime(eCrime_KillPedestrian);
    }
    else if (deathReason == ePedestrianDeathReason_Smashed)
    {
        AddCrime(eCrime_RunOverPedestrian);
    }
}

void HumanPlayer::OnDestroyCar(const Vehicle* car)
{
    debug_assert(car);

    eScoreEvent scoreEvent = eScoreEvent_DestroyCar;
    switch (car->mCarInfo->mModelID)
    {
        case eVehicle_Police: scoreEvent = eScoreEvent_DestroyPoliceCar; break;
        case eVehicle_Ambulance: scoreEvent = eScoreEvent_DestroyAmbulance; break;
        case eVehicle_FireTruck: scoreEvent = eScoreEvent_DestroyFireTruck; break;
        default: break;
    }
    AddScoreEvent(scoreEvent, 1, car->mTransform.mPosition);
    AddCrime(eCrime_HitCar);
}

void HumanPlayer::OnStealCar(const Vehicle* car)
{
    debug_assert(car);

    eScoreEvent scoreEvent = eScoreEvent_StealCar;
    switch (car->mCarInfo->mModelID)
    {
        case eVehicle_Bike:
        case eVehicle_Superbike:
            scoreEvent = eScoreEvent_StealBike;
        break;
        case eVehicle_Coach:
            scoreEvent = eScoreEvent_StealCoach;
        break;
        case eVehicle_Bus:
            scoreEvent = eScoreEvent_StealBus;
        break;
        case eVehicle_Limousine_1:
            scoreEvent = eScoreEvent_StealLimousine;
        break;
        case eVehicle_Police:
            scoreEvent = eScoreEvent_StealPoliceCar;
        break;
        case eVehicle_Ambulance:
            scoreEvent = eScoreEvent_StealAmbulance;
        break;
        case eVehicle_FireTruck:
            scoreEvent = eScoreEvent_StealFireTruck;
        break;
        default:
        break;
    }
    AddScoreEvent(scoreEvent, 1, car->mTransform.mPosition);
    AddCrime(eCrime_StealCar);
}

void HumanPlayer::OnStealTrain()
{
    if (mIsTrainStolen)
        return;

    mIsTrainStolen = true;
    AddScoreEvent(eScoreEvent_StealCar, 1, mCharacter->mTrainCarriage->mTransform.mPosition);
    AddCrime(eCrime_StealTrain);
}

void HumanPlayer::StartKillFrenzy(eWeaponID weaponID, int ticks)
{
    mKillFrenzyTime = ticks / GTA_TICKS_PER_SECOND;
    mWeaponBeforeKillFrenzy = mCharacter->GetWeapon(mCharacter->mChangeWeapon);
    mCharacter->GetWeapon(weaponID).SetUnlimited();
    mCharacter->ChangeWeapon(weaponID);
    PlayVoice(SfxVoice_KillFrenzy);
}

bool HumanPlayer::IsKillFrenzy() const
{
    return mCharacter->GetWeapon(mCharacter->mChangeWeapon).mIsUnlimited;
}

bool HumanPlayer::IsAnyKillFrenzy() const
{
    return IsKillFrenzy() || (GetMissionTimerTicks(eMissionTimer_KillFrenzy) >= 0);
}

int HumanPlayer::GetKillFrenzyTicks() const
{
    return (int) (mKillFrenzyTime * GTA_TICKS_PER_SECOND);
}

void HumanPlayer::UpdateKillFrenzy()
{
    if (!IsKillFrenzy())
        return;

    mKillFrenzyTime -= gTimeManager.mGameFrameDelta;
    if (mKillFrenzyTime <= 0.0f)
    {
        StopKillFrenzy();
    }
}

void HumanPlayer::UpdateCarAlarm()
{
    if (!mCharacter->IsCarDriver())
        return;

    if (!mCharacter->mCurrentCar->IsAlarmActive())
    {
        mCarAlarmTime = gGameParams.mCarAlarmDuration;
        return;
    }

    mCarAlarmTime -= gTimeManager.mGameFrameDelta;
    if (mCarAlarmTime <= 0.0f)
    {
        mCharacter->mCurrentCar->StopAlarm();
    }
}

void HumanPlayer::StopKillFrenzy()
{
    if (!IsKillFrenzy())
        return;

    // only weapon that was in hands comes back, kill frenzy weapon loses its old ammunition
    const eWeaponID killFrenzyWeaponID = mCharacter->mChangeWeapon;
    const eWeaponID oldWeaponID = mWeaponBeforeKillFrenzy.mWeaponID;
    mCharacter->GetWeapon(killFrenzyWeaponID).Setup(killFrenzyWeaponID, 0);
    mCharacter->GetWeapon(oldWeaponID) = mWeaponBeforeKillFrenzy;
    mCharacter->ChangeWeapon(oldWeaponID);
}

void HumanPlayer::ShowMissionMessage(int textID)
{
    mHUD.ShowBigFontMessage(gGameTexts.GetText(cxx::va("%d", textID)), FontRemap_Default);
    switch (textID) // see messageIDs in HUD
    {
        case 2500: PlayVoice(SfxVoice_MissionComplete); break;
        case 2501: PlayVoice(SfxVoice_MissionFailed); break;
        case 2504: PlayVoice(SfxVoice_FrenzyFailed); break;
    }
}

void HumanPlayer::ShowPagerMessage(const std::string& messageText)
{
    if (mHUD.PushPagerMessage(messageText))
    {
        mCharacter->StartGameObjectSound(ePedSfxChannelIndex_Pager, eSfxSampleType_Level, SfxLevel_Pager, SfxFlags_None);
    }
}

void HumanPlayer::ShowMissionBriefing(const std::string& messageText, int iconID)
{
    mHUD.PushMissionMessage(messageText, iconID);

    if (SfxSample* speechSound = gAudioManager.CreateSpeechSound((int) messageText.length()))
    {
        mCharacter->StartGameObjectSound(ePedSfxChannelIndex_Speech, speechSound, SfxFlags_None);
    }
}

void HumanPlayer::PlayVoice(SfxSampleIndex voiceIndex)
{
    mCharacter->StartGameObjectSound(ePedSfxChannelIndex_Voice, eSfxSampleType_Voice, voiceIndex, SfxFlags_None);
}

void HumanPlayer::SetMissionTimer(eMissionTimer timer, int seconds)
{
    mMissionTimers[timer] = seconds * MISSION_TICKS_PER_SECOND;
}

void HumanPlayer::StopMissionTimer(eMissionTimer timer)
{
    mMissionTimers[timer] = -1;
}

void HumanPlayer::UpdateMissionTimers()
{
    if (mCharacter->IsDeadOrArrested())
    {
        StopMissionTimer(eMissionTimer_KillFrenzy);
    }

    for (int& currTimer: mMissionTimers)
    {
        currTimer = std::max(currTimer - 1, -1);
    }
    mPhoneDelayTicks = std::max(mPhoneDelayTicks - 1, 0);

    if (mHUD.HasTimedPagerMessage() && !mCharacter->CheckGameObjectSoundPlaying(ePedSfxChannelIndex_Pager))
    {
        mCharacter->StartGameObjectSound(ePedSfxChannelIndex_Pager, eSfxSampleType_Level, SfxLevel_Clock, SfxFlags_None);
    }
}

void HumanPlayer::SwitchNextWeapon()
{
    if (IsKillFrenzy())
        return;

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
    if (IsKillFrenzy())
        return;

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

    if (mCharacter->IsTrainPassenger())
    {
        gTrains.LeaveTrain(mCharacter);
        return;
    }

    if (gTrains.EnterTrain(mCharacter))
    {
        mIsTrainStolen = false;
        return;
    }

    if (!mCharacter->IsIdle())
        return;

    const eCarSeat carSeat = alternative ? eCarSeat_Passenger : eCarSeat_Driver;
    if (Vehicle* car = FindCarNearby())
    {
        EnterOrWalkToCar(car, carSeat);
    }
}

Vehicle* HumanPlayer::FindCarNearby() const
{
    const glm::vec2 boxExtents (Convert::PixelsToMeters(FindCarBoxHalfSize));
    for (int iring = 1; iring <= FindCarRings; ++iring)
    {
        for (int istep = 0; istep <= FindCarHalfTurnSteps; ++istep)
        {
            const float angle = istep * 180.0f / FindCarHalfTurnSteps;
            for (float turnAngle: {-angle, angle})
            {
                const Transform ray (mCharacter->mTransform.mPosition, mCharacter->mTransform.mOrientation + cxx::angle_t::from_degrees(turnAngle));
                const glm::vec2 point = ray.GetPosition2() + ray.GetDirectionVector() * Convert::PixelsToMeters(iring * FindCarRingDistance);
                if (Vehicle* car = mCharacter->GetCarInBox(point, boxExtents))
                    return car;
            }
        }
    }
    return nullptr;
}

bool HumanPlayer::CanEnterCar(Vehicle* car, eCarSeat carSeat) const
{
    if (car->IsLocked() || car->IsWrecked() || car->IsBurn() || !car->IsSeatPresent(carSeat) || mCharacter->IsBurn())
        return false;

    if (cxx::contains_if(car->mPassengers, [](Pedestrian* pedestrian) { return pedestrian->IsEnteringOrExitingCar(); }))
        return false;

    const int carSpeed = (int) Convert::MetersPerSecondToPixelsPerTick(car->GetCurrentSpeed());
    if ((carSpeed < -MaxEnterReverseSpeed) || (carSpeed > MaxEnterSpeed))
        return false;

    return mCharacter->IsCarDoorFree(car, car->GetEnterPosition(carSeat));
}

glm::vec2 HumanPlayer::GetWayToCarDoor(const Vehicle* car, const glm::vec2& doorPosition) const
{
    const float wayDistance = Convert::PixelsToMeters(WayAroundCarDistance);
    const glm::vec2 halfSize = glm::vec2(car->mCarInfo->mDimensions.z, car->mCarInfo->mDimensions.x) * 0.5f;
    const glm::vec2 start = car->mPhysicsBody->GetLocalPoint(mCharacter->mTransform.GetPosition2());
    const glm::vec2 door = car->mPhysicsBody->GetLocalPoint(doorPosition);
    const float doorSide = glm::sign(door.y);
    const float cornerSpace = wayDistance * 0.5f; // character does not touch corner when it turns
    const bool isBesideCar = std::fabs(start.x) < halfSize.x;
    if ((doorSide == 0.0f) || (start.y * doorSide > halfSize.y + (isBesideCar ? 0.0f : cornerSpace)))
        return doorPosition;

    // go around front or rear end of car
    glm::vec2 wayPoint = doorPosition;
    float minDistance = std::numeric_limits<float>::max();
    for (float end: {1.0f, -1.0f})
    {
        const float cornerX = end * (halfSize.x + wayDistance);
        const float cornerY = doorSide * (halfSize.y + wayDistance);
        const glm::vec2 nearCorner = car->mPhysicsBody->GetWorldPoint(glm::vec2(cornerX, -cornerY));
        const glm::vec2 doorCorner = car->mPhysicsBody->GetWorldPoint(glm::vec2(cornerX, cornerY));

        float distance = std::fabs(cornerX - start.x) + std::fabs(cornerX - door.x);
        if (!IsWayBesideCarFree(car, nearCorner, doorCorner) || !IsWayBesideCarFree(car, doorCorner, doorPosition))
        {
            distance += Convert::PixelsToMeters(BlockedWayExtraDistance);
        }

        if (distance < minDistance)
        {
            minDistance = distance;
            wayPoint = (end * start.x > halfSize.x + cornerSpace) ? doorCorner : nearCorner;
        }
    }
    return wayPoint;
}

bool HumanPlayer::IsWayBesideCarFree(const Vehicle* car, const glm::vec2& start, const glm::vec2& end) const
{
    const glm::vec2 boxExtents (Convert::PixelsToMeters(WayBesideCarBoxHalfSize));
    const int steps = 1 + (int) (Convert::MetersToPixels(glm::distance(start, end)) / WayAroundCarDistance);
    for (int istep = 0; istep <= steps; ++istep)
    {
        const glm::vec2 point = glm::mix(start, end, (float) istep / steps);
        if (mCharacter->GetCarInBox(point, boxExtents, car) || !mCharacter->IsCarDoorFree(car, point))
            return false;
    }
    return true;
}

void HumanPlayer::EnterOrWalkToCar(Vehicle* car, eCarSeat carSeat)
{
    mWalkCar.reset();
    if (!CanEnterCar(car, carSeat))
        return;

    const glm::vec2 doorPosition = car->GetEnterPosition(carSeat);
    if (IsNearPoint(doorPosition, CarDoorReachDistance))
    {
        mCharacter->EnterCar(car, carSeat);
        return;
    }

    mWalkCar = car;
    mWalkCarSeat = carSeat;
    mWalkCarDoor = doorPosition;
    mWalkController.mCharacter = mCharacter;
    mWalkController.RunToPoint(GetWayToCarDoor(car, doorPosition), car);
}

void HumanPlayer::UpdateWalkToCar()
{
    if (!mWalkCar)
        return;

    const bool isStopped = mCtlState.mWalkForward || mCtlState.mRun || mCtlState.mWalkBackward;
    if (isStopped || mCharacter->IsDeadOrArrested() || mCharacter->mCurrentCar)
    {
        mWalkCar.reset();
        return;
    }

    if (!mCharacter->IsIdle())
        return;

    // character does not run after car that moves, it goes to old place of door
    const int carSpeed = (int) Convert::MetersPerSecondToPixelsPerTick(mWalkCar->GetCurrentSpeed());
    if ((carSpeed == 0) && IsNearPoint(mWalkCar->mTransform.GetPosition2(), MaxWalkToCarDistance))
    {
        mWalkCarDoor = mWalkCar->GetEnterPosition(mWalkCarSeat);
        mWalkController.SetRunPoint(GetWayToCarDoor(mWalkCar, mWalkCarDoor));
    }
    else
    {
        mWalkController.SetRunPoint(mWalkCarDoor);
    }

    if (IsNearPoint(mWalkCarDoor, CarDoorReachDistance))
    {
        if (carSpeed > MaxWalkToCarSpeed)
        {
            mWalkCar.reset();
            return;
        }
        EnterOrWalkToCar(mWalkCar, mWalkCarSeat);
        return;
    }

    mWalkController.UpdateRunToPoint();
    const PedestrianCtlState& walkState = mWalkController.mCtlState;
    mCtlState.mTurnDirection = 0.0f;
    mCtlState.mRotateToDesiredAngle = walkState.mRotateToDesiredAngle;
    mCtlState.mDesiredRotationAngle = walkState.mDesiredRotationAngle;
    mCtlState.mWalkForward = walkState.mWalkForward;
    mCtlState.mRun = walkState.mRun;
}

void HumanPlayer::UpdateSlideOverCar()
{
    if (!mCharacter->IsSlidingOverCar())
        return;

    // character turns when a wall stops the slide
    mWalkController.mCharacter = mCharacter;
    mWalkController.mCtlState.Clear();
    mWalkController.UpdateSlideOverCar();
    if (mWalkController.mCtlState.mRotateToDesiredAngle)
    {
        mCtlState.mTurnDirection = 0.0f;
        mCtlState.mRotateToDesiredAngle = true;
        mCtlState.mDesiredRotationAngle = mWalkController.mCtlState.mDesiredRotationAngle;
    }
}

bool HumanPlayer::IsNearPoint(const glm::vec2& point, int distance) const
{
    const glm::vec2 offset = glm::abs(point - mCharacter->mTransform.GetPosition2());
    return Convert::MetersToPixels(std::max(offset.x, offset.y)) <= distance;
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
    ownCar->SetLocked(true);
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

void HumanPlayer::ReturnRemoteControl()
{
    if (!mRemoteCarActive)
        return;

    Vehicle* remoteCar = mCharacter->mRemoteCar;
    StopRemoteCar();
    if (!mCharacter->IsCarPassenger())
        return;

    mCharacter->mCurrentCar->SetStatic(false);
    mCharacter->mCurrentCar->SetLocked(false);
    if (remoteCar && !remoteCar->IsMarkedForDeletion() && !remoteCar->IsBurn())
    {
        remoteCar->MarkForDeletion();
    }
}

void HumanPlayer::UpdateRemoteCar()
{
    if (!mRemoteCarActive)
        return;

    if (mCharacter->IsDeadOrArrested())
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

    ReturnRemoteControl();
}

void HumanPlayer::Respawn()
{
    SetWantedLevel(0);
    mIsEnterExitLocked = false;
    mLastDistrictIndex = -1;
    mRespawnTime = 0.0f;

    // todo : exit from car

    glm::vec3 respawnPosition = mSpawnPosition;
    cxx::angle_t respawnHeading = mCharacter->mTransform.mOrientation;
    const bool isArrested = mCharacter->IsArrested();
    FindRespawnPlace(isArrested ? eAccidentServise_PoliceStation : eAccidentServise_Hospital, respawnPosition, respawnHeading);

    StopKillFrenzy();
    if (isArrested && mHasJailCard)
    {
        mHasJailCard = false; // player keeps score multiplier and items
    }
    else
    {
        if (isArrested)
        {
            mScoreMultiplier = std::max(mScoreMultiplier / 2, 1);
        }
        mCharacter->ClearItems();
    }

    mCharacter->HandleDespawn();
    mCharacter->mObjectFlags = (mCharacter->mObjectFlags & ~GameObjectFlags_Invisible); // drowned player is hidden
    mCharacter->SetTransform(respawnPosition, respawnHeading);
    mCharacter->HandleSpawn();
    if (isArrested)
    {
        ShowCrimesSinceArrest();
    }
}

bool HumanPlayer::FindRespawnPlace(eAccidentServise service, glm::vec3& outPosition, cxx::angle_t& outHeading) const
{
    const int MaxDistance = 15; // blocks

    // nearest base is last choice
    const std::vector<glm::ivec3> bases = gGameMap.GetServiceBases(service, mCharacter->mTransform.mPosition);
    for (size_t ibase = 1; ibase <= bases.size(); ++ibase)
    {
        // base is in building, its direction shows way out
        glm::ivec3 mapBlock = bases[ibase % bases.size()];
        const MapBlockInfo* baseInfo = gGameMap.GetBlockInfo(mapBlock);
        const glm::ivec3 step (baseInfo->mRightDirection - baseInfo->mLeftDirection, baseInfo->mDownDirection - baseInfo->mUpDirection, 0);
        for (int idistance = 0; idistance < MaxDistance; ++idistance)
        {
            mapBlock += step;
            if (gGameMap.GetBlockInfo(mapBlock)->mGroundType != eGroundType_Pawement)
                continue;

            glm::vec3 position = Convert::MapBlockToMeters(mapBlock);
            position.y = gGameMap.GetHeightAtPosition(position);

            PhysicsQueryResult carsQuery;
            gPhysics.QueryObjectsWithinBox(position, glm::vec2(0.5f * METERS_PER_MAP_UNIT), carsQuery, CollisionGroup_Car);
            if (carsQuery.mElementsCount == 0)
            {
                outPosition = position;
                outHeading = cxx::angle_t::from_radians(::atan2f((float) step.y, (float) step.x));
                return true;
            }
        }
    }
    return false;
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
        mCtlState.mTurretDirection = rightStick.x;

        const bool isHelicopter = mCharacter->mCurrentCar->mCarInfo->mModelID == eVehicle_Helicopter;
        if (isHelicopter)
        {
            // triggers move forward/back, left stick Y climbs/descends, the mapped buttons stay the fallback
            mCtlState.mAcceleration = GetActionValue(eInputAction_Reverse, eInputAction_Accelerate, throttleTrigger - brakeTrigger);
            mCtlState.mHelicopterClimb = GetActionValue(eInputAction_FireCarWeapon, eInputAction_Horn, -leftStick.y);
        }
        // triggers are the analog throttle and brake, the mapped buttons stay the fallback
        else if ((throttleTrigger > 0.0f) || (brakeTrigger > 0.0f))
        {
            mCtlState.mAcceleration = throttleTrigger - brakeTrigger;
        }
        else
        {
            mCtlState.mAcceleration = GetActionValue(eInputAction_Reverse, eInputAction_Accelerate, 0.0f);
        }

        mCtlState.mHandBrake = GetActionState(eInputAction_HandBrake);
        mCtlState.mHorn = GetActionState(eInputAction_Horn);
        if ((mCtlState.mTurretDirection == 0.0f) && mCtlState.mHorn)
        {
            // Horn is the turret modifier; it rotates only with the mapped digital steer actions
            mCtlState.mTurretDirection = GetActionValue(eInputAction_SteerLeft, eInputAction_SteerRight, 0.0f);
        }
        const bool fireCarWeapon = GetActionState(eInputAction_FireCarWeapon);
        mCtlState.mShoot = fireCarWeapon;
        // left stick Y leans (back lifts, forward lowers), button is the digital fallback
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
        mCtlState.mRun = (forwardPace >= GamepadRunDeflection) || (runAction && (leftStick.y <= 0.0f));
        mCtlState.mWalkForward = walkForwardAction || ((forwardPace > 0.0f) && !mCtlState.mRun);
        mCtlState.mWalkBackward = GetActionState(eInputAction_WalkBackward) || (leftStick.y > 0.0f);
        if ((forwardPace > 0.0f) && !runAction && !walkForwardAction)
        {
            mCtlState.mForwardPace = forwardPace;
        }
        if (mCharacter->IsTrainPassenger())
        {
            if (mCtlState.mRun || mCtlState.mWalkForward)
                gTrains.ControlTrain(mCharacter, eInputAction_Run);
            else if (mCtlState.mWalkBackward)
                gTrains.ControlTrain(mCharacter, eInputAction_WalkBackward);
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
        ApplyGamepadDeadZone(gamepadState.mAxes[GLFW_GAMEPAD_AXIS_LEFT_Y], GamepadVerticalAxisDeadZone));
}

glm::vec2 HumanPlayer::GetGamepadRightStick() const
{
    const GamepadState& gamepadState = gInputs.GetGamepadState(mActionsMapping.mGamepadID);
    if (!gamepadState.mPresent)
        return glm::vec2(0.0f);

    return glm::vec2(
        ApplyGamepadDeadZone(gamepadState.mAxes[GLFW_GAMEPAD_AXIS_RIGHT_X], GamepadAxisDeadZone),
        ApplyGamepadDeadZone(gamepadState.mAxes[GLFW_GAMEPAD_AXIS_RIGHT_Y], GamepadVerticalAxisDeadZone));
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
    const glm::vec2 position = mCharacter->mTransform.GetPosition2();
    const DistrictInfo* currentDistrict = gGameMap.GetDistrictAtPosition2(position);

    const int districtIndex = currentDistrict ? currentDistrict->mSampleIndex : -1;
    const std::string districtSide = currentDistrict ? gGameMap.GetDistrictSide(*currentDistrict, position) : "";
    if ((districtIndex != mLastDistrictIndex) || (districtSide != mLastDistrictSide))
    {
        mLastDistrictIndex = districtIndex;
        mLastDistrictSide = districtSide;
        ShowLastDistrictLocation();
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

void HumanPlayer::ApplyCheats(const GameCheats& cheats)
{
    mHasUnlimitedLives = cheats.mUnlimitedLives;
    if (cheats.mMaxMultiplier)
    {
        mScoreMultiplier = 10;
    }
    if (cheats.mMaxScore)
    {
        mScore = GAME_MAX_SCORE;
    }
    if (cheats.mAllWeapons)
    {
        Cheat_GiveAllAmmunitions();
        GiveJailCard();
    }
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
    if (mCharacter && mCharacter->IsDeadOrArrested())
    {
        mRespawnTime = gGameParams.mGamePlayerRespawnTime;
    }
}

void HumanPlayer::ShowLastDistrictLocation()
{
    mHUD.ShowDistrictNameMessage(mLastDistrictIndex, mLastDistrictSide);
}

void HumanPlayer::ChangeRadioTrack()
{
    const int RadioTuningSoundsCount = 4;

    if (gAudioManager.NextRadioTrack())
    {
        mCharacter->StartGameObjectSound(ePedSfxChannelIndex_Misc, eSfxSampleType_Level, SfxLevel_RadioTuning + mRadioTuningSound, SfxFlags_None);
        mRadioTuningSound = (mRadioTuningSound + 1) % RadioTuningSoundsCount;
    }
}

void HumanPlayer::UpdateRadioPreset()
{
    // only first player hears radio
    if (this != gCarnageGame.mHumanPlayers[0])
        return;

    const bool hasRadio = mCharacter->IsCarPassenger() && !mCharacter->mCurrentCar->IsRailCar();
    gAudioManager.SetRadioPreset(hasRadio ? mCharacter->mCurrentCar->mCarInfo->mRadio : -1);
}

void HumanPlayer::UpdateRadioNoise()
{
    if ((this != gCarnageGame.mHumanPlayers[0]) || (gTimeManager.mGameTime < mRadioNoiseTime))
        return;

    mRadioNoiseTime = gTimeManager.mGameTime + (1.0f / GTA_TICKS_PER_SECOND);

    // radio reception is bad under roof
    const bool isBadReception = gAudioManager.IsRadioPlaying() && gGameMap.IsUnderRoof(mCharacter->mCurrentCar->mTransform.mPosition);
    gAudioManager.SetMusicTrackVolume(isBadReception ? 0.5f : 1.0f);

    if (!isBadReception)
    {
        mRadioNoise = std::max(mRadioNoise - 10, 0);
    }
    else if (mRadioNoise < 100)
    {
        mRadioNoise += 10;
    }
    else
    {
        mRadioNoise = gCarnageGame.mGameRand.generate_int(60, 99);
    }

    if (mRadioNoise == 0)
    {
        mCharacter->StopGameObjectSound(ePedSfxChannelIndex_RadioNoise);
        return;
    }

    if (!mCharacter->CheckGameObjectSoundPlaying(ePedSfxChannelIndex_RadioNoise))
    {
        mCharacter->StartGameObjectSound(ePedSfxChannelIndex_RadioNoise, eSfxSampleType_Level, SfxLevel_RadioNoise, SfxFlags_Loop);
    }
    mCharacter->SetGameObjectSoundGain(ePedSfxChannelIndex_RadioNoise, mRadioNoise / 100.0f);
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
