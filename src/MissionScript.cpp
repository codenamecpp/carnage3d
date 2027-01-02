#include "stdafx.h"
#include "MissionScript.h"
#include "AiCharacterController.h"
#include "AiManager.h"
#include "AudioManager.h"
#include "CarnageGame.h"
#include "GameMapManager.h"
#include "GameObjectHelpers.h"
#include "GameObjectsManager.h"
#include "GameTextsManager.h"
#include "MissionDoors.h"
#include "MissionObjects.h"
#include "Obstacle.h"
#include "Pedestrian.h"
#include "PhysicsManager.h"
#include "RenderingManager.h"
#include "TimeManager.h"
#include "Trains.h"
#include "Vehicle.h"

static const int MaxCranes = 4; // car has a price for each crane
static const int MaxGroupProcesses = 4;
static const int DefaultGoalDistance = 16; // pixels
static const int PhonesMaxDistance = 15; // phones stop when player is farther, blocks
static const int PhonesResetDistance = 3; // blocks
static const int PhonesDelayTicks = 250;
static const int PhonesRingTicks = 25;
static const int PhonesCycleTicks = 34;
static const int AnswerRingTicks = 51;
static const int CarWaitTicks = 65;
static const int CarGiveWayTicks = 400; // for car that waits at give-way line
static const int DropoffTimeTicks = 8; // number of ticks for one time unit of command
static const int HiredCarSpeed = 5; // pixels per tick
static const int ThrowSpeed = 14; // pixels per tick
static const int StartVoiceTicks = 10;
static const int RaceEndTicks = 70;
static const int HelicopterEndTicks = 30;

// Command goes to other line when its condition is false
static bool HasBranch(eMissionCommand command)
{
    switch (command)
    {
        case eMissionCommand_IncCount:
        case eMissionCommand_DecCount:
        case eMissionCommand_Compare:
        case eMissionCommand_DeadArrested:
        case eMissionCommand_IsPedInCar:
        case eMissionCommand_Goto:
        case eMissionCommand_Locate:
        case eMissionCommand_LocateStopped:
        case eMissionCommand_Destroy:
        case eMissionCommand_IsGoalDead:
        case eMissionCommand_GeneralOnscreen:
        case eMissionCommand_PlayerAreBothOnscreen:
        case eMissionCommand_AreBothOnscreen:
        case eMissionCommand_ParkedOn:
        case eMissionCommand_CheckCar:
        case eMissionCommand_Steal:
        case eMissionCommand_RemapCar:
        case eMissionCommand_StartModel:
        case eMissionCommand_DoModel:
        case eMissionCommand_ScoreCheck:
        case eMissionCommand_ParkedPixelsOn:
        case eMissionCommand_Answer:
        case eMissionCommand_Crane:
        case eMissionCommand_PedOn:
        case eMissionCommand_KillPed:
        case eMissionCommand_IsPedArrested:
        case eMissionCommand_IsPedStunned:
        case eMissionCommand_CarOn:
        case eMissionCommand_PixelCarOn:
        case eMissionCommand_HellOn:
        case eMissionCommand_ModelFuture:
        case eMissionCommand_PedOutOfCar:
        case eMissionCommand_GotoDropoff:
        case eMissionCommand_GetDriverInfo:
        case eMissionCommand_GetCarInfo:
        case eMissionCommand_PedBack:
        case eMissionCommand_CheckPedBack:
        case eMissionCommand_IsPowerUpDone:
        case eMissionCommand_IsPlayerOnTrain:
        case eMissionCommand_WaitForPlayers:
        case eMissionCommand_WreckCurrTrain:
        case eMissionCommand_IsATrainWrecked:
        case eMissionCommand_FrenzyCheck:
            return true;
        default:
            return false;
    }
}

// Last parameter is score for player, but not for these commands
static bool HasReward(eMissionCommand command)
{
    switch (command)
    {
        case eMissionCommand_Startup:
        case eMissionCommand_Kickstart:
        case eMissionCommand_NextKick:
        case eMissionCommand_MissionEnd:
        case eMissionCommand_SetKillTrig:
        case eMissionCommand_Locate:
        case eMissionCommand_LocateStopped:
        case eMissionCommand_StartModel:
        case eMissionCommand_DoModel:
        case eMissionCommand_MPhone:
        case eMissionCommand_Answer:
        case eMissionCommand_DoGta:
        case eMissionCommand_PedOn:
        case eMissionCommand_ChangePedType:
        case eMissionCommand_PowerUpOn:
        case eMissionCommand_MessageBrief:
        case eMissionCommand_FrenzyBrief:
        case eMissionCommand_PhoneBrief:
        case eMissionCommand_SpeechBrief:
        case eMissionCommand_MobileBrief:
        case eMissionCommand_PagerBrief:
        case eMissionCommand_PagerBriefTimed:
        case eMissionCommand_KfBriefTimed:
        case eMissionCommand_KfBriefGeneral:
        case eMissionCommand_COUNT:
            return false;
        default:
            return true;
    }
}

static const std::string& GetBriefText(const MissionCommandLine& commandLine)
{
    return gGameTexts.GetText(cxx::va("%d", commandLine.mParams[4]));
}

// @returns eCrime_COUNT when game cannot delay this crime
static eCrime GetDelayedCrime(int crimeNumber)
{
    switch (crimeNumber)
    {
        case 2: return eCrime_CrashCar;
        case 3: return eCrime_RunOverPedestrian;
        case 5: return eCrime_StealCar;
        case 9: return eCrime_RobBank;
        default: return eCrime_COUNT;
    }
}

static bool IsShop(const MissionObjectLine& objectLine)
{
    return (objectLine.mType == eMissionObjectType_Spray) || (objectLine.mType == eMissionObjectType_BombShop);
}

static bool IsMovingTrigger(const MissionObjectLine& objectLine)
{
    return (objectLine.mType == eMissionObjectType_MovingTrig) || (objectLine.mType == eMissionObjectType_MovingTrigHired);
}

static bool IsScriptTrigger(const MissionObjectLine& objectLine)
{
    switch (objectLine.mType)
    {
        case eMissionObjectType_Trigger:
        case eMissionObjectType_CarTrigger:
        case eMissionObjectType_CorrectCarTrig:
        case eMissionObjectType_CorrectModTrig:
        case eMissionObjectType_DumMissionTrig:
        case eMissionObjectType_DumPedBlockTrig:
        case eMissionObjectType_CarDestroyTrig:
        case eMissionObjectType_CarWaitTrig:
        case eMissionObjectType_CarStuckTrig:
        case eMissionObjectType_DamageTrig:
        case eMissionObjectType_AltDamageTrig:
        case eMissionObjectType_GunTrig:
        case eMissionObjectType_GunScreenTrig:
        case eMissionObjectType_PedCarTrig:
        case eMissionObjectType_CarBombTrig:
        case eMissionObjectType_MPhones:
            return true;
        default:
            return false;
    }
}

static bool IsClockTrigger(const MissionObjectLine& objectLine)
{
    return (objectLine.mType == eMissionObjectType_ClockStart) || (objectLine.mType == eMissionObjectType_ClockStop);
}

// @returns first command line of trigger
static int GetScriptLineNumber(const MissionObjectLine& triggerLine)
{
    return triggerLine.mParams[(triggerLine.mType == eMissionObjectType_CarBombTrig) ? 1 : 0];
}

// End of script does not enable this trigger again
static bool IsSingleTrigger(const MissionObjectLine& objectLine)
{
    return (objectLine.mType == eMissionObjectType_DamageTrig) || (objectLine.mType == eMissionObjectType_AltDamageTrig) ||
        (objectLine.mType == eMissionObjectType_PedCarTrig) || (objectLine.mType == eMissionObjectType_CarBombTrig);
}

static bool IsOnTrafficLane(const Vehicle* car)
{
    return gGameMap.GetBlockAtPosition(car->mTransform.mPosition)->HasDirection();
}

static bool IsInTriggerArea(const MissionObjectLine& objectLine, const GameObject* object)
{
    return objectLine.IsInRadius(Convert::MetersToMapUnits(object->mTransform.GetPosition2()), objectLine.mParams[1]);
}

// Player on foot holds fire key
static bool IsPlayerShooting(const HumanPlayer* player)
{
    const Pedestrian* pedestrian = player->mCharacter;
    return !pedestrian->mCurrentCar && pedestrian->GetCtlState().mShoot && (pedestrian->mCurrentWeapon != eWeapon_Fists);
}

// @param maxDistance: Pixels
static bool IsOnFootAtPlace(const Pedestrian* pedestrian, const glm::vec3& place, int maxDistance)
{
    const glm::vec3 distance = glm::abs(place - pedestrian->mTransform.mPosition);
    return !pedestrian->IsCarPassenger() && (std::max(distance.x, distance.z) < Convert::PixelsToMeters(maxDistance));
}

static bool IsCarOnscreen(const Vehicle* car)
{
    return car && gCarnageGame.IsWithinPlayerView(car->mTransform.GetPosition2(), true);
}

static void RingPhone(Obstacle* phone, int frame, bool hasSound)
{
    phone->SetFrame(frame);
    // phone is silent while player is far away, start sound again when player comes back
    if (hasSound && !phone->CheckGameObjectSoundPlaying(0))
    {
        phone->StartGameObjectSound(0, eSfxSampleType_Level, SfxLevel_PhoneRing, SfxFlags_Loop);
    }
}

static bool IsCarLine(const MissionObjectLine& objectLine)
{
    switch (objectLine.mType)
    {
        case eMissionObjectType_Parked:
        case eMissionObjectType_ParkedPixels:
        case eMissionObjectType_Hells:
        case eMissionObjectType_FutureCar:
        case eMissionObjectType_Dummy:
        case eMissionObjectType_CarBomb:
        case eMissionObjectType_Model:
        case eMissionObjectType_Car:
        case eMissionObjectType_DriverPark:
        case eMissionObjectType_Escort:
        case eMissionObjectType_Escorted:
        case eMissionObjectType_Stopped:
            return true;
        case eMissionObjectType_Target:
            return objectLine.mParams[0] != 0; // place with car model
        default:
            return false;
    }
}

static bool IsPedestrianLine(const MissionObjectLine& objectLine)
{
    switch (objectLine.mType)
    {
        case eMissionObjectType_Ped:
        case eMissionObjectType_FuturePed:
        case eMissionObjectType_Player:
        case eMissionObjectType_Dummy:
        case eMissionObjectType_FutureCar: // driver of car
            return true;
        default:
            return false;
    }
}

static void SetCarDriving(Vehicle* car, bool isDriving)
{
    AiCharacterController* controller = AiManager::GetAiController(car->GetCarDriver());
    if (controller == nullptr)
        return;

    if (isDriving)
    {
        controller->StartDrivingCar();
    }
    else
    {
        controller->WaitInCar();
    }
}

static int GetResprayCost(const Vehicle* car, const HumanPlayer* player)
{
    const int wantedLevel = player->GetWantedLevel();
    const int wantedCost = (wantedLevel > 0) ? (gGameParams.mResprayWantedCost << (wantedLevel - 1)) : 0;
    const int damageCost = car->mCarInfo->GetPrice(0) * car->GetCurrentDamage() / 100;
    const int cost = wantedCost + damageCost;
    if (cost == 0)
        return gGameParams.mResprayMinCost;

    return cost * (100 + player->GetScoreMultiplier()) / 100;
}

static void ShowCostMessage(HumanPlayer* player, int cost)
{
    std::string costMessage = gGameTexts.GetText("all_your");
    if (player->GetScore() > cost)
    {
        gGameTexts.GetTextF("bomb_cost", costMessage, std::to_string(cost).c_str());
    }
    player->ShowPagerMessage(costMessage);
}

MissionScript::MissionScript(MissionFile& missionFile, MissionObjects& missionObjects, MissionDoors& missionDoors)
    : mMissionFile(missionFile)
    , mMissionObjects(missionObjects)
    , mMissionDoors(missionDoors)
{
}

void MissionScript::Start(HumanPlayer* player)
{
    Clear();
    CreateCranes();
    CreateTriggers();
    mMissionRace.Start();

    if (MissionCommandLine* startLine = mMissionFile.GetStartCommandLine())
    {
        mStartVoiceTicks = StartVoiceTicks;
        if (MissionProcess* startProcess = StartProcess(startLine, player))
        {
            RunStartCommands(*startProcess);
        }
    }
}

void MissionScript::RunStartCommands(MissionProcess& process)
{
    bool isStarted = false;
    // limit is for scripts that go back to their own lines
    for (size_t icommand = 0; icommand < mMissionFile.mCommandLines.size(); ++icommand)
    {
        const bool isDone = (process.mCommandLine == nullptr) || (isStarted && (!process.mIsNewCommand || HasBranch(process.mCommandLine->mCommand)));
        if (isDone)
            return;

        isStarted = isStarted || (process.mCommandLine->mCommand == eMissionCommand_Startup);
        UpdateProcess(process);
    }
}

void MissionScript::Clear()
{
    mTriggers.clear();
    mCranes.clear();
    StopAlarms();
    for (MissionProcess& currProcess: mProcesses)
    {
        currProcess = MissionProcess();
    }
    mTicksCounter.Reset();
    mMissionRace.Clear();
    mStartVoiceTicks = 0;
    mLevelEndTicks = 0;
}

void MissionScript::EndLevel(eMissionResult result, int ticks)
{
    if (mLevelEndTicks > 0)
        return;

    mLevelResult = result;
    mLevelEndTicks = ticks;
}

void MissionScript::UpdateFrame()
{
    mTicksCounter.AddTime(gTimeManager.mGameFrameDelta);
    while (mTicksCounter.NextTick())
    {
        mMissionDoors.UpdateTick();
        UpdateAlarms();
        for (MissionCrane& currCrane: mCranes)
        {
            currCrane.UpdateTick();
        }
        UpdateTriggers();
        mMissionRace.UpdateTick();
        mMissionHelicopter.UpdateTick();
        mMissionObjects.UpdateBikers();
        mMissionObjects.UpdateEscorts();
        for (MissionProcess& currProcess: mProcesses)
        {
            if (currProcess.mCommandLine)
            {
                UpdateProcess(currProcess);
            }
        }

        for (HumanPlayer* currPlayer: gCarnageGame.mHumanPlayers)
        {
            if (currPlayer)
            {
                currPlayer->UpdateMissionTimers();
            }
        }

        if ((mStartVoiceTicks > 0) && (--mStartVoiceTicks == 0))
        {
            gCarnageGame.mHumanPlayers[0]->PlayVoice(SfxVoice_GrandTheftAuto);
        }
        if (mMissionRace.IsFinished() || mMissionHelicopter.IsFinished())
        {
            EndLevel(eMissionResult_Success, mMissionRace.IsFinished() ? RaceEndTicks : HelicopterEndTicks);
        }
        if ((mLevelEndTicks > 0) && (--mLevelEndTicks == 0))
        {
            gCarnageGame.RequestMissionQuit(mLevelResult);
        }
    }
    mMissionHelicopter.UpdateFrame(mTicksCounter.GetTickFraction());
}

void MissionScript::CreateCranes()
{
    for (const MissionObjectLine& objectLine: mMissionFile.mObjectLines)
    {
        const int priceIndex = (int) mCranes.size();
        if ((objectLine.mType == eMissionObjectType_Crane) && (priceIndex < MaxCranes))
        {
            mCranes.emplace_back(objectLine, priceIndex);
        }
    }
}

MissionCrane* MissionScript::GetCrane(int objectLineNumber)
{
    for (MissionCrane& currCrane: mCranes)
    {
        if (currCrane.mObjectLine->mLineNumber == objectLineNumber)
            return &currCrane;
    }
    return nullptr;
}

void MissionScript::CreateTriggers()
{
    for (const MissionObjectLine& objectLine: mMissionFile.mObjectLines)
    {
        const bool isWithoutScript = IsShop(objectLine) || (objectLine.mType == eMissionObjectType_PhoneTogg) || IsMovingTrigger(objectLine) ||
            IsClockTrigger(objectLine) || (objectLine.mType == eMissionObjectType_CannonStart) || (objectLine.mType == eMissionObjectType_OneTrigger);
        if (isWithoutScript || (IsScriptTrigger(objectLine) && IsScriptSupported(mMissionFile.GetCommandLine(GetScriptLineNumber(objectLine)))))
        {
            mTriggers.emplace_back();
            mTriggers.back().mObjectLine = &objectLine;
            mTriggers.back().mIsEnabled = (objectLine.mType != eMissionObjectType_OneTrigger); // it works only after ENABLE
        }
        else if (objectLine.mType == eMissionObjectType_ChopperEndpoint)
        {
            mMissionHelicopter.mEndPosition = objectLine.GetPosition();
        }
    }
    gConsole.LogMessage(eLogMessage_Info, "Mission has %d active triggers", (int) mTriggers.size());
}

void MissionScript::UpdateTriggers()
{
    for (MissionTrigger& currTrigger: mTriggers)
    {
        UpdateCarWait(currTrigger);
        for (HumanPlayer* currPlayer: gCarnageGame.mHumanPlayers)
        {
            if ((currPlayer == nullptr) || !currTrigger.mIsEnabled || !IsTriggered(currTrigger, currPlayer))
                continue;

            if (currTrigger.mObjectLine->mType == eMissionObjectType_Spray)
            {
                UseResprayShop(*currTrigger.mObjectLine, currPlayer);
                continue;
            }

            if (currTrigger.mObjectLine->mType == eMissionObjectType_BombShop)
            {
                UseBombShop(currPlayer);
                continue;
            }

            if (currTrigger.mObjectLine->mType == eMissionObjectType_PhoneTogg)
            {
                ResetPhones(currTrigger.mObjectLine->mParams[0]);
                continue;
            }

            currTrigger.mIsEnabled = false;
            if (currTrigger.mObjectLine->mType == eMissionObjectType_CannonStart)
            {
                currPlayer->PlayVoice(SfxVoice_RaceStart);
                continue;
            }

            if (currTrigger.mObjectLine->mType == eMissionObjectType_OneTrigger)
            {
                MissionDoor* door = mMissionDoors.GetDoorByIndex(currTrigger.mObjectLine->mParams[0]);
                door->SetOpen(!door->mIsOpen);
                continue;
            }

            if (IsMovingTrigger(*currTrigger.mObjectLine))
            {
                Vehicle* car = ToVehicle(mMissionObjects.GetObject(mMissionFile.GetObjectLine(currTrigger.mObjectLine->mParams[0])));
                if (currTrigger.mObjectLine->mType == eMissionObjectType_MovingTrig)
                {
                    StartHunt(car, currPlayer->mCharacter, currTrigger.mObjectLine->mParams[2]);
                }
                else
                {
                    mMissionObjects.SendCar(car, currTrigger.mObjectLine->GetMapBlock(), HiredCarSpeed);
                }
                continue;
            }

            currTrigger.mIsPhoneUsed = (currTrigger.mObjectLine->mType == eMissionObjectType_MPhones);
            if (IsClockTrigger(*currTrigger.mObjectLine))
            {
                UseClockTrigger(*currTrigger.mObjectLine);
            }
            else if (MissionProcess* process = StartProcess(mMissionFile.GetCommandLine(GetScriptLineNumber(*currTrigger.mObjectLine)), currPlayer))
            {
                process->mTrigger = IsSingleTrigger(*currTrigger.mObjectLine) ? nullptr : &currTrigger;
            }
            if (currTrigger.mKillLineNumber > 0)
            {
                EndGroupProcess(currTrigger.mKillLineNumber, currTrigger.mKillNumber);
            }
        }
    }
}

GameObject* MissionScript::GetMissionObject(int objectLineNumber) const
{
    return mMissionObjects.GetObject(mMissionFile.GetObjectLine(objectLineNumber));
}

void MissionScript::UpdateCarWait(MissionTrigger& trigger) const
{
    const MissionObjectLine& objectLine = *trigger.mObjectLine;
    const bool isStuckTest = (objectLine.mType == eMissionObjectType_CarStuckTrig);
    if (!trigger.mIsEnabled || (!isStuckTest && (objectLine.mType != eMissionObjectType_CarWaitTrig)))
        return;

    const Vehicle* car = ToVehicle(GetMissionObject(objectLine.mParams[1]));
    const bool isWaiting = car && !car->IsDrivenByPlayer() && (car->GetSpeedPixels() == 0) &&
        gCarnageGame.IsWithinPlayerView(car->mTransform.GetPosition2(), isStuckTest) && !(isStuckTest && IsOnTrafficLane(car));
    trigger.mWaitTicks = isWaiting ? (trigger.mWaitTicks + 1) : 0;
}

bool MissionScript::IsCarWaitOver(const MissionTrigger& trigger) const
{
    if (trigger.mWaitTicks < CarWaitTicks)
        return false;

    const Vehicle* car = ToVehicle(GetMissionObject(trigger.mObjectLine->mParams[1]));
    const AiCharacterController* controller = car ? AiManager::GetAiController(car->GetCarDriver()) : nullptr;
    return !controller || !controller->IsGivingWay() || (trigger.mWaitTicks >= CarGiveWayTicks);
}

bool MissionScript::IsPlayerCarDestroyed(MissionTrigger& trigger, HumanPlayer* player) const
{
    if (trigger.mPlayerCar && !IsInTriggerArea(*trigger.mObjectLine, trigger.mPlayerCar))
    {
        trigger.mPlayerCar.reset();
    }
    if (!trigger.mPlayerCar && player->mCharacter->IsCarDriver() && IsPlayerAtTrigger(trigger, player))
    {
        trigger.mPlayerCar = player->mCharacter->mCurrentCar;
    }
    return trigger.mPlayerCar && trigger.mPlayerCar->IsCriticalDamageState();
}

bool MissionScript::IsTriggered(MissionTrigger& trigger, HumanPlayer* player) const
{
    const MissionObjectLine& objectLine = *trigger.mObjectLine;
    const int* params = objectLine.mParams;
    const Vehicle* playerCar = player->mCharacter->IsCarDriver() ? player->mCharacter->mCurrentCar : nullptr;

    switch (objectLine.mType)
    {
        case eMissionObjectType_CorrectCarTrig:
            return playerCar && IsPlayerAtTrigger(trigger, player) && (playerCar == GetMissionObject(params[2]));

        case eMissionObjectType_OneTrigger:
        {
            const MissionDoor* door = mMissionDoors.GetDoorByIndex(params[0]);
            return door && !door->IsMoving() && playerCar && IsPlayerAtTrigger(trigger, player) && (playerCar == GetMissionObject(params[2]));
        }

        case eMissionObjectType_CorrectModTrig:
            return playerCar && IsPlayerAtTrigger(trigger, player) && (playerCar->mCarInfo->mModelID == params[2]);

        case eMissionObjectType_DumMissionTrig:
        case eMissionObjectType_CarDestroyTrig:
        {
            const Vehicle* car = ToVehicle(GetMissionObject(params[2]));
            const bool isDestroyTest = (objectLine.mType == eMissionObjectType_CarDestroyTrig);
            return car && !car->IsDrivenByPlayer() && (car->IsCriticalDamageState() == isDestroyTest) && IsInTriggerArea(objectLine, car);
        }

        case eMissionObjectType_DumPedBlockTrig:
        {
            const Pedestrian* pedestrian = ToPedestrian(GetMissionObject(params[2]));
            return pedestrian && !pedestrian->IsHumanPlayerCharacter() && IsInTriggerArea(objectLine, pedestrian);
        }

        case eMissionObjectType_MovingTrig:
        case eMissionObjectType_MovingTrigHired:
        {
            const Vehicle* car = ToVehicle(GetMissionObject(params[0]));
            if (!car || car->IsWrecked())
                return false;

            const glm::ivec2 carBlock = Convert::MetersToMapUnits(car->mTransform.GetPosition2());
            const glm::ivec2 playerBlock = Convert::MetersToMapUnits(player->mCharacter->mTransform.GetPosition2());
            const glm::ivec2 distance = glm::abs(carBlock - playerBlock);
            return std::max(distance.x, distance.y) <= params[1];
        }

        case eMissionObjectType_CarWaitTrig:
        case eMissionObjectType_CarStuckTrig:
            return IsCarWaitOver(trigger);

        case eMissionObjectType_CarBombTrig:
            return playerCar && (playerCar == GetMissionObject(params[0])) && (playerCar->mBombType != eCarBomb_None);

        case eMissionObjectType_DamageTrig:
        case eMissionObjectType_AltDamageTrig:
            return IsPlayerCarDestroyed(trigger, player);

        case eMissionObjectType_GunTrig:
            return IsPlayerShooting(player) && IsPlayerAtTrigger(trigger, player);

        case eMissionObjectType_GunScreenTrig:
        {
            const GameObject* target = IsPlayerShooting(player) ? GetMissionObject(params[1]) : nullptr;
            return target && gCarnageGame.IsWithinPlayerView(target->mTransform.GetPosition2(), false);
        }

        case eMissionObjectType_PedCarTrig:
        {
            const Pedestrian* pedestrian = ToPedestrian(GetMissionObject(params[1]));
            return pedestrian && !pedestrian->IsHumanPlayerCharacter() && pedestrian->IsCarPassenger() &&
                (pedestrian->mCurrentCar == GetMissionObject(params[2]));
        }

        default:
            return IsPlayerAtTrigger(trigger, player);
    }
}

bool MissionScript::IsPlayerAtTrigger(const MissionTrigger& trigger, HumanPlayer* player) const
{
    const MissionObjectLine& objectLine = *trigger.mObjectLine;
    const Pedestrian* pedestrian = player->mCharacter;
    if (objectLine.mType == eMissionObjectType_CarTrigger)
    {
        const MissionObjectLine* carLine = mMissionFile.GetObjectLine(objectLine.mParams[1]);
        return carLine && pedestrian->IsCarDriver() && (pedestrian->mCurrentCar->mObjectID == carLine->mObjectID);
    }

    if (IsShop(objectLine) && !pedestrian->IsCarDriver())
        return false;

    if ((objectLine.mType == eMissionObjectType_MPhones) && (ArePhonesRinging() || (player->mPhoneDelayTicks > 0)))
        return false;

    const glm::ivec2 playerBlock = player->GetMapBlock();
    if ((objectLine.mType == eMissionObjectType_PhoneTogg) && objectLine.IsInRadius(playerBlock, PhonesResetDistance))
        return false;

    return objectLine.IsInRadius(playerBlock, objectLine.mParams[1]);
}

void MissionScript::EnableTrigger(int objectLineNumber, bool isEnabled)
{
    for (MissionTrigger& currTrigger: mTriggers)
    {
        if (currTrigger.mObjectLine->mLineNumber == objectLineNumber)
        {
            currTrigger.mIsEnabled = isEnabled;
            currTrigger.mIsPhoneUsed = false;
        }
    }
}

void MissionScript::UseClockTrigger(const MissionObjectLine& clockLine)
{
    if (clockLine.mType == eMissionObjectType_ClockStop)
    {
        EnableTrigger(clockLine.mParams[0], false);
        return;
    }

    for (MissionTrigger& currTrigger: mTriggers)
    {
        const MissionObjectLine& objectLine = *currTrigger.mObjectLine;
        if ((objectLine.mType == eMissionObjectType_ClockStop) && (objectLine.mParams[0] == clockLine.mLineNumber))
        {
            currTrigger.mIsEnabled = true;
        }
    }
}

void MissionScript::ResetPhones(int objectLineNumber)
{
    for (MissionTrigger& currTrigger: mTriggers)
    {
        if ((currTrigger.mObjectLine->mLineNumber == objectLineNumber) && currTrigger.mIsPhoneUsed)
        {
            currTrigger.mIsEnabled = true;
            currTrigger.mIsPhoneUsed = false;
        }
    }
}

void MissionScript::UseResprayShop(const MissionObjectLine& shopLine, HumanPlayer* player)
{
    Vehicle* car = player->mCharacter->GetControlledCar();
    if (car->IsEmergencyCar())
        return;

    if (car->IsModelCar())
    {
        player->ShowPagerMessage(gGameTexts.GetText("no_modelcar_respray"));
        return;
    }

    const int remap = shopLine.mParams[0];
    const bool isNewColor = car->mIsMissionCar && (car->mRemapIndex != remap) && car->mCarInfo->HasRemap(remap);
    if (!isNewColor && (player->GetWantedPoints() == 0))
        return;

    const int cost = GetResprayCost(car, player);
    if (player->GetScore() < cost)
    {
        player->ShowPagerMessage(gGameTexts.GetText("no_respray"));
        return;
    }

    if (isNewColor)
    {
        car->SetRemap(remap);
        gAudioManager.StartPositionalSound(eSfxSampleType_Level, SfxLevel_Respray, SfxFlags_RandomPitch, car->mTransform.mPosition);
    }
    player->ShowPagerMessage(gGameTexts.GetText(isNewColor ? "resray_done" : "clean_done"));

    ShowCostMessage(player, cost);

    car->Repair();
    player->AddScore(-cost);
    player->SetWantedLevel(0);
}

void MissionScript::UseBombShop(HumanPlayer* player)
{
    Vehicle* car = player->mCharacter->GetControlledCar();
    const eVehicleModel carModel = car->mCarInfo->mModelID;
    const char* refuseTextID = car->IsModelCar() ? "no_modelcar_respray" :
        (carModel == eVehicle_Tank) ? "no_tank_respray" :
        (car->IsEmergencyCar() && (carModel != eVehicle_Police)) ? "no_emerg_respray" : nullptr;
    if (refuseTextID)
    {
        player->ShowPagerMessage(gGameTexts.GetText(refuseTextID));
        return;
    }

    if (car->mBombType != eCarBomb_None)
        return;

    int cost = gGameParams.mBombShopCost;
    for (const MissionObjectLine& objectLine: mMissionFile.mObjectLines)
    {
        if (objectLine.mType == eMissionObjectType_BombShopCost)
        {
            cost = objectLine.mParams[0];
        }
    }

    if (player->GetScore() < cost)
    {
        player->ShowPagerMessage(gGameTexts.GetText("no_respray"));
        return;
    }

    player->ShowPagerMessage(gGameTexts.GetText("bomb_added"));
    ShowCostMessage(player, cost);
    car->SetBomb(eCarBomb_Timer);
    player->AddScore(-cost);
}

bool MissionScript::IsScriptSupported(MissionCommandLine* startLine)
{
    if (startLine == nullptr)
        return false;

    std::vector<MissionCommandLine*> scriptLines { startLine };
    for (size_t iline = 0; iline < scriptLines.size(); ++iline)
    {
        MissionCommandLine* commandLine = scriptLines[iline];
        if (!IsCommandSupported(*commandLine))
            return false;

        if (commandLine->mCommand == eMissionCommand_MPhone) // phone with unsupported script does not ring
            continue;

        auto add_next_line = [&](int lineNumber)
        {
            MissionCommandLine* nextLine = mMissionFile.GetNextCommandLine(*commandLine, lineNumber);
            if (nextLine && !cxx::contains(scriptLines, nextLine))
            {
                scriptLines.push_back(nextLine);
            }
        };
        add_next_line(commandLine->mParams[1]);
        if (HasBranch(commandLine->mCommand))
        {
            add_next_line(commandLine->mParams[2]);
        }
        if ((commandLine->mCommand == eMissionCommand_Kickstart) || (commandLine->mCommand == eMissionCommand_NextKick))
        {
            add_next_line(commandLine->mParams[0]);
        }
        if (commandLine->mCommand == eMissionCommand_Enable)
        {
            // next part of mission starts from this trigger
            const MissionObjectLine* triggerLine = mMissionFile.GetObjectLine(commandLine->mParams[0]);
            const bool isOtherMission = triggerLine && triggerLine->IsPermanent() && (triggerLine->mType != eMissionObjectType_Trigger);
            if (triggerLine && IsScriptTrigger(*triggerLine) && !isOtherMission)
            {
                add_next_line(GetScriptLineNumber(*triggerLine));
            }
        }
    }
    return true;
}

bool MissionScript::IsCommandSupported(const MissionCommandLine& commandLine)
{
    const MissionObjectLine* objectLine = mMissionFile.GetObjectLine(commandLine.mParams[0]);
    switch (commandLine.mCommand)
    {
        case eMissionCommand_Startup: // start script runs only one time
        case eMissionCommand_COUNT:
            return false;

        case eMissionCommand_IncCount:
        case eMissionCommand_DecCount:
        case eMissionCommand_Compare:
            return (objectLine != nullptr);

        case eMissionCommand_BankAlarmOn:
            return (mMissionFile.GetObjectLine(commandLine.mParams[3]) != nullptr);

        case eMissionCommand_BankAlarmOff:
        case eMissionCommand_Goto:
        case eMissionCommand_Locate:
        case eMissionCommand_LocateStopped:
        case eMissionCommand_WaitForPlayer:
        case eMissionCommand_GeneralOnscreen:
        case eMissionCommand_LockDoor:
        case eMissionCommand_UnlockDoor:
        case eMissionCommand_StartModel:
        case eMissionCommand_SetNoCollide:
        case eMissionCommand_SetCollide:
        case eMissionCommand_FreeUpCar:
        case eMissionCommand_ModelFuture:
            return (objectLine != nullptr);

        case eMissionCommand_Enable:
            return !objectLine || objectLine->IsPermanent() || IsScriptTrigger(*objectLine) || IsMovingTrigger(*objectLine) ||
                IsClockTrigger(*objectLine) || (objectLine->mType == eMissionObjectType_OneTrigger) ||
                (mMissionDoors.GetDoor(objectLine->mLineNumber) != nullptr);

        case eMissionCommand_SetKillTrig:
            return objectLine && (IsScriptTrigger(*objectLine) || IsClockTrigger(*objectLine));

        case eMissionCommand_Destroy:
        case eMissionCommand_IsGoalDead:
            return true;

        case eMissionCommand_PedOn:
            return objectLine && (objectLine->mType == eMissionObjectType_FuturePed) && MissionObjects::IsPedestrianTaskSupported(objectLine->mParams[0]);

        case eMissionCommand_ChangePedType:
            return objectLine && IsPedestrianLine(*objectLine) && MissionObjects::IsPedestrianTaskSupported(commandLine.mParams[3]);

        case eMissionCommand_PedSendTo:
        case eMissionCommand_WaitForPed:
        {
            const MissionObjectLine* pedestrianLine = mMissionFile.GetObjectLine(commandLine.mParams[3]);
            return objectLine && pedestrianLine && IsPedestrianLine(*pedestrianLine);
        }

        case eMissionCommand_ParkedOn:
        case eMissionCommand_CheckCar:
        case eMissionCommand_Steal:
        case eMissionCommand_ExplodeCar:
        case eMissionCommand_KillCar:
        case eMissionCommand_ParkedPixelsOn:
        case eMissionCommand_CarOn:
        case eMissionCommand_PixelCarOn:
        case eMissionCommand_HellOn:
        case eMissionCommand_PlayerAreBothOnscreen:
        case eMissionCommand_DummyOn:
        case eMissionCommand_DummyOff:
        case eMissionCommand_DummyDriveOn:
        case eMissionCommand_PedOutOfCar:
        case eMissionCommand_SetBomb:
        case eMissionCommand_HuntOff:
            return objectLine && IsCarLine(*objectLine);

        case eMissionCommand_RemapCar:
            return objectLine && IsCarLine(*objectLine) && (commandLine.mParams[3] >= NO_REMAP) && (commandLine.mParams[3] <= MAX_CAR_REMAPS);

        case eMissionCommand_DoModel:
        case eMissionCommand_ReturnControl:
        {
            const MissionCommandLine* startLine = mMissionFile.GetCommandLine(commandLine.mParams[0]);
            return startLine && (startLine->mCommand == eMissionCommand_StartModel);
        }

        case eMissionCommand_HuntOn:
        {
            const MissionObjectLine* targetLine = mMissionFile.GetObjectLine(commandLine.mParams[3]);
            return objectLine && IsCarLine(*objectLine) && targetLine && IsPedestrianLine(*targetLine);
        }

        case eMissionCommand_AreBothOnscreen:
        case eMissionCommand_Escort:
        {
            const MissionObjectLine* otherCarLine = mMissionFile.GetObjectLine(commandLine.mParams[3]);
            return objectLine && IsCarLine(*objectLine) && otherCarLine && IsCarLine(*otherCarLine);
        }

        case eMissionCommand_ModelHunt:
            for (int icar = 0; icar < commandLine.mParams[3]; ++icar)
            {
                const MissionObjectLine* carLine = mMissionFile.GetObjectLine(commandLine.mParams[0] + icar);
                if (!carLine || !IsCarLine(*carLine))
                    return false;
            }
            return true;

        case eMissionCommand_SendTo:
            return objectLine && mMissionFile.GetObjectLine(commandLine.mParams[3]);

        case eMissionCommand_Explode:
        case eMissionCommand_ExplNoFire:
        case eMissionCommand_PlainExplBuilding:
            return objectLine && (commandLine.mParams[3] >= eBlockFace_W) && (commandLine.mParams[3] <= eBlockFace_S);

        case eMissionCommand_PedBack:
        {
            const MissionObjectLine* pedestrianLine = mMissionFile.GetObjectLine(commandLine.mParams[3]);
            return objectLine && IsCarLine(*objectLine) && pedestrianLine && IsPedestrianLine(*pedestrianLine);
        }

        case eMissionCommand_GetDriverInfo:
        case eMissionCommand_StartHiredEsc:
        case eMissionCommand_GarageSend:
            return objectLine && IsCarLine(*objectLine) && mMissionFile.GetObjectLine(commandLine.mParams[3]);

        case eMissionCommand_GetCarInfo:
            return objectLine && IsPedestrianLine(*objectLine) && mMissionFile.GetObjectLine(commandLine.mParams[3]);

        case eMissionCommand_SetupRepo:
        {
            const MissionObjectLine* ownerLine = mMissionFile.GetObjectLine(commandLine.mParams[3]);
            return objectLine && IsCarLine(*objectLine) && ownerLine && IsPedestrianLine(*ownerLine);
        }

        case eMissionCommand_DoRepo:
            return objectLine && IsCarLine(*objectLine);

        case eMissionCommand_MPhone:
        case eMissionCommand_Answer:
            return objectLine && (objectLine->mType == eMissionObjectType_Telephone);

        case eMissionCommand_Throw:
        case eMissionCommand_ThrowToPoint:
            return objectLine && mMissionFile.GetObjectLine(commandLine.mParams[3]);

        case eMissionCommand_Obtain:
        case eMissionCommand_MakeObj:
        case eMissionCommand_KillObj:
        case eMissionCommand_DropOn:
        case eMissionCommand_KillDrop:
        case eMissionCommand_GotoDropoff:
            return objectLine && ((objectLine->mType == eMissionObjectType_Future) || (objectLine->mType == eMissionObjectType_FutureDrop));

        case eMissionCommand_DoGta:
            return objectLine && (objectLine->mType == eMissionObjectType_GtaDemand) &&
                (objectLine->mParams[0] >= 0) && (objectLine->mParams[0] < (int) mCranes.size());

        case eMissionCommand_Crane:
            return GetCrane(commandLine.mParams[0]) && mMissionFile.GetObjectLine(commandLine.mParams[3]);

        case eMissionCommand_StartChopper:
            return objectLine && mMissionFile.GetObjectLine(commandLine.mParams[3]);

        case eMissionCommand_Arrow:
        case eMissionCommand_RedArrow:
            return objectLine || (commandLine.mParams[0] < 0);

        case eMissionCommand_DeadArrested:
        case eMissionCommand_IsPedInCar:
        case eMissionCommand_RemapPed:
        case eMissionCommand_KillPed:
        case eMissionCommand_ExplPed:
        case eMissionCommand_PedWeapon:
        case eMissionCommand_PedPolice:
        case eMissionCommand_IsPedArrested:
        case eMissionCommand_IsPedStunned:
        case eMissionCommand_SetPedSpeed:
        case eMissionCommand_CheckPedBack:
            return objectLine && IsPedestrianLine(*objectLine);

        case eMissionCommand_PowerUpOn:
        case eMissionCommand_PowerUpOff:
        case eMissionCommand_IsPowerUpDone:
            return objectLine && (objectLine->mType == eMissionObjectType_PowerUp);

        case eMissionCommand_IsPlayerOnTrain:
        case eMissionCommand_WreckTrain:
            return objectLine != nullptr;

        case eMissionCommand_ChangeBlock:
        case eMissionCommand_ChangeType:
        {
            if ((objectLine == nullptr) || (objectLine->mType != eMissionObjectType_BlockInfo))
                return false;

            const bool isInsideMap = GameMapManager::IsInsideMap(objectLine->mPosition);
            const bool isFace = (objectLine->mParams[0] >= 0) && (objectLine->mParams[0] < eBlockFace_COUNT);
            return isInsideMap && ((commandLine.mCommand == eMissionCommand_ChangeBlock) || isFace);
        }

        case eMissionCommand_DoorOn:
        case eMissionCommand_DoorOff:
        case eMissionCommand_OpenDoor:
        case eMissionCommand_CloseDoor:
            return (mMissionDoors.GetDoor(commandLine.mParams[0]) != nullptr);

        case eMissionCommand_Park:
            return (mMissionDoors.GetDoor(commandLine.mParams[0]) != nullptr) && (commandLine.mParams[3] >= 0) && (commandLine.mParams[3] <= 3);

        case eMissionCommand_NextKick:
            return (mMissionFile.GetCommandLine(commandLine.mParams[3]) != nullptr);

        case eMissionCommand_FrenzySet:
            return (mMissionFile.GetCommandLine(commandLine.mParams[0]) != nullptr);

        default:
            return true;
    }
}

MissionProcess* MissionScript::StartProcess(MissionCommandLine* commandLine, HumanPlayer* player)
{
    for (MissionProcess& currProcess: mProcesses)
    {
        if (currProcess.mCommandLine == nullptr)
        {
            currProcess.mCommandLine = commandLine;
            currProcess.mPlayer = player;
            return &currProcess;
        }
    }
    gConsole.LogMessage(eLogMessage_Warning, "No free process for mission line %d", commandLine->mLineNumber);
    return nullptr;
}

void MissionScript::EndProcess(MissionProcess& process)
{
    if (process.mTrigger)
    {
        process.mTrigger->mIsEnabled = true;
    }
    process = MissionProcess();
}

void MissionScript::EndKillFrenzyProcesses(const MissionProcess& currentProcess)
{
    for (MissionProcess& currProcess: mProcesses)
    {
        if ((&currProcess != &currentProcess) && currProcess.mCommandLine && (currProcess.mPlayer == currentProcess.mPlayer) &&
            (currProcess.mType == eMissionProcessType_KillFrenzy))
        {
            EndProcess(currProcess);
        }
    }
}

template<typename TFunc>
void MissionScript::ShowToPlayers(TFunc showProc) const
{
    for (HumanPlayer* currPlayer: gCarnageGame.mHumanPlayers)
    {
        if (currPlayer)
        {
            showProc(currPlayer);
        }
    }
}

void MissionScript::UpdateProcess(MissionProcess& process)
{
    MissionCommandLine& commandLine = *process.mCommandLine;

    // only start script can have unsupported commands, skip them
    const eMissionCommandResult result = IsCommandSupported(commandLine) ? RunCommand(process, commandLine) : eMissionCommandResult_Next;
    if (process.mCommandLine != &commandLine) // process can stop its own group
        return;

    process.mIsNewCommand = false;
    if (result == eMissionCommandResult_Wait)
        return;

    const bool isNext = (result == eMissionCommandResult_Next);
    if (isNext && HasReward(commandLine.mCommand) && (commandLine.mParams[4] > 0))
    {
        process.mPlayer->AddScore(commandLine.mParams[4] * process.mPlayer->GetScoreMultiplier());
    }

    process.mCommandLine = mMissionFile.GetNextCommandLine(commandLine, commandLine.mParams[isNext ? 1 : 2]);
    process.mIsNewCommand = true;
    if (process.mCommandLine == nullptr)
    {
        EndProcess(process);
    }
}

eMissionCommandResult MissionScript::RunCommand(MissionProcess& process, const MissionCommandLine& commandLine)
{
    const int* params = commandLine.mParams;
    HumanPlayer* player = process.mPlayer;
    MissionObjectLine* objectLine = mMissionFile.GetObjectLine(params[0]);
    GameObject* object = mMissionObjects.GetObject(objectLine);
    Vehicle* car = ToVehicle(object);
    Pedestrian* pedestrian = ToPedestrian(object);
    const bool isDrivenByPlayer = car && (car == player->mCharacter->mCurrentCar) && player->mCharacter->IsCarDriver();

    auto next_if = [](bool condition) { return condition ? eMissionCommandResult_Next : eMissionCommandResult_Branch; };

    switch (commandLine.mCommand)
    {
        case eMissionCommand_Kickstart:
            process.mCommandLine->mParams[3] = 0;
            Kickstart(process, *process.mCommandLine);
        break;

        case eMissionCommand_NextKick:
            Kickstart(process, *mMissionFile.GetCommandLine(params[3]));
        break;

        case eMissionCommand_KillProcess:
        case eMissionCommand_KillSideProc:
            for (int inumber = 1; inumber <= MaxGroupProcesses; ++inumber)
            {
                EndGroupProcess(params[0], inumber);
            }
        break;

        case eMissionCommand_KillSpecProc:
            EndGroupProcess(params[0], params[3]);
        break;

        case eMissionCommand_KeepThisProc:
            process.mType = eMissionProcessType_Permanent;
        break;

        case eMissionCommand_Reset:
            ResetMission(process);
        break;

        case eMissionCommand_ResetWithBriefs:
            ResetMission(process);
            player->mHUD.ClearMissionMessages();
        break;

        case eMissionCommand_MissionEnd:
            // this reward uses old multiplier
            player->AddScore(params[4] * player->GetScoreMultiplier());
            player->IncScoreMultiplier();
        break;

        case eMissionCommand_DoNowt: // process stays here until other process stops it
        case eMissionCommand_DriveOn:
        case eMissionCommand_Xxxx:
            return eMissionCommandResult_Wait;

        case eMissionCommand_Enable:
            EnableTrigger(params[0], true);
            if (MissionDoor* door = mMissionDoors.GetDoor(params[0]))
            {
                door->mIsEnabled = true;
            }
        break;

        case eMissionCommand_Disable:
            EnableTrigger(params[0], false);
            process.mTrigger = nullptr; // from now only script can enable it
        break;

        case eMissionCommand_SetKillTrig:
            for (MissionTrigger& currTrigger: mTriggers)
            {
                // this type stops nothing
                if ((currTrigger.mObjectLine == objectLine) && (objectLine->mType != eMissionObjectType_AltDamageTrig))
                {
                    currTrigger.mKillLineNumber = params[3];
                    currTrigger.mKillNumber = params[4];
                }
            }
        break;

        case eMissionCommand_Survive:
            if (process.mIsNewCommand)
            {
                process.mWaitTicks = params[3];
                return eMissionCommandResult_Wait;
            }
            return (--process.mWaitTicks > 0) ? eMissionCommandResult_Wait : eMissionCommandResult_Next;

        case eMissionCommand_IncCount:
            ++objectLine->mParams[0];
            return next_if((params[3] >= 0) && (objectLine->mParams[0] >= params[3]));

        case eMissionCommand_DecCount:
            --objectLine->mParams[0];
            return next_if(objectLine->mParams[0] <= 0);

        case eMissionCommand_Compare:
            return next_if(objectLine->mParams[0] == params[3]);

        case eMissionCommand_DeadArrested:
            return next_if(mMissionObjects.IsDestroyed(*objectLine) || (pedestrian && pedestrian->IsArrested()));

        case eMissionCommand_IsPedInCar:
        {
            const bool isInCar = pedestrian && pedestrian->IsCarPassenger();
            return next_if(isInCar && ((params[3] < 0) || (params[3] == pedestrian->mCurrentCar->mCarInfo->mModelID)));
        }

        case eMissionCommand_BankRobbery:
            player->AddWantedPoints(gGameParams.mWantedPointsForRobBank);
            if (isDrivenByPlayer && !player->TryDelayCrime(eCrime_RobBank))
            {
                player->AddCrime(eCrime_RobBank);
            }
        break;

        case eMissionCommand_BankAlarmOn:
            StartAlarm(*mMissionFile.GetObjectLine(params[3]));
        break;

        case eMissionCommand_BankAlarmOff:
            StopAlarm(*objectLine);
        break;

        case eMissionCommand_DelayCrime:
        {
            const eCrime crime = GetDelayedCrime(params[2]);
            if (car && (crime != eCrime_COUNT))
            {
                player->SetDelayedCrime(car, crime, params[3]);
            }
        }
        break;

        case eMissionCommand_StartChopper:
            mMissionHelicopter.Start(player, objectLine->GetPosition(), objectLine->mParams[1], mMissionObjects.GetPosition(*mMissionFile.GetObjectLine(params[3])));
        break;

        case eMissionCommand_IncHeads:
            if (player->GetWantedLevel() < GAME_MAX_WANTED_LEVEL)
            {
                player->SetWantedLevel(player->GetWantedLevel() + params[0]);
                player->AddCrime(eCrime_HitCar);
            }
        break;

        case eMissionCommand_ScoreCheck:
            return next_if(player->GetScore() >= params[0]);

        case eMissionCommand_FreezeEnter:
        case eMissionCommand_UnfreezeEnter:
            player->SetEnterExitLocked(commandLine.mCommand == eMissionCommand_FreezeEnter);
        break;

        case eMissionCommand_FreezeTimed: // has no effect
        break;

        case eMissionCommand_End:
            if (params[0] == eMissionResult_Success)
            {
                EndLevel(eMissionResult_Success, 1);
            }
            else
            {
                EndLevel(eMissionResult_Failed);
            }
            process.mTrigger = nullptr;
            EndProcess(process);
            return eMissionCommandResult_Wait;

        case eMissionCommand_DropWantedLevel:
            if (!player->mCharacter->IsArrested())
            {
                player->SetWantedLevel(0);
            }
        break;

        case eMissionCommand_AddALife:
            player->AddLife();
        break;

        case eMissionCommand_Goto:
            return WaitForGoal(process, glm::ivec2(mMissionObjects.GetMapBlock(*objectLine)) == player->GetMapBlock());

        case eMissionCommand_Locate:
        case eMissionCommand_LocateStopped:
        {
            const bool isAtPlace = IsOnFootAtPlace(player->mCharacter, mMissionObjects.GetPosition(*objectLine), (params[4] > 0) ? params[4] : DefaultGoalDistance);
            const bool canMove = (commandLine.mCommand == eMissionCommand_Locate);
            return WaitForGoal(process, isAtPlace && (canMove || (player->mCharacter->GetMoveSpeed() == 0.0f)));
        }

        case eMissionCommand_WaitForPlayer: // despite its name, waits while player is near
        {
            const int distance = params[3];
            const glm::ivec2 offset = player->GetMapBlock() - glm::ivec2(mMissionObjects.GetMapBlock(*objectLine));
            // mistake of GTA1: area is not a square, it has no end to the north and east
            const bool isNear = (offset.x >= -distance) && ((offset.x <= distance) || (offset.y >= -distance)) && (offset.y <= distance);
            return isNear ? eMissionCommandResult_Wait : eMissionCommandResult_Next;
        }

        case eMissionCommand_Destroy:
            return WaitForGoal(process, objectLine && mMissionObjects.IsDestroyed(*objectLine));

        case eMissionCommand_IsGoalDead:
        {
            const MissionObjectLine* killerLine = (params[3] > 0) ? mMissionFile.GetObjectLine(params[3]) : nullptr;
            const bool isOtherKiller = pedestrian && killerLine && (pedestrian->mKillerID != killerLine->mObjectID);
            return next_if(objectLine && mMissionObjects.IsDestroyed(*objectLine) && !isOtherKiller);
        }

        case eMissionCommand_PedOn:
            pedestrian = mMissionObjects.CreatePedestrian(*objectLine, params[3]);
            mMissionObjects.SetPedestrianTask(pedestrian, objectLine->mParams[0], mMissionFile.GetObjectLine(params[4]));
        break;

        case eMissionCommand_ChangePedType:
            if (pedestrian)
            {
                mMissionObjects.SetPedestrianTask(pedestrian, params[3], mMissionFile.GetObjectLine(params[4]));
            }
        break;

        case eMissionCommand_PedSendTo:
            mMissionObjects.SendPedestrian(ToPedestrian(mMissionObjects.GetObject(mMissionFile.GetObjectLine(params[3]))), *objectLine);
        break;

        case eMissionCommand_WaitForPed:
        {
            const GameObject* waitObject = mMissionObjects.GetObject(mMissionFile.GetObjectLine(params[3]));
            if (!waitObject)
                return eMissionCommandResult_Wait;

            const glm::vec3 place = mMissionObjects.GetPosition(*objectLine);
            const glm::vec3& position = waitObject->mTransform.mPosition;
            const bool isAtPlace = GameMapManager::IsSameMapCell(position, place, 1) && (std::fabs(position.y - place.y) < METERS_PER_MAP_UNIT);
            return isAtPlace ? eMissionCommandResult_Next : eMissionCommandResult_Wait;
        }

        case eMissionCommand_RemapPed:
            if (pedestrian)
            {
                pedestrian->SetRemap(MissionObjects::GetPedestrianRemap(params[3]));
            }
        break;

        case eMissionCommand_KillPed:
            if (!pedestrian || (objectLine->mType == eMissionObjectType_Ped) || pedestrian->IsHumanPlayerCharacter())
                return eMissionCommandResult_Branch;

            pedestrian->MarkForDeletion();
        break;

        case eMissionCommand_ExplPed:
            if (pedestrian && pedestrian->mCurrentCar)
            {
                pedestrian->mCurrentCar->SetCurrentDamage(pedestrian->mCurrentCar->GetMaxDamage());
            }
            else if (pedestrian)
            {
                gGameObjectsManager.CreateExplosion(nullptr, pedestrian->mTransform.mPosition);
            }
        break;

        case eMissionCommand_PedWeapon:
            if (pedestrian)
            {
                MissionObjects::SetPedestrianWeapon(pedestrian, params[3]);
            }
        break;

        case eMissionCommand_PedPolice:
            if (pedestrian)
            {
                pedestrian->ChangeToPolice();
            }
        break;

        case eMissionCommand_SetPedSpeed:
            if (pedestrian)
            {
                pedestrian->mMaxMoveSpeed = params[3];
            }
        break;

        case eMissionCommand_IsPedArrested:
            return next_if(pedestrian && pedestrian->IsArrested());

        case eMissionCommand_IsPedStunned:
            return next_if(pedestrian && pedestrian->IsStunned());

        case eMissionCommand_GeneralOnscreen:
        {
            const glm::vec3 position = mMissionObjects.GetPosition(*objectLine);
            return next_if(player->mViewCamera.mOnScreenMapArea.contains(glm::vec2(position.x, position.z)));
        }

        case eMissionCommand_PlayerAreBothOnscreen:
            return next_if(!player->mCharacter->IsTrainPassenger() && IsCarOnscreen(car));

        case eMissionCommand_AreBothOnscreen:
            return next_if(IsCarOnscreen(car) && IsCarOnscreen(ToVehicle(GetMissionObject(params[3]))));

        case eMissionCommand_ParkedOn:
        case eMissionCommand_ParkedPixelsOn:
            return next_if(mMissionObjects.CreateCar(*objectLine) != nullptr);

        case eMissionCommand_HellOn: // model of object line is not used
            return next_if(mMissionObjects.CreateBiker(*objectLine, eVehicle_Bike) != nullptr);

        case eMissionCommand_CarOn:
        case eMissionCommand_PixelCarOn:
            car = mMissionObjects.CreateCar(*objectLine);
            if (car == nullptr)
                return eMissionCommandResult_Branch;

            mMissionObjects.CreateDriver(car);
        break;

        case eMissionCommand_DummyOn:
            if (car)
            {
                mMissionObjects.StartDriving(car);
            }
        break;

        case eMissionCommand_DummyOff:
            if (car)
            {
                SetCarDriving(car, false);
            }
        break;

        case eMissionCommand_DummyDriveOn:
            if (!car || !car->GetCarDriver())
                return eMissionCommandResult_Wait;

            SetCarDriving(car, true);
        break;

        case eMissionCommand_PedOutOfCar:
            return WaitForDriverExit(process);

        case eMissionCommand_GetDriverInfo:
        {
            Pedestrian* driver = car ? car->GetCarDriver() : nullptr;
            if (!driver || driver->IsDead())
                return eMissionCommandResult_Branch;

            mMissionObjects.SetObject(*mMissionFile.GetObjectLine(params[3]), driver);
        }
        break;

        case eMissionCommand_GetCarInfo:
            if (!pedestrian || !pedestrian->mCurrentCar)
                return eMissionCommandResult_Branch;

            mMissionObjects.SetObject(*mMissionFile.GetObjectLine(params[3]), pedestrian->mCurrentCar);
        break;

        case eMissionCommand_PedBack:
        {
            const MissionObjectLine* pedestrianLine = mMissionFile.GetObjectLine(params[3]);
            pedestrian = ToPedestrian(mMissionObjects.GetObject(pedestrianLine));
            if (!pedestrian || mMissionObjects.IsDestroyed(*pedestrianLine))
                return eMissionCommandResult_Branch;

            mMissionObjects.SendPedestrianToCar(pedestrian, car, eCarSeat_Passenger);
        }
        break;

        case eMissionCommand_CheckPedBack:
        {
            if (!pedestrian || mMissionObjects.IsDestroyed(*objectLine))
                return eMissionCommandResult_Branch;

            const bool isPassenger = pedestrian->IsCarPassenger() && (pedestrian->mCurrentSeat != eCarSeat_Driver);
            return isPassenger ? eMissionCommandResult_Next : eMissionCommandResult_Wait;
        }

        case eMissionCommand_CheckCar:
            return next_if(isDrivenByPlayer && ((params[3] < 0) || (params[3] == car->mRemapIndex)));

        case eMissionCommand_Steal:
            if (isDrivenByPlayer)
            {
                player->PlayVoice(SfxVoice_CarStolen);
            }
            return WaitForGoal(process, isDrivenByPlayer);

        case eMissionCommand_LockDoor:
        case eMissionCommand_UnlockDoor:
            if (car)
            {
                car->mIsLocked = (commandLine.mCommand == eMissionCommand_LockDoor);
            }
        break;

        case eMissionCommand_SetNoCollide:
        case eMissionCommand_SetCollide:
            if (car)
            {
                const bool isProtected = (commandLine.mCommand == eMissionCommand_SetNoCollide);
                car->mIsDamageProof = isProtected;
                if (car->mPassengers.empty())
                {
                    car->SetStatic(isProtected); // other cars do not push it
                }
            }
        break;

        case eMissionCommand_FreeUpCar:
            if (car)
            {
                mMissionObjects.ReleaseCar(car);
            }
        break;

        case eMissionCommand_SetupRepo:
            objectLine->mOwnerLineNumber = params[3];
        break;

        case eMissionCommand_DoRepo:
        {
            const bool isTimeOver = (WaitForGoal(process, isDrivenByPlayer) == eMissionCommandResult_Branch);
            MissionObjectLine* ownerLine = mMissionFile.GetObjectLine(objectLine->mOwnerLineNumber);
            if (isTimeOver && car && ownerLine)
            {
                mMissionObjects.SendPedestrianToCar(mMissionObjects.CreatePedestrian(*ownerLine, 0), car, eCarSeat_Driver);
            }
            return isDrivenByPlayer ? eMissionCommandResult_Next : eMissionCommandResult_Wait;
        }

        case eMissionCommand_Obtain:
            {
                glm::vec3 position = player->mCharacter->mTransform.mPosition;
                position.y += METERS_PER_MAP_UNIT; // game makes object above player
                mMissionObjects.CreateObject(*objectLine, position, objectLine->mParams[0], 0);
            }
        break;

        case eMissionCommand_Throw:
        case eMissionCommand_ThrowToPoint:
            if (Obstacle* obstacle = ToObstacle(object))
            {
                const glm::vec3 toTarget = mMissionObjects.GetPosition(*mMissionFile.GetObjectLine(params[3])) - obstacle->mTransform.mPosition;
                obstacle->Kick(ThrowSpeed, Convert::VectorToFix16(Convert::MetersToFixed(glm::vec2(toTarget.x, toTarget.z))));
            }
        break;

        case eMissionCommand_SendTo:
            if (car) // some lines have wrong object here
            {
                mMissionObjects.SendCar(car, mMissionFile.GetObjectLine(params[3])->GetMapBlock());
            }
        break;

        case eMissionCommand_Escort: // car does not follow leader, it drives to same target
        {
            Vehicle* leader = ToVehicle(GetMissionObject(params[3]));
            const AiCharacterController* controller = AiManager::GetAiController(leader ? leader->GetCarDriver() : nullptr);
            const glm::ivec3* targetBlock = controller ? controller->GetRouteTarget() : nullptr;
            if (car && targetBlock)
            {
                mMissionObjects.SendCar(car, *targetBlock);
                car->mEscortLeader = leader;
                car->mIsEscortGuard = (objectLine->mType == eMissionObjectType_Escort);
                car->mShooter.reset();
                leader->mShooter.reset();
            }
        }
        break;

        case eMissionCommand_StartHiredEsc:
        case eMissionCommand_GarageSend:
        {
            const Pedestrian* driver = car ? car->GetCarDriver() : nullptr;
            const AiCharacterController* controller = AiManager::GetAiController(driver);
            if (!car || (controller && controller->HasDriveOrder())) // only HUNTOFF ends the order
                return eMissionCommandResult_Wait;

            if (driver && !driver->IsDead())
            {
                mMissionObjects.SendCar(car, mMissionObjects.GetMapBlock(*mMissionFile.GetObjectLine(params[3])), HiredCarSpeed);
            }
        }
        break;

        case eMissionCommand_HuntOn:
            pedestrian = ToPedestrian(GetMissionObject(params[3]));
            if (car && pedestrian)
            {
                StartHunt(car, pedestrian, params[2]);
            }
        break;

        case eMissionCommand_HuntOff:
            if (car)
            {
                SetCarDriving(car, false);
            }
        break;

        case eMissionCommand_ModelHunt:
            for (int icar = 0; icar < params[3]; ++icar)
            {
                mMissionObjects.CreateHunter(*mMissionFile.GetObjectLine(params[0] + icar), player->mCharacter);
            }
        break;

        case eMissionCommand_ModelFuture:
            return next_if(mMissionObjects.CreateModelCar(*objectLine) != nullptr);

        case eMissionCommand_SetBomb:
            if (car)
            {
                car->SetBomb((eCarBomb) params[3]);
            }
        break;

        case eMissionCommand_ArmedMess:
        case eMissionCommand_DisarmMess:
            player->mHUD.ShowPickupMessage((commandLine.mCommand == eMissionCommand_ArmedMess) ? "bomb_on" : "bomb_off");
        break;

        case eMissionCommand_Explode:
        case eMissionCommand_ExplNoFire:
        case eMissionCommand_PlainExplBuilding:
        {
            const bool hasFire = (commandLine.mCommand != eMissionCommand_ExplNoFire);
            const bool hasRubble = (commandLine.mCommand == eMissionCommand_Explode);
            mMissionObjects.ExplodeWall(player->mCharacter, objectLine->GetMapBlock(), (eBlockFace) params[3], hasFire, hasRubble);
        }
        break;

        case eMissionCommand_ExplLast:
            if (Vehicle* playerCar = player->mCharacter->mCurrentCar)
            {
                playerCar->SetCurrentDamage(playerCar->GetMaxDamage());
            }
        break;

        case eMissionCommand_Crane:
            return WaitForCrane(process);

        case eMissionCommand_DoGta:
            return mCranes[objectLine->mParams[0]].WaitForDemand(*objectLine, params[4]) ? eMissionCommandResult_Next : eMissionCommandResult_Wait;

        case eMissionCommand_ExplodeCar:
            if (car)
            {
                car->SetCurrentDamage(car->GetMaxDamage());
            }
        break;

        case eMissionCommand_KillCar:
            if (car)
            {
                mMissionObjects.RemoveCar(car);
            }
        break;

        case eMissionCommand_RemapCar:
            if (car == nullptr)
                return eMissionCommandResult_Branch;

            car->SetDrawnRemap(params[3]);
        break;

        case eMissionCommand_StartModel:
            if (params[4] <= 0)
                return eMissionCommandResult_Branch;

            process.mCommandLine->mParams[3] = params[4]; // number of remaining cars
            if (!StartModelCar(player, *process.mCommandLine))
                return eMissionCommandResult_Wait;

            player->mRemoteCarWantedPoints = player->GetWantedPoints();
            return eMissionCommandResult_Next;

        case eMissionCommand_DoModel:
            return WaitForModelCars(process);

        case eMissionCommand_ReturnControl:
            mMissionFile.GetCommandLine(params[0])->mParams[3] = 0;
            player->ReturnRemoteControl();
            if (player->mCharacter->IsCarDriver())
            {
                player->AddWantedPoints(player->mRemoteCarWantedPoints);
            }
        break;

        case eMissionCommand_MPhone:
            return RingPhones(process);

        case eMissionCommand_Answer:
            return WaitForAnswer(process);

        case eMissionCommand_MakeObj:
            mMissionObjects.CreateObject(*objectLine, objectLine->GetPosition(), objectLine->mParams[0], params[3]);
        break;

        case eMissionCommand_DropOn:
            object = mMissionObjects.CreateObject(*objectLine, objectLine->GetPosition(), objectLine->mParams[0], params[3]);
            if (object)
            {
                const glm::vec2 blockCenter = object->mTransform.GetPosition2() + METERS_PER_MAP_UNIT * 0.5f; // line has corner of block
                object->SetPosition2(blockCenter);
            }
        break;

        case eMissionCommand_GotoDropoff:
            if (process.mIsNewCommand)
            {
                process.mWaitTicks = params[3] * DropoffTimeTicks;
            }
            if (object && IsOnFootAtPlace(player->mCharacter, object->mTransform.mPosition, DefaultGoalDistance))
                return eMissionCommandResult_Next;

            return (--process.mWaitTicks > 0) ? eMissionCommandResult_Wait : eMissionCommandResult_Branch;

        case eMissionCommand_KillObj:
        case eMissionCommand_KillDrop:
            if (object)
            {
                object->MarkForDeletion();
            }
        break;

        case eMissionCommand_Arrow:
        case eMissionCommand_RedArrow:
            if (objectLine)
            {
                const eHUDArrow arrowType = (commandLine.mCommand == eMissionCommand_Arrow) ? eHUDArrow_Mission : eHUDArrow_Red;
                const glm::vec3 arrowPosition = GetArrowPosition(*objectLine);
                ShowToPlayers([&](HumanPlayer* currPlayer) { currPlayer->mHUD.ShowArrow(arrowType, arrowPosition); });
            }
            else
            {
                player->mHUD.HideArrow(eHUDArrow_Mission); // only RED_ARROW_OFF hides red arrow
            }
        break;

        case eMissionCommand_ArrowCar:
        case eMissionCommand_ArrowPed:
            if (GameObject* targetObject = mMissionObjects.GetObject(objectLine))
            {
                player->mHUD.ShowArrow(eHUDArrow_Mission, targetObject);
            }
        break;

        case eMissionCommand_ArrowOff:
            player->mHUD.HideArrow(eHUDArrow_Mission);
        break;

        case eMissionCommand_RedArrowOff:
            player->mHUD.HideArrow(eHUDArrow_Red);
        break;

        case eMissionCommand_PowerUpOn:
            CreatePowerup(*objectLine);
        break;

        case eMissionCommand_PowerUpOff:
            if (GameObject* powerup = FindPowerup(*objectLine))
            {
                powerup->MarkForDeletion();
            }
        break;

        case eMissionCommand_IsPowerUpDone:
            return WaitForPowerup(process);

        case eMissionCommand_WaitForPlayers:
            return next_if(mMissionRace.HasEveryonePassed(objectLine));

        case eMissionCommand_IsPlayerOnTrain:
        {
            // object line keeps train for next commands
            const int trainID = gTrains.GetTrainID(player->mCharacter);
            if (trainID >= 0)
            {
                objectLine->mParams[0] = trainID;
            }
            return next_if(trainID >= 0);
        }

        case eMissionCommand_WreckTrain:
            gTrains.WreckTrain(objectLine->mParams[0]);
        break;

        case eMissionCommand_WreckCurrTrain:
        {
            const int trainID = gTrains.GetTrainID(player->mCharacter);
            if (trainID < 0)
                return eMissionCommandResult_Branch;

            gTrains.WreckTrain(trainID);
        }
        break;

        case eMissionCommand_IsATrainWrecked:
            return next_if(gTrains.IsAnyTrainWrecked());

        case eMissionCommand_ChangeBlock:
        case eMissionCommand_ChangeType:
        {
            const glm::ivec3 block = objectLine->GetMapBlock() - glm::ivec3(0, 0, 1);
            if (commandLine.mCommand == eMissionCommand_ChangeBlock)
            {
                gGameMap.ChangeBlockType(block, objectLine->mParams[0]);
            }
            else
            {
                gGameMap.ChangeBlockFace(block, (eBlockFace) objectLine->mParams[0], objectLine->mParams[1]);
            }
            gRenderManager.mMapRenderer.UpdateMapMesh(block.x, block.y);
            gPhysics.UpdateMapCollisionShape(block.x, block.y);
        }
        break;

        case eMissionCommand_DoorOn:
        case eMissionCommand_DoorOff:
        {
            MissionDoor* door = mMissionDoors.GetDoor(params[0]);
            if (door->IsMoving())
                return eMissionCommandResult_Wait;

            door->mIsEnabled = (commandLine.mCommand == eMissionCommand_DoorOn);
        }
        break;

        case eMissionCommand_OpenDoor:
        case eMissionCommand_CloseDoor:
            mMissionDoors.GetDoor(params[0])->SetOpen(commandLine.mCommand == eMissionCommand_OpenDoor);
        break;

        case eMissionCommand_Park:
            return WaitForParking(process);

        case eMissionCommand_MessageBrief:
            ShowToPlayers([&](HumanPlayer* currPlayer) { currPlayer->ShowMissionMessage(params[4]); });
        break;

        case eMissionCommand_FrenzyBrief:
            player->mHUD.PushKillFrenzyMessage(cxx::va("%d", params[4]));
        break;

        case eMissionCommand_PhoneBrief:
            player->ShowMissionBriefing(GetBriefText(commandLine), eSpriteID_Arrow_PhoneMessage);
        break;

        case eMissionCommand_SpeechBrief:
            player->ShowMissionBriefing(GetBriefText(commandLine), eSpriteID_Arrow_SpeechMessage);
        break;

        case eMissionCommand_MobileBrief:
            ShowToPlayers([&](HumanPlayer* currPlayer) { currPlayer->ShowMissionBriefing(GetBriefText(commandLine), eSpriteID_Arrow_MobileMessage); });
        break;

        case eMissionCommand_PagerBrief:
            player->ShowPagerMessage(GetBriefText(commandLine));
        break;

        case eMissionCommand_PagerBriefTimed:
            player->mHUD.PushTimedPagerMessage(GetBriefText(commandLine), params[3]);
        break;

        case eMissionCommand_CancelBriefing:
            if (const MissionCommandLine* briefLine = mMissionFile.GetCommandLine(params[0]))
            {
                player->mHUD.CancelTimedPagerMessage(GetBriefText(*briefLine));
            }
        break;

        case eMissionCommand_KfProcess:
            process.mType = eMissionProcessType_KillFrenzy;
        break;

        case eMissionCommand_ResetKf:
            EndKillFrenzyProcesses(process);
        break;

        case eMissionCommand_FrenzySet:
            mMissionFile.GetCommandLine(params[0])->mParams[3] = player->GetScore();
        break;

        case eMissionCommand_FrenzyCheck:
            if (player->GetScore() - params[3] < params[0])
                return eMissionCommandResult_Branch;

            player->PlayVoice(SfxVoice_Excellent);
        break;

        case eMissionCommand_StopFrenzy:
            player->StopKillFrenzy();
        break;

        case eMissionCommand_KfBriefTimed:
            player->SetMissionTimer(eMissionTimer_KillFrenzy, params[3]);
            player->PlayVoice(SfxVoice_KillFrenzy);
        break;

        case eMissionCommand_KfCancelBriefing:
            player->StopMissionTimer(eMissionTimer_KillFrenzy);
        break;

        case eMissionCommand_KfBriefGeneral:
            player->SetMissionTimer(eMissionTimer_General, params[3]);
        break;

        case eMissionCommand_KfCancelGeneral:
            player->StopMissionTimer(eMissionTimer_General);
        break;

        default:
            debug_assert(false);
        break;
    }
    return eMissionCommandResult_Next;
}

void MissionScript::Kickstart(const MissionProcess& process, MissionCommandLine& kickLine)
{
    MissionCommandLine* startLine = mMissionFile.GetNextCommandLine(*process.mCommandLine, process.mCommandLine->mParams[0]);
    if (!IsScriptSupported(startLine))
        return;

    if (MissionProcess* newProcess = StartProcess(startLine, process.mPlayer))
    {
        newProcess->mType = process.mType;
        newProcess->mKickLineNumber = kickLine.mLineNumber;
        newProcess->mKickNumber = ++kickLine.mParams[3];
    }
}

void MissionScript::EndGroupProcess(int kickLineNumber, int kickNumber)
{
    for (MissionProcess& currProcess: mProcesses)
    {
        if (currProcess.mCommandLine && (currProcess.mKickLineNumber == kickLineNumber) && (currProcess.mKickNumber == kickNumber))
        {
            EndProcess(currProcess);
        }
    }
}

void MissionScript::StartAlarm(const MissionObjectLine& objectLine)
{
    StopAlarm(objectLine);

    MissionAlarm alarm;
    alarm.mObjectLine = &objectLine;
    alarm.mSoundEmitter = gAudioManager.CreateEmitter(nullptr, objectLine.GetPosition());
    mAlarms.push_back(alarm);
}

void MissionScript::StopAlarm(const MissionObjectLine& objectLine)
{
    for (auto it = mAlarms.begin(); it != mAlarms.end(); ++it)
    {
        if (it->mObjectLine == &objectLine)
        {
            it->mSoundEmitter->ReleaseEmitter(true);
            mAlarms.erase(it);
            return;
        }
    }
}

void MissionScript::StopAlarms()
{
    for (MissionAlarm& currAlarm: mAlarms)
    {
        currAlarm.mSoundEmitter->ReleaseEmitter(true);
    }
    mAlarms.clear();
}

void MissionScript::UpdateAlarms()
{
    for (MissionAlarm& currAlarm: mAlarms)
    {
        // alarm is silent while player is far away, start it again when player comes back
        if (!currAlarm.mSoundEmitter->IsPlaying(0))
        {
            currAlarm.mSoundEmitter->StartSound(0, gAudioManager.GetSound(eSfxSampleType_Level, SfxLevel_BankAlarm), SfxFlags_Loop);
        }
    }
}

void MissionScript::ResetMission(const MissionProcess& currentProcess)
{
    for (MissionProcess& currProcess: mProcesses)
    {
        if ((&currProcess != &currentProcess) && currProcess.mCommandLine && (currProcess.mType == eMissionProcessType_Normal) &&
            (currProcess.mCommandLine->mCommand != eMissionCommand_MPhone))
        {
            EndProcess(currProcess);
        }
    }

    for (MissionTrigger& currTrigger: mTriggers)
    {
        if (!currTrigger.mObjectLine->IsPermanent())
        {
            currTrigger.mIsEnabled = false;
        }
    }
    mMissionDoors.Reset();
    mMissionObjects.RemoveTemporaryObjects();
    StopAlarms();
    mMissionObjects.StopPhones();
    currentProcess.mPlayer->mHUD.HideArrow(eHUDArrow_Mission);
}

eMissionCommandResult MissionScript::RingPhones(MissionProcess& process)
{
    MissionCommandLine& commandLine = *process.mCommandLine;
    const glm::ivec2 distance = glm::abs(process.mPlayer->GetMapBlock() - glm::ivec2(mMissionFile.GetObjectLine(commandLine.mParams[0])->mPosition));
    if (std::max(distance.x, distance.y) > PhonesMaxDistance)
    {
        mMissionObjects.StopPhones();
        process.mTrigger = nullptr; // it works again after player comes back
        EndProcess(process);
        return eMissionCommandResult_Wait;
    }

    if (process.mIsNewCommand)
    {
        process.mWaitTicks = 0;
    }
    const int cycleTicks = process.mWaitTicks++ % PhonesCycleTicks;
    bool hasSound = false;
    for (int iphone = 0; iphone < commandLine.mParams[2]; ++iphone)
    {
        Obstacle* phone = GetGroupPhone(commandLine, iphone);
        if (phone == nullptr)
            continue;

        if (IsOnFootAtPlace(process.mPlayer->mCharacter, phone->mTransform.mPosition, DefaultGoalDistance))
        {
            ResetMission(process);
            process.mPlayer->mHUD.ClearMissionMessages();
            mMissionFile.GetObjectLine(commandLine.mParams[0] + iphone)->mObjectID = GAMEOBJECT_ID_NULL; // each phone gives only one mission
            process.mPlayer->mPhoneDelayTicks = PhonesDelayTicks;
            process.mCommandLine = GetPhoneCommandLine(commandLine, iphone);
            process.mIsNewCommand = true;
            return eMissionCommandResult_Wait;
        }

        RingPhone(phone, (cycleTicks < PhonesRingTicks) ? 2 : 1, !hasSound);
        hasSound = true; // one sound for whole group
    }
    return eMissionCommandResult_Wait;
}

eMissionCommandResult MissionScript::WaitForDriverExit(MissionProcess& process)
{
    GameObject* object = mMissionObjects.GetObject(mMissionFile.GetObjectLine(process.mCommandLine->mParams[0]));
    if (object == nullptr)
        return eMissionCommandResult_Wait;

    const Vehicle* car = ToVehicle(object);
    Pedestrian* driver = car ? car->GetCarDriver() : ToPedestrian(object);
    if (!driver || !driver->mCurrentCar)
        return eMissionCommandResult_Next;

    if (!driver->IsEnteringOrExitingCar())
    {
        if (AiCharacterController* controller = AiManager::GetAiController(driver))
        {
            controller->WaitInCar();
        }
        driver->LeaveCar();
    }
    return eMissionCommandResult_Wait;
}

eMissionCommandResult MissionScript::WaitForAnswer(MissionProcess& process)
{
    const int* params = process.mCommandLine->mParams;
    Obstacle* phone = mMissionObjects.GetPhone(mMissionFile.GetObjectLine(params[0]));
    if (phone == nullptr)
        return eMissionCommandResult_Branch;

    if (process.mIsNewCommand)
    {
        process.mWaitTicks = 0;
    }

    const int ringIndex = process.mWaitTicks++ / AnswerRingTicks;
    const bool isAnswered = IsOnFootAtPlace(process.mPlayer->mCharacter, phone->mTransform.mPosition, DefaultGoalDistance);
    if (isAnswered || (ringIndex >= params[3] - 1)) // last ring has no time
    {
        phone->SetFrame(0);
        phone->StopGameObjectSounds();
        return isAnswered ? eMissionCommandResult_Next : eMissionCommandResult_Branch;
    }
    RingPhone(phone, 2 - ringIndex % 2, true);
    return eMissionCommandResult_Wait;
}

Obstacle* MissionScript::GetGroupPhone(const MissionCommandLine& commandLine, int phoneIndex)
{
    Obstacle* phone = mMissionObjects.GetPhone(mMissionFile.GetObjectLine(commandLine.mParams[0] + phoneIndex));
    return (phone && IsScriptSupported(GetPhoneCommandLine(commandLine, phoneIndex))) ? phone : nullptr;
}

MissionCommandLine* MissionScript::GetPhoneCommandLine(const MissionCommandLine& commandLine, int phoneIndex)
{
    MissionCommandLine* phoneLine = mMissionFile.GetNextCommandLine(commandLine, commandLine.mParams[1]);
    for (int iline = 0; phoneLine && (iline < phoneIndex); ++iline)
    {
        phoneLine = mMissionFile.GetNextCommandLine(*phoneLine, 0);
    }
    return phoneLine;
}

bool MissionScript::ArePhonesRinging() const
{
    return std::any_of(std::begin(mProcesses), std::end(mProcesses), [](const MissionProcess& process)
    {
        return process.mCommandLine && (process.mCommandLine->mCommand == eMissionCommand_MPhone);
    });
}

eMissionCommandResult MissionScript::WaitForCrane(const MissionProcess& process)
{
    const int* params = process.mCommandLine->mParams;
    MissionCrane* crane = GetCrane(params[0]);
    if (process.mIsNewCommand)
    {
        HumanPlayer* player = process.mPlayer;
        Vehicle* car = player->mCharacter->GetControlledCar();
        const bool isAtPlace = car && mMissionFile.GetObjectLine(params[3])->IsInRadius(player->GetMapBlock(), 0);
        return (isAtPlace && crane->TakeCar(player, car)) ? eMissionCommandResult_Wait : eMissionCommandResult_Branch;
    }

    if ((crane->mState == eMissionCraneState_MoveToCar) || (crane->mState == eMissionCraneState_LiftCar))
        return eMissionCommandResult_Wait;

    if (crane->mState != eMissionCraneState_CarryCar)
        return eMissionCommandResult_Branch;

    crane->PayForCar();
    return eMissionCommandResult_Next;
}

glm::vec3 MissionScript::GetArrowPosition(const MissionObjectLine& objectLine) const
{
    if (const GameObject* targetObject = mMissionObjects.GetObject(&objectLine))
        return targetObject->mTransform.mPosition;

    glm::vec3 position = objectLine.GetPosition();
    const bool isBlockCorner = (Convert::MetersToPixels(position.x) % PIXELS_PER_MAP_UNIT == 0) && (Convert::MetersToPixels(position.z) % PIXELS_PER_MAP_UNIT == 0);
    if (isBlockCorner)
    {
        const float halfBlock = Convert::MapUnitsToMeters(0.5f);
        position += glm::vec3(halfBlock, 0.0f, halfBlock);
    }
    return position;
}

eMissionCommandResult MissionScript::WaitForGoal(MissionProcess& process, bool isDone)
{
    if (process.mIsNewCommand)
    {
        process.mWaitTicks = process.mCommandLine->mParams[3];
    }

    if (isDone)
        return eMissionCommandResult_Next;

    const bool isTimeOver = (process.mWaitTicks > 0) && (--process.mWaitTicks == 0);
    return isTimeOver ? eMissionCommandResult_Branch : eMissionCommandResult_Wait;
}

eMissionCommandResult MissionScript::WaitForPowerup(MissionProcess& process)
{
    const int* params = process.mCommandLine->mParams;
    if (process.mIsNewCommand)
    {
        process.mWaitTicks = params[3];
    }

    const MissionObjectLine& objectLine = *mMissionFile.GetObjectLine(params[0]);
    if (FindPowerup(objectLine) == nullptr)
        return eMissionCommandResult_Next;

    if (--process.mWaitTicks > 0)
        return eMissionCommandResult_Wait;

    if (objectLine.mParams[0] == ePowerupType_MissionPrize)
    {
        process.mPlayer->PlayVoice(SfxVoice_PlayerDies);
    }
    return eMissionCommandResult_Branch;
}

eMissionCommandResult MissionScript::WaitForParking(MissionProcess& process)
{
    static const glm::ivec2 ParkingDirections[] = { {0, -1}, {1, 0}, {0, 1}, {-1, 0} };
    static const int ParkingExitDistance = 10; // player gets out at this distance from door, pixels

    const int* params = process.mCommandLine->mParams;
    HumanPlayer* player = process.mPlayer;
    Pedestrian* pedestrian = player->mCharacter;
    if (!pedestrian->IsCarDriver() || pedestrian->IsDead())
        return eMissionCommandResult_Wait;

    Vehicle* car = pedestrian->mCurrentCar;
    if (process.mParkingCarID == GAMEOBJECT_ID_NULL)
    {
        process.mParkingCarID = car->mObjectID;
        car->mIsDamageProof = true;

        const MissionObjectLine* cameraLine = (params[2] > 0) ? mMissionFile.GetObjectLine(params[2]) : nullptr;
        const bool isAtCameraPlace = cameraLine ? cameraLine->IsInRadius(player->GetMapBlock(), 0) :
            (process.mTrigger && IsPlayerAtTrigger(*process.mTrigger, player));
        if (isAtCameraPlace)
        {
            player->HoldCamera(car->mTransform.mPosition);
        }
    }

    if (process.mParkingCarID != car->mObjectID)
        return eMissionCommandResult_Wait;

    MissionDoor* door = mMissionDoors.GetDoor(params[0]);
    const glm::ivec2 direction = ParkingDirections[params[3]];
    const glm::ivec2 doorCenter = glm::ivec2(door->mObjectLine->mPosition) * PIXELS_PER_MAP_UNIT + (PIXELS_PER_MAP_UNIT / 2);
    const glm::ivec2 distance = Convert::MetersToPixels(car->mTransform.GetPosition2()) - doorCenter;
    const int depth = distance.x * direction.x + distance.y * direction.y;
    const int sideDistance = std::abs(distance.x * direction.y) + std::abs(distance.y * direction.x);

    // long car goes deeper
    const bool isLongCar = Convert::MetersToPixels(car->mCarInfo->mDimensions.z) > PIXELS_PER_MAP_UNIT;
    const int parkingDepth = isLongCar ? (PIXELS_PER_MAP_UNIT / 2) : 0;
    if ((depth < parkingDepth) || (depth > PIXELS_PER_MAP_UNIT * 5 / 2) || (sideDistance > PIXELS_PER_MAP_UNIT / 2))
        return eMissionCommandResult_Wait;

    pedestrian->PutOnFoot();
    pedestrian->SetPosition2(Convert::PixelsToMeters(doorCenter - direction * (PIXELS_PER_MAP_UNIT / 2 + ParkingExitDistance)));
    pedestrian->SetOrientation(glm::vec2(-direction));
    player->ReleaseCamera();
    car->MarkForDeletion();
    door->SetOpen(false);
    process.mParkingCarID = GAMEOBJECT_ID_NULL;
    return eMissionCommandResult_Next;
}

void MissionScript::StartHunt(Vehicle* car, Pedestrian* target, int huntType)
{
    const AiCharacterController* controller = AiManager::GetAiController(car->GetCarDriver());
    if (controller && controller->HasDriveOrder()) // only HUNTOFF ends the order
        return;

    switch (huntType)
    {
        case 4:
        case 10:
            // car does not hunt, it drives to corner of map
            mMissionObjects.SendCar(car, glm::ivec3(0, 0, MAP_LAYERS_COUNT), HiredCarSpeed);
        break;

        default:
            car->mExplodesAtTarget = (huntType == 3);
            mMissionObjects.HuntPedestrian(car, target);
        break;
    }
}

eMissionCommandResult MissionScript::WaitForModelCars(MissionProcess& process)
{
    static const int TargetWaitTicks = 100;

    const int* params = process.mCommandLine->mParams;
    HumanPlayer* player = process.mPlayer;
    if (player->mCharacter->IsDead())
    {
        EndProcess(process);
        return eMissionCommandResult_Wait;
    }

    if (process.mIsNewCommand)
    {
        process.mWaitTicks = TargetWaitTicks;
    }

    const MissionObjectLine* targetLine = mMissionFile.GetObjectLine(params[3]);
    if (targetLine && mMissionObjects.IsDestroyed(*targetLine))
        return (--process.mWaitTicks > 0) ? eMissionCommandResult_Wait : eMissionCommandResult_Next;

    const bool hasModelCar = player->IsRemoteCarActive() || StartModelCar(player, *mMissionFile.GetCommandLine(params[0]));
    return hasModelCar ? eMissionCommandResult_Wait : eMissionCommandResult_Branch;
}

bool MissionScript::StartModelCar(HumanPlayer* player, MissionCommandLine& startLine)
{
    int& carsCount = startLine.mParams[3];
    if ((carsCount <= 0) || !player->StartRemoteCar())
        return false;

    --carsCount;
    mMissionFile.GetObjectLine(startLine.mParams[0])->mObjectID = player->mCharacter->mRemoteCar->mObjectID;
    return true;
}

void MissionScript::CreatePowerup(const MissionObjectLine& objectLine)
{
    ePowerupType powerupType;
    if (!cxx::parse_enum_int(objectLine.mParams[0], powerupType))
        return;

    glm::vec3 position = objectLine.GetPosition();
    position.y = gGameMap.GetHeightAtPosition(position);
    if (powerupType == ePowerupType_InfoSign)
    {
        gGameObjectsManager.CreatePowerup(position, powerupType, objectLine.mParams[1]);
        return;
    }
    gGameObjectsManager.CreateCrate(position, powerupType, objectLine.mParams[1]);
}

GameObject* MissionScript::FindPowerup(const MissionObjectLine& objectLine) const
{
    for (GameObject* currObject: gGameObjectsManager.mAllObjects)
    {
        if (!(currObject->IsCrateClass() || currObject->IsPowerupClass()) || currObject->IsMarkedForDeletion())
            continue;

        const glm::vec3& position = currObject->mTransform.mPosition;
        const glm::ivec2 block = Convert::MetersToMapUnits(glm::vec2(position.x, position.z));
        if ((block.x == objectLine.mPosition.x) && (block.y == objectLine.mPosition.y))
            return currObject;
    }
    return nullptr;
}
