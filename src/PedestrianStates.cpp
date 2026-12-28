#include "stdafx.h"
#include "PedestrianStates.h"
#include "Pedestrian.h"
#include "PhysicsBody.h"
#include "Vehicle.h"
#include "CarnageGame.h"
#include "PhysicsManager.h"
#include "TimeManager.h"
#include "AudioManager.h"
#include "GameObjectHelpers.h"
#include "Decoration.h"
#include "Trains.h"

// pixels from middle of train carriage
static const int TrainRunDistance = 56;
static const int TrainEnterDistance = 16;
static const int TrainExitDistance = 60;
static const int TrainDoorHalfWidth = 4;

// frames of run animation where step ends
static const int RunStepFrame1 = 3;
static const int RunStepFrame2 = 7;
static const int ShotSlideSpeed = 3; // pixels per tick
static const int OpenDoorFrame = 4;

// one step for each frame of car enter and exit animations
static const CarDoorStep EnterCarSteps[] =
{
    { 0, -4, 0 }, { -2, -2, 1 }, { -4, -2, 2 }, { -4, -2, 3 }, { -4, -2, 4 },
    { -4, -2, 4 }, { 0, -4, 3 }, { 0, -8, 2 }, { 0, -12, 1 },
};

static const CarDoorStep HijackCarSteps[] =
{
    { 0, -4, 0 }, { -2, -2, 1 }, { -4, -2, 2 }, { -4, -2, 3 }, { -4, -2, 4 }, { -4, -2, 4 }, { -4, -2, 4 }, { -4, -2, 4 },
    { -4, -2, 4 }, { 0, -4, 3 }, { 0, -8, 2 }, { 0, -12, 1 },
};

// place of ped that is pulled out of vehicle, from car door or bike seat
struct PulledOutStep
{
    int mForward; // pixels
    int mSide; // pixels, positive is away from car
    float mTurnAngle; // degrees, from car direction
};

static const PulledOutStep PulledOutOfCarSteps[] =
{
    { -2, -6, -90.0f }, { -2, -6, -90.0f }, { -2, 0, -90.0f }, { -4, 4, 0.0f }, { -6, 4, 0.0f }, { -8, 4, 0.0f },
};

static const PulledOutStep PulledOffBikeSteps[] =
{
    { 0, 0, 0.0f }, { 0, 6, -90.0f }, { 0, 12, 90.0f }, { 0, 14, 90.0f }, { 0, 16, 90.0f }, { 0, 18, 90.0f },
};

static const CarDoorStep ExitCarSteps[] =
{
    { 0, -8, 0 }, { -1, -4, 1 }, { -1, -4, 2 }, { -1, -4, 3 }, { -1, -3, 4 },
    { -1, 2, 4 }, { -4, 0, 3 }, { -4, 0, 2 }, { -4, 0, 1 },
};

static const CarDoorStep ExitCarEndStep = { -4, 2, 0 };
static const int EnterCarTurnFrame = 3; // ped turns to car from this frame
static const int HijackPullOutFrame = 7; // old driver falls out of car at this frame
static const int BikeClimbFrames = 3; // last frames of bike enter animation, ped is on bike
static const int BikeFallOverFrames = 2; // first frames of pulled out rider, it is above bike
static const int BikeExitFallSpeed = 3; // pixels per tick
static const int BikeExitMaxSpeed = 6; // pixels per tick, rider gets half of higher speed
static const int BikeExitDistance = 2; // pixels, from door, not for player

static const cxx::angle_t CarDoorTurnAngle = cxx::angle_t::from_degrees(-45.0f);

PedestrianStatesManager::PedestrianStatesManager(Pedestrian* pedestrian)
    : mPedestrian(pedestrian)
{
    debug_assert(mPedestrian);
    InitFuncsTable();
}

void PedestrianStatesManager::ChangeState(ePedestrianState nextState, const PedestrianStateEvent& evData)
{
    if (nextState == mCurrentStateID)
        return;

    mPrevStateID = mCurrentStateID;
    mPedestrian->mCurrentStateTime = 0;
    debug_assert(nextState > ePedestrianState_Unspecified && nextState < ePedestrianState_COUNT);
    // process exit current state
    (this->*mFuncsTable[mCurrentStateID].pfStateExit)();
    mCurrentStateID = nextState;
    // process enter next state
    (this->*mFuncsTable[mCurrentStateID].pfStateEnter)(evData);
}

bool PedestrianStatesManager::ProcessEvent(const PedestrianStateEvent& evData)
{
    return (this->*mFuncsTable[mCurrentStateID].pfStateEvent)(evData);
}

void PedestrianStatesManager::ProcessFrame()
{
    (this->*mFuncsTable[mCurrentStateID].pfStateFrame)();
}

void PedestrianStatesManager::ProcessSimulationFrame()
{
    (this->*mFuncsTable[mCurrentStateID].pfStateSimulationFrame)();
}

void PedestrianStatesManager::InitFuncsTable()
{
    mFuncsTable[ePedestrianState_Unspecified] = {&PedestrianStatesManager::StateDummy_ProcessEnter,
        &PedestrianStatesManager::StateDummy_ProcessExit,
        &PedestrianStatesManager::StateDummy_ProcessFrame,
        &PedestrianStatesManager::StateDummy_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};

    mFuncsTable[ePedestrianState_StandingStill] = {&PedestrianStatesManager::StateIdle_ProcessEnter,
        &PedestrianStatesManager::StateDummy_ProcessExit,
        &PedestrianStatesManager::StateIdle_ProcessFrame,
        &PedestrianStatesManager::StateIdle_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};

    mFuncsTable[ePedestrianState_Walks] = {&PedestrianStatesManager::StateIdle_ProcessEnter,
        &PedestrianStatesManager::StateDummy_ProcessExit,
        &PedestrianStatesManager::StateIdle_ProcessFrame,
        &PedestrianStatesManager::StateIdle_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};

    mFuncsTable[ePedestrianState_Runs] = {&PedestrianStatesManager::StateIdle_ProcessEnter,
        &PedestrianStatesManager::StateDummy_ProcessExit,
        &PedestrianStatesManager::StateIdle_ProcessFrame,
        &PedestrianStatesManager::StateIdle_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};

    mFuncsTable[ePedestrianState_Falling] = {&PedestrianStatesManager::StateFalling_ProcessEnter,
        &PedestrianStatesManager::StateFalling_ProcessExit,
        &PedestrianStatesManager::StateDummy_ProcessFrame,
        &PedestrianStatesManager::StateFalling_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};

    mFuncsTable[ePedestrianState_EnteringCar] = {&PedestrianStatesManager::StateEnterCar_ProcessEnter,
        &PedestrianStatesManager::StateEnterCar_ProcessExit,
        &PedestrianStatesManager::StateEnterCar_ProcessFrame,
        &PedestrianStatesManager::StateDummy_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};

    mFuncsTable[ePedestrianState_ExitingCar] =  {&PedestrianStatesManager::StateExitCar_ProcessEnter,
        &PedestrianStatesManager::StateExitCar_ProcessExit,
        &PedestrianStatesManager::StateExitCar_ProcessFrame,
        &PedestrianStatesManager::StateDummy_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};

    mFuncsTable[ePedestrianState_DrivingCar] = {&PedestrianStatesManager::StateDriveCar_ProcessEnter,
        &PedestrianStatesManager::StateDriveCar_ProcessExit,
        &PedestrianStatesManager::StateDummy_ProcessFrame,
        &PedestrianStatesManager::StateDriveCar_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};

    mFuncsTable[ePedestrianState_SlideOnCar] = {&PedestrianStatesManager::StateSlideCar_ProcessEnter,
        &PedestrianStatesManager::StateDummy_ProcessExit,
        &PedestrianStatesManager::StateSlideCar_ProcessFrame,
        &PedestrianStatesManager::StateSlideCar_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};

    mFuncsTable[ePedestrianState_SlideUnderCar] = {&PedestrianStatesManager::StateSlideUnderCar_ProcessEnter,
        &PedestrianStatesManager::StateDummy_ProcessExit,
        &PedestrianStatesManager::StateSlideUnderCar_ProcessFrame,
        &PedestrianStatesManager::StateSlideCar_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};

    mFuncsTable[ePedestrianState_Dead] = {&PedestrianStatesManager::StateDead_ProcessEnter,
        &PedestrianStatesManager::StateDummy_ProcessExit,
        &PedestrianStatesManager::StateDummy_ProcessFrame,
        &PedestrianStatesManager::StateDummy_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};

    mFuncsTable[ePedestrianState_Arrested] = {&PedestrianStatesManager::StateArrested_ProcessEnter,
        &PedestrianStatesManager::StateDummy_ProcessExit,
        &PedestrianStatesManager::StateArrested_ProcessFrame,
        &PedestrianStatesManager::StateDummy_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};

    mFuncsTable[ePedestrianState_Stunned] = {&PedestrianStatesManager::StateStunned_ProcessEnter,
        &PedestrianStatesManager::StateDummy_ProcessExit,
        &PedestrianStatesManager::StateStunned_ProcessFrame,
        &PedestrianStatesManager::StateStunned_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};

    mFuncsTable[ePedestrianState_PunchesBack] = {&PedestrianStatesManager::StatePunchBack_ProcessEnter,
        &PedestrianStatesManager::StateDummy_ProcessExit,
        &PedestrianStatesManager::StatePunchBack_ProcessFrame,
        &PedestrianStatesManager::StatePunchBack_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};

    mFuncsTable[ePedestrianState_Drowning] = {&PedestrianStatesManager::StateDrowning_ProcessEnter,
        &PedestrianStatesManager::StateDummy_ProcessExit,
        &PedestrianStatesManager::StateDrowning_ProcessFrame,
        &PedestrianStatesManager::StateDummy_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};

    mFuncsTable[ePedestrianState_Electrocuted] = {&PedestrianStatesManager::StateElectrocuted_ProcessEnter,
        &PedestrianStatesManager::StateDummy_ProcessExit,
        &PedestrianStatesManager::StateElectrocuted_ProcessFrame,
        &PedestrianStatesManager::StateDummy_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};

    mFuncsTable[ePedestrianState_Shot] = {&PedestrianStatesManager::StateShot_ProcessEnter,
        &PedestrianStatesManager::StateDummy_ProcessExit,
        &PedestrianStatesManager::StateShot_ProcessFrame,
        &PedestrianStatesManager::StateDummy_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};

    mFuncsTable[ePedestrianState_EnteringTrain] = {&PedestrianStatesManager::StateTrain_ProcessEnter,
        &PedestrianStatesManager::StateTrain_ProcessExit,
        &PedestrianStatesManager::StateEnterTrain_ProcessFrame,
        &PedestrianStatesManager::StateDummy_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};

    mFuncsTable[ePedestrianState_ExitingTrain] = {&PedestrianStatesManager::StateTrain_ProcessEnter,
        &PedestrianStatesManager::StateTrain_ProcessExit,
        &PedestrianStatesManager::StateExitTrain_ProcessFrame,
        &PedestrianStatesManager::StateDummy_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};

    mFuncsTable[ePedestrianState_RidingTrain] = {&PedestrianStatesManager::StateRideTrain_ProcessEnter,
        &PedestrianStatesManager::StateRideTrain_ProcessExit,
        &PedestrianStatesManager::StateDummy_ProcessFrame,
        &PedestrianStatesManager::StateDummy_ProcessEvent,
        &PedestrianStatesManager::StateDummy_ProcessSimulationFrame};
}

//////////////////////////////////////////////////////////////////////////

ePedestrianState PedestrianStatesManager::GetNextIdleState()
{
    const PedestrianCtlState& ctlState = mPedestrian->GetCtlState();
    if (ctlState.mRun)
        return mPedestrian->CanRun() ? ePedestrianState_Runs : ePedestrianState_Walks;

    if (ctlState.mWalkBackward || ctlState.mWalkForward)
        return ePedestrianState_Walks;

    return ePedestrianState_StandingStill;
}

bool PedestrianStatesManager::CanChangeStep(ePedestrianState nextState) const
{
    const SpriteAnimation& animState = mPedestrian->mCurrentAnimState;
    if ((mPedestrian->mCurrentAnimID == ePedestrianAnim_Walk) && (nextState == ePedestrianState_Runs))
        return animState.mIsNewFrame;

    if (IsRunAnimation(mPedestrian->mCurrentAnimID) && (nextState == ePedestrianState_Walks))
        return animState.mIsNewFrame && ((animState.mFrameCursor == RunStepFrame1) || (animState.mFrameCursor == RunStepFrame2));

    return true;
}

bool PedestrianStatesManager::IsRunAnimation(ePedestrianAnimID animID) const
{
    return (animID == ePedestrianAnim_Run) || (animID == ePedestrianAnim_PunchingWhileRunning);
}

bool PedestrianStatesManager::IsShooting() const
{
    // cannot walk and use fists simultaneously, but runner that is slow after bump can
    if ((mCurrentStateID == ePedestrianState_Walks) && (mPedestrian->mCurrentWeapon == eWeapon_Fists) && !mPedestrian->GetCtlState().mRun)
        return false;

    return mPedestrian->GetCtlState().mShoot && !mPedestrian->GetWeapon().IsOutOfAmmunition();
}

ePedestrianAnimID PedestrianStatesManager::DetectIdleAnimation(bool isShooting) const
{
    if (mCurrentStateID == ePedestrianState_StandingStill)
    {
        if (isShooting)
        {
            switch (mPedestrian->mCurrentWeapon)
            {
                case eWeapon_Fists: return ePedestrianAnim_PunchingWhileStanding;
                case eWeapon_Pistol: return ePedestrianAnim_ShootPistolWhileStanding;
                case eWeapon_Machinegun: return ePedestrianAnim_ShootMachinegunWhileStanding;
                case eWeapon_Flamethrower: return ePedestrianAnim_ShootFlamethrowerWhileStanding;
                case eWeapon_RocketLauncher: return ePedestrianAnim_ShootRPGWhileStanding;
                default: break;
            }
        }
        return ePedestrianAnim_StandingStill;
    }

    if (mCurrentStateID == ePedestrianState_Walks)
    {
        if (isShooting)
        {
            switch (mPedestrian->mCurrentWeapon)
            {
                case eWeapon_Fists: return ePedestrianAnim_Walk;
                case eWeapon_Pistol: return ePedestrianAnim_ShootPistolWhileWalking;
                case eWeapon_Machinegun: return ePedestrianAnim_ShootMachinegunWhileWalking;
                case eWeapon_Flamethrower: return ePedestrianAnim_ShootFlamethrowerWhileWalking;
                case eWeapon_RocketLauncher: return ePedestrianAnim_ShootRPGWhileWalking;
                default: break;
            }
        }
        return ePedestrianAnim_Walk;
    }

    if (mCurrentStateID == ePedestrianState_Runs)
    {
        if (isShooting)
        {
            switch (mPedestrian->mCurrentWeapon)
            {
                case eWeapon_Fists: return ePedestrianAnim_PunchingWhileRunning;
                case eWeapon_Pistol: return ePedestrianAnim_ShootPistolWhileRunning;
                case eWeapon_Machinegun: return ePedestrianAnim_ShootMachinegunWhileRunning;
                case eWeapon_Flamethrower: return ePedestrianAnim_ShootFlamethrowerWhileRunning;
                case eWeapon_RocketLauncher: return ePedestrianAnim_ShootRPGWhileRunning;
                default: break;
            }
        }
        return ePedestrianAnim_Run;
    }

    debug_assert(false);
    return ePedestrianAnim_StandingStill;
}

Vehicle* PedestrianStatesManager::GetCarInBox(int boxOffset, int boxHalfSize) const
{
    const glm::vec2 boxCenter = mPedestrian->mTransform.GetPosition2() +
        mPedestrian->mPhysicsBody->GetSignVector() * Convert::PixelsToMeters(boxOffset);
    const glm::vec2 boxExtents (Convert::PixelsToMeters(boxHalfSize), Convert::PixelsToMeters(boxHalfSize));
    return mPedestrian->GetCarInBox(boxCenter, boxExtents);
}

void PedestrianStatesManager::SetInCarPositionToDoor()
{
    int doorIndex = mPedestrian->mCurrentCar->GetDoorIndexForSeat(mPedestrian->mCurrentSeat);
    glm::vec2 pos2 {0.0f};
    mPedestrian->mCurrentCar->GetDoorPosLocal(doorIndex, pos2);
    mPedestrian->SetPosition2(pos2);
}

void PedestrianStatesManager::SetCarDoorStep(const CarDoorStep& step)
{
    Vehicle* currentCar = mPedestrian->mCurrentCar;
    mPedestrian->SetPosition2(GetPositionFromDoor(currentCar, step.mForward, step.mSide));
    currentCar->SetDoorFrame(currentCar->GetDoorIndexForSeat(mPedestrian->mCurrentSeat), step.mDoorFrame);
}

glm::vec2 PedestrianStatesManager::GetPositionFromDoor(const Vehicle* car, int forwardPixels, int sidePixels) const
{
    glm::vec2 doorPosition;
    car->GetDoorPosLocal(car->GetDoorIndexForSeat(mPedestrian->mCurrentSeat), doorPosition);
    return doorPosition + Convert::PixelsToMeters(glm::ivec2(forwardPixels, -sidePixels));
}

bool PedestrianStatesManager::IsOnBike() const
{
    return mPedestrian->mCurrentCar->mCarInfo->mClassID == eVehicleClass_Motorcycle;
}

bool PedestrianStatesManager::IsBesideBike() const
{
    if (!mPedestrian->IsEnteringOrExitingCar() || !IsOnBike())
        return false;

    const SpriteAnimation& animState = mPedestrian->mCurrentAnimState;
    return (mCurrentStateID == ePedestrianState_ExitingCar) || (animState.mFrameCursor < animState.mAnimDesc.GetFramesCount() - BikeClimbFrames);
}

bool PedestrianStatesManager::IsPulledOverBike() const
{
    return (mPedestrian->mCurrentAnimID == ePedestrianAnim_PulledOffBike) && (mPedestrian->mCurrentAnimState.mFrameCursor < BikeFallOverFrames);
}

void PedestrianStatesManager::SetInCarPositionToSeat()
{
    glm::vec2 pos2 {0.0f};
    mPedestrian->mCurrentCar->GetSeatPosLocal(mPedestrian->mCurrentSeat, pos2);
    mPedestrian->SetPosition2(pos2);
}

bool PedestrianStatesManager::TryProcessFall(const PedestrianStateEvent& stateEvent)
{
    if (stateEvent.mID == ePedestrianStateEvent_FallFromHeightStart)
    {
        ChangeState(ePedestrianState_Falling, stateEvent);
        return true;
    }

    if (stateEvent.mID == ePedestrianStateEvent_WaterContact)
    {
        ChangeState(ePedestrianState_Drowning, stateEvent);
        return true;
    }

    return false;
}

bool PedestrianStatesManager::TryProcessDamage(const DamageInfo& damageInfo)
{
    PedestrianStateEvent eventData(ePedestrianStateEvent_ReceiveDamage);
    eventData.mDamageInfo = damageInfo;

    // handle punch
    if (damageInfo.mDamageCause == eDamageCause_Punch)
    {
        ChangeState(ePedestrianState_Stunned, eventData);
        return true;
    }

    // handle water jet
    if (damageInfo.mDamageCause == eDamageCause_WaterJet)
    {
        mPedestrian->SetBurnEffectActive(false);
        ChangeState(ePedestrianState_Stunned, eventData);
        return true;
    }

    // invincible player still slides over slow cars
    if (mPedestrian->IsInvincible() && (damageInfo.mDamageCause != eDamageCause_CarHit))
        return true;

    // handle fall from height
    if (damageInfo.mDamageCause == eDamageCause_Gravity)
    {
        if (damageInfo.mFallHeight > gGameParams.mPedestrianFallDeathHeight)
        {
            mPedestrian->DieFromDamage(damageInfo);
            return true;
        }
        return false;
    }

    // handle high voltage
    if (damageInfo.mDamageCause == eDamageCause_Electricity)
    {
        ChangeState(ePedestrianState_Electrocuted, eventData);
        return true;
    }

    // handle fireball
    if (damageInfo.mDamageCause == eDamageCause_Flame)
    {
        if (mPedestrian->IsBurn()) // already burning
            return false;
        mPedestrian->SetBurnEffectActive(true);
        if (damageInfo.mSourceObject) // no scream when ped walks into fire
        {
            mPedestrian->StartGameObjectSound(ePedSfxChannelIndex_Voice, eSfxSampleType_Level, SfxLevel_DieScream1, SfxFlags_RandomPitch);
        }

        // fire counts as kill at once, death from it gives no more points
        const Pedestrian* attacker = damageInfo.GetDamageCauser();
        const bool isExplosion = (ToExplosion(damageInfo.mSourceObject) != nullptr);
        const ePedestrianDeathReason deathReason = isExplosion ? ePedestrianDeathReason_BlownUp : ePedestrianDeathReason_Fried;
        if (HumanPlayer* player = gCarnageGame.GetKillScorePlayer(mPedestrian, attacker, deathReason))
        {
            player->OnKillPedestrian(mPedestrian, attacker, deathReason);
        }
        return true;
    }

    // handle water contact and boom
    if ((damageInfo.mDamageCause == eDamageCause_Water) ||
        (damageInfo.mDamageCause == eDamageCause_Explosion))
    {
        mPedestrian->DieFromDamage(damageInfo);
        return true;
    }

    // handle bullet
    if (damageInfo.mDamageCause == eDamageCause_Bullet)
    {
        if (mPedestrian->mArmorHitPoints > 0)
        {
            mPedestrian->DecArmor();
            return true;
        }
        ChangeState(ePedestrianState_Shot, eventData);
        return true;
    }

    // handle car hit
    if (damageInfo.mDamageCause == eDamageCause_CarHit)
    {
        if (!mPedestrian->IsOnTheGround() || mPedestrian->IsDead())
            return false;

        Vehicle* carObject = ToVehicle(damageInfo.mSourceObject);
        debug_assert(carObject);

        const eVehicleClass carClass = carObject->mCarInfo->mClassID;
        const bool isBusOrJuggernaut = (carClass == eVehicleClass_Bus) ||
            (carClass == eVehicleClass_FrontOfJuggernaut) ||
            (carClass == eVehicleClass_BackOfJuggernaut);
        const bool isTank = (carClass == eVehicleClass_Tank);

        // player car speed has no sign, other car speed is negative in reverse
        const int carSpeed = carObject->IsDrivenByPlayer() ? carObject->GetSpeedPixels() : (int) Convert::MetersPerSecondToPixelsPerTick(carObject->GetCurrentSpeed());
        const float carHeight = carObject->mCarInfo->mDimensions.y;
        bool isRunOver = false;
        bool isSlideUnder = false;
        if (mPedestrian->IsHumanPlayerCharacter())
        {
            isRunOver = (carSpeed > 4);
            isSlideUnder = isBusOrJuggernaut || isTank || (carHeight >= gGameParams.mCarHeightSlideUnderThreshold);
        }
        else
        {
            isRunOver = (carSpeed > 4) || isTank;
            isSlideUnder = isBusOrJuggernaut || (carHeight >= gGameParams.mCarHeightSlideUnderThreshold);
        }

        if (isRunOver)
        {
            // motorcycle does not kill pedestrian
            if ((carClass == eVehicleClass_Motorcycle) || mPedestrian->IsInvincible())
                return true;

            mPedestrian->StartGameObjectSound(ePedSfxChannelIndex_Voice, eSfxSampleType_Level, SfxLevel_Squashed, SfxFlags_RandomPitch);
            mPedestrian->DieFromDamage(damageInfo);
        }
        else if (isSlideUnder)
        {
            ChangeState(ePedestrianState_SlideUnderCar, eventData);
        }
        else
        {
            ChangeState(ePedestrianState_SlideOnCar, eventData);
        }

        return true;
    }

    return false;
}

//////////////////////////////////////////////////////////////////////////

void PedestrianStatesManager::StateDead_ProcessEnter(const PedestrianStateEvent& stateEvent)
{
    debug_assert(stateEvent.mID == ePedestrianStateEvent_Die);

    mPedestrian->SetDead(stateEvent.mDeathReason);
    mPedestrian->mPhysicsBody->ClearForces();

    ePedestrianAnimID animID = ePedestrianAnim_LiesOnFloor;
    if (mPedestrian->mDeathReason == ePedestrianDeathReason_Electrocuted)
    {
        animID = ePedestrianAnim_LiesOnFloorBones;
    }
    if (mPedestrian->mCurrentAnimID == ePedestrianAnim_ShotFromBehind)
    {
        animID = ePedestrianAnim_LiesOnFace;
    }
    mPedestrian->SetAnimation(animID, eSpriteAnimLoop_FromStart);

    const bool isInCar = (mPrevStateID == ePedestrianState_DrivingCar);
    if (isInCar && mPedestrian->mCurrentCar->HasHardTop())
    {
        mPedestrian->mObjectFlags = (mPedestrian->mObjectFlags | GameObjectFlags_Invisible);
    }

    const bool hasScream = (stateEvent.mDeathReason == ePedestrianDeathReason_Fried) ||
        (stateEvent.mDeathReason == ePedestrianDeathReason_BlownUp) ||
        (stateEvent.mDeathReason == ePedestrianDeathReason_FallFromHeight);
    if (hasScream && !isInCar)
    {
        mPedestrian->StartGameObjectSound(ePedSfxChannelIndex_Voice, eSfxSampleType_Level, SfxLevel_DieScream2, SfxFlags_RandomPitch);
    }

    // create effects
    bool createBlood = (stateEvent.mDeathReason != ePedestrianDeathReason_Drowned) &&
        (stateEvent.mDeathReason != ePedestrianDeathReason_Electrocuted) &&
        (stateEvent.mDeathReason != ePedestrianDeathReason_null) && !isInCar && !mPedestrian->IsInWater();

    if (createBlood)
    {
        gGameObjectsManager.CreateBlood(GameObjectType_FirstBlood, mPedestrian->mTransform.mPosition, mPedestrian);
    }

    Pedestrian* attacker = stateEvent.mDamageInfo.GetDamageCauser();
    mPedestrian->mKillerID = attacker ? attacker->mObjectID : GAMEOBJECT_ID_NULL;
    if (HumanPlayer* player = mPedestrian->GetHumanPlayer())
    {
        player->OnDie();
    }
    if (HumanPlayer* player = gCarnageGame.GetKillScorePlayer(mPedestrian, attacker, mPedestrian->mDeathReason))
    {
        player->OnKillPedestrian(mPedestrian, attacker, mPedestrian->mDeathReason);
    }
}

//////////////////////////////////////////////////////////////////////////

void PedestrianStatesManager::StateDriveCar_ProcessEnter(const PedestrianStateEvent& stateEvent)
{
    bool isBike = (mPedestrian->mCurrentCar->mCarInfo->mClassID == eVehicleClass_Motorcycle);
    mPedestrian->SetAnimation(isBike ? ePedestrianAnim_SittingOnBike : ePedestrianAnim_SittingInCar, eSpriteAnimLoop_None);
    if (isBike)
    {
        mPedestrian->mCurrentCar->PickUpBike();
    }

    // dont draw pedestrian if it in car with hard top
    if (mPedestrian->mCurrentCar->HasHardTop())
    {
        GameObjectFlags flags = mPedestrian->mObjectFlags | GameObjectFlags_Invisible;
        mPedestrian->mObjectFlags = flags;
    }
    SetInCarPositionToSeat();

    if (HumanPlayer* player = mPedestrian->GetHumanPlayer())
    {
        player->mHUD.ShowCarNameMessage(mPedestrian->mCurrentCar->mCarInfo->mModelID);
    }
}

void PedestrianStatesManager::StateDriveCar_ProcessExit()
{
    // show ped
    if (mPedestrian->mCurrentCar->HasHardTop())
    {
        GameObjectFlags flags = mPedestrian->mObjectFlags ^ GameObjectFlags_Invisible;
        mPedestrian->mObjectFlags = flags;
    }
}

bool PedestrianStatesManager::StateDriveCar_ProcessEvent(const PedestrianStateEvent& stateEvent)
{
    if ((stateEvent.mID == ePedestrianStateEvent_PullOutFromCar) || (stateEvent.mID == ePedestrianStateEvent_FallOffBike))
    {
        ChangeState(ePedestrianState_Stunned, stateEvent);
        return true;
    }
    return false;
}

//////////////////////////////////////////////////////////////////////////

void PedestrianStatesManager::StateExitCar_ProcessFrame()
{
    if (!IsOnBike())
    {
        SetCarDoorStep(ExitCarSteps[mPedestrian->mCurrentAnimState.mFrameCursor]);
    }
    else if (!mPedestrian->IsHumanPlayerCharacter())
    {
        // ped makes one small step at each frame
        const int distance = BikeExitDistance + mPedestrian->mCurrentAnimState.mFrameCursor;
        mPedestrian->SetPosition2(GetPositionFromDoor(mPedestrian->mCurrentCar, 0, distance));
    }

    if (!mPedestrian->mCurrentAnimState.IsActive())
    {
        if (IsOnBike() && (mBikeExitSpeed >= BikeExitFallSpeed))
        {
            PedestrianStateEvent evData { ePedestrianStateEvent_FallAtBikeExit };
            ChangeState(ePedestrianState_Stunned, evData);
            return;
        }
        PedestrianStateEvent evData { ePedestrianStateEvent_None };
        ChangeState(ePedestrianState_StandingStill, evData);
        return;
    }
}

void PedestrianStatesManager::StateExitCar_ProcessEnter(const PedestrianStateEvent& stateEvent)
{
    if (mPedestrian->mCurrentSeat == eCarSeat_Driver)
    {
        mPedestrian->mCurrentCar->StopAlarm();
    }

    if (IsOnBike())
    {
        mBikeExitSpeed = 0;
        if (!mPedestrian->IsHumanPlayerCharacter())
        {
            mBikeExitSpeed = (int) Convert::MetersPerSecondToPixelsPerTick(mPedestrian->mCurrentCar->GetCurrentSpeed());
            if (mBikeExitSpeed > BikeExitMaxSpeed)
            {
                mBikeExitSpeed /= 2;
            }
        }
        mPedestrian->SetAnimation(ePedestrianAnim_ExitBike, eSpriteAnimLoop_None);
        mPedestrian->mCurrentCar->ParkBike();
        mPedestrian->SetOrientation(cxx::angle_t::from_degrees(-90.0f)); // ped faces away from bike
        SetInCarPositionToDoor();
        return;
    }

    mPedestrian->SetAnimation(ePedestrianAnim_ExitCar, eSpriteAnimLoop_None);
    SetCarDoorStep(ExitCarSteps[0]);
}

void PedestrianStatesManager::StateExitCar_ProcessExit()
{
    if (mPedestrian->mCurrentCar == nullptr)
        return;

    if (!IsOnBike())
    {
        SetCarDoorStep(ExitCarEndStep);
        mPedestrian->mCurrentCar->StartDoorSound(false);
        mPedestrian->SetOrientation(CarDoorTurnAngle);
    }
    mPedestrian->SetCarExited();
}

//////////////////////////////////////////////////////////////////////////

void PedestrianStatesManager::StateEnterCar_ProcessFrame()
{
    const int frameIndex = mPedestrian->mCurrentAnimState.mFrameCursor;
    if (!IsOnBike())
    {
        const bool isHijack = (mPedestrian->mCurrentAnimID == ePedestrianAnim_HijackCar);
        SetCarDoorStep(isHijack ? HijackCarSteps[frameIndex] : EnterCarSteps[frameIndex]);
        if (frameIndex >= EnterCarTurnFrame)
        {
            mPedestrian->SetOrientation(CarDoorTurnAngle);
        }
        if (isHijack && (frameIndex >= HijackPullOutFrame))
        {
            PullOutPrevPassenger();
        }
    }
    else if (!IsBesideBike())
    {
        mPedestrian->SetPosition2(glm::vec2(0.0f)); // center of bike
    }

    if (!mPedestrian->mCurrentAnimState.IsActive())
    {
        // engine of convertible stops when its driver is pulled out
        const Vehicle* car = mPedestrian->mCurrentCar;
        if ((mPedestrian->mCurrentAnimID == ePedestrianAnim_HijackCar) && !car->HasHardTop())
        {
            gAudioManager.StartPositionalSound(eSfxSampleType_Level, SfxLevel_CarEngineStart, SfxFlags_RandomPitch, car->mTransform.mPosition);
        }

        PedestrianStateEvent evData { ePedestrianStateEvent_None };
        ChangeState(ePedestrianState_DrivingCar, evData);
        return;
    }
}

void PedestrianStatesManager::StateEnterCar_ProcessExit()
{
    if ((mPedestrian->mCurrentCar == nullptr) || IsOnBike())
        return;

    Vehicle* currentCar = mPedestrian->mCurrentCar;
    currentCar->SetDoorFrame(currentCar->GetDoorIndexForSeat(mPedestrian->mCurrentSeat), 0);
    currentCar->StartDoorSound(false);
    mPedestrian->SetOrientation(cxx::angle_t());
}

void PedestrianStatesManager::StateEnterCar_ProcessEnter(const PedestrianStateEvent& stateEvent)
{
    debug_assert(stateEvent.mTargetCar);

    const bool isHijack = (stateEvent.mTargetCar->GetFirstPassenger(stateEvent.mTargetSeat) != nullptr);
    mPedestrian->SetCarEntered(stateEvent.mTargetCar, stateEvent.mTargetSeat);
    if (IsOnBike())
    {
        mPedestrian->SetAnimation(isHijack ? ePedestrianAnim_HijackBike : ePedestrianAnim_EnterBike, eSpriteAnimLoop_None);
        PullOutPrevPassenger();
    }
    else
    {
        mPedestrian->SetAnimation(isHijack ? ePedestrianAnim_HijackCar : ePedestrianAnim_EnterCar, eSpriteAnimLoop_None);
    }
    SetCarDoorStep(EnterCarSteps[0]);
    mPedestrian->mCurrentCar->StartAlarm();

    HumanPlayer* player = mPedestrian->GetHumanPlayer();
    if (isHijack && player)
    {
        player->OnStealCar(mPedestrian->mCurrentCar);
    }
}

void PedestrianStatesManager::PullOutPrevPassenger()
{
    const std::vector<Pedestrian*> passengers = mPedestrian->mCurrentCar->mPassengers;
    for (Pedestrian* currPassenger: passengers)
    {
        if ((currPassenger != mPedestrian) && (currPassenger->mCurrentSeat == mPedestrian->mCurrentSeat))
        {
            PedestrianStateEvent evData { ePedestrianStateEvent_PullOutFromCar };
            currPassenger->mStatesManager.ProcessEvent(evData);
        }
    }
}

//////////////////////////////////////////////////////////////////////////

void PedestrianStatesManager::StateSlideCar_ProcessFrame()
{
    if (mPedestrian->mCurrentAnimID == ePedestrianAnim_JumpOntoCar)
    {
        if (!mPedestrian->mCurrentAnimState.IsActive())
        {
            mPedestrian->SetAnimation(ePedestrianAnim_SlideOnCar, eSpriteAnimLoop_FromStart);
        }
    }
    else if (mPedestrian->mCurrentAnimID == ePedestrianAnim_SlideOnCar)
    {
        if (GetCarInBox(2, 3) == nullptr)
        {
            mPedestrian->SetAnimation(ePedestrianAnim_DropOffCarSliding, eSpriteAnimLoop_None); // end slide
        }
    }
    else if (mPedestrian->mCurrentAnimID == ePedestrianAnim_DropOffCarSliding)
    {
        // check can finish current state
        if (!mPedestrian->mCurrentAnimState.IsActive())
        {
            PedestrianStateEvent evData { ePedestrianStateEvent_None };
            ChangeState(ePedestrianState_StandingStill, evData);
            return;
        }
    }
    else {}
}

void PedestrianStatesManager::StateSlideCar_ProcessEnter(const PedestrianStateEvent& stateEvent)
{
    mPedestrian->mSlideOverCarSortHeight = 0.0f;
    mPedestrian->SetAnimation(ePedestrianAnim_JumpOntoCar, eSpriteAnimLoop_None);

    if (stateEvent.mID == ePedestrianStateEvent_ExitCar)
    {
        if (mPedestrian->mCurrentSeat == eCarSeat_Driver)
        {
            mPedestrian->mCurrentCar->StopAlarm();
        }
        // half way from car center to its front
        mPedestrian->SetPosition2(glm::vec2(mPedestrian->mCurrentCar->mCarInfo->mDimensions.z * 0.25f, 0.0f));
        mPedestrian->SetOrientation(cxx::angle_t());
        mPedestrian->SetCarExited();
    }
}

bool PedestrianStatesManager::StateSlideCar_ProcessEvent(const PedestrianStateEvent& stateEvent)
{
    if (stateEvent.mID == ePedestrianStateEvent_ReceiveDamage)
    {
        if (stateEvent.mDamageInfo.mDamageCause == eDamageCause_CarHit)
            return false;

        return TryProcessDamage(stateEvent.mDamageInfo);
    }

    return TryProcessFall(stateEvent);
}

//////////////////////////////////////////////////////////////////////////

void PedestrianStatesManager::StateSlideUnderCar_ProcessFrame()
{
    // pedestrian moves under car before first test
    if (mPedestrian->mCurrentStateTime < 2.0f / GTA_TICKS_PER_SECOND)
        return;

    if (GetCarInBox(0, 4) == nullptr)
    {
        PedestrianStateEvent evData { ePedestrianStateEvent_None };
        ChangeState(ePedestrianState_StandingStill, evData);
    }
}

void PedestrianStatesManager::StateSlideUnderCar_ProcessEnter(const PedestrianStateEvent& stateEvent)
{
    mPedestrian->mSlideUnderCarMoveSpeed = mPedestrian->GetMoveSpeed();
    mPedestrian->SetAnimation(ePedestrianAnim_SlideUnderTheCar, eSpriteAnimLoop_FromStart);
}

//////////////////////////////////////////////////////////////////////////

void PedestrianStatesManager::StateStunned_ProcessFrame()
{
    SpriteAnimation& animState = mPedestrian->mCurrentAnimState;
    if (mPedestrian->mCurrentAnimID == ePedestrianAnim_FallOffBike)
    {
        // ped slows down at each next frame
        for (; mFallFrame < animState.mFrameCursor; ++mFallFrame)
        {
            mPedestrian->mFallSlideSpeed = std::max(mPedestrian->mFallSlideSpeed - 1, 2);
        }
        if (animState.IsActive())
            return;

        mFallFrame = 0;
        if (GetCarInBox(0, 1))
        {
            mPedestrian->SetAnimation(ePedestrianAnim_FallOffBike, eSpriteAnimLoop_None);
            return;
        }
        mPedestrian->mFallSlideSpeed = 0;
        mPedestrian->SetAnimation(ePedestrianAnim_LiesOnFloor, eSpriteAnimLoop_FromStart);
        mStandUpTime = mPedestrian->mCurrentStateTime + gGameParams.mPedestrianKnockedDownTime;
        return;
    }

    if (IsPulledOut())
    {
        SetPulledOutStep();
        if (animState.IsActive())
            return;

        if (mPedestrian->mCurrentAnimID == ePedestrianAnim_PulledOutOfCar)
        {
            mPedestrian->StartGameObjectSound(ePedSfxChannelIndex_Voice, eSfxSampleType_Level, SfxLevel_CarJacking, SfxFlags_RandomPitch);
        }
        mPedestrian->SetAnimation(ePedestrianAnim_LiesOnFloor, eSpriteAnimLoop_FromStart);
        mStandUpTime = mPedestrian->mCurrentStateTime + gGameParams.mPedestrianKnockedDownTime;
        return;
    }

    if (mPedestrian->mCurrentAnimID == ePedestrianAnim_FallShort)
    {
        UpdateShortFall();
        if (!animState.IsActive())
        {
            mPedestrian->SetAnimation(ePedestrianAnim_LiesOnFloor, eSpriteAnimLoop_FromStart);
            mStandUpTime = mPedestrian->mCurrentStateTime + gGameParams.mPedestrianKnockedDownTime;
        }
        return;
    }

    if (mPedestrian->mCurrentAnimID == ePedestrianAnim_LiesOnFloor)
    {
        if (mPedestrian->mCurrentStateTime >= mStandUpTime)
        {
            mPedestrian->SetOrientation(mPedestrian->mTransform.mOrientation - cxx::angle_t::from_degrees(90.0f));
            PedestrianStateEvent evData { ePedestrianStateEvent_None };
            ChangeState(ePedestrianState_StandingStill, evData);
        }
        return;
    }
}

void PedestrianStatesManager::StateStunned_ProcessEnter(const PedestrianStateEvent& stateEvent)
{
    mPedestrian->mFallSlideSpeed = 0;

    if (stateEvent.mID == ePedestrianStateEvent_FallOffBike)
    {
        // ped starts at bike center and slides ahead
        mPedestrian->SetPosition2(glm::vec2(0.0f));
        mPedestrian->SetOrientation(cxx::angle_t());
        mPedestrian->SetCarExited();
        mPedestrian->mFallSlideSpeed = 8;
        mFallFrame = 0;
        mPedestrian->SetAnimation(ePedestrianAnim_FallOffBike, eSpriteAnimLoop_None);
        return;
    }

    if (stateEvent.mID == ePedestrianStateEvent_FallAtBikeExit)
    {
        mPedestrian->mFallSlideSpeed = mBikeExitSpeed;
        mFallFrame = 0;
        mPedestrian->SetAnimation(ePedestrianAnim_FallOffBike, eSpriteAnimLoop_None);
        return;
    }

    if (stateEvent.mID == ePedestrianStateEvent_PullOutFromCar)
    {
        mPulledOutCar = mPedestrian->mCurrentCar;
        mPedestrian->SetAnimation(IsOnBike() ? ePedestrianAnim_PulledOffBike : ePedestrianAnim_PulledOutOfCar, eSpriteAnimLoop_None);
        mPedestrian->SetCarExited();
        SetPulledOutStep();
        return;
    }
    if (stateEvent.mID == ePedestrianStateEvent_ReceiveDamage)
    {
        if (stateEvent.mDamageInfo.mDamageCause == eDamageCause_Punch)
        {
            mPedestrian->StartGameObjectSound(ePedSfxChannelIndex_Voice, eSfxSampleType_Level, SfxLevel_Punch, SfxFlags_RandomPitch);
        }
    }

    StartShortFall();
}

void PedestrianStatesManager::StartShortFall()
{
    mPedestrian->SetAnimation(ePedestrianAnim_FallShort, eSpriteAnimLoop_None);
    mPedestrian->mFallSlideSpeed = -1;
}

void PedestrianStatesManager::UpdateShortFall()
{
    if (mPedestrian->mCurrentAnimState.IsLastFrame())
    {
        mPedestrian->mFallSlideSpeed = 0;
    }
}

void PedestrianStatesManager::SetPulledOutStep()
{
    if (!mPulledOutCar)
        return;

    const bool isBike = (mPedestrian->mCurrentAnimID == ePedestrianAnim_PulledOffBike);
    const PulledOutStep& step = (isBike ? PulledOffBikeSteps : PulledOutOfCarSteps)[mPedestrian->mCurrentAnimState.mFrameCursor];
    glm::vec2 position = GetPositionFromDoor(mPulledOutCar, step.mForward, step.mSide);
    if (isBike)
    {
        mPulledOutCar->GetSeatPosLocal(mPedestrian->mCurrentSeat, position);
        position += Convert::PixelsToMeters(glm::ivec2(step.mForward, -step.mSide));
    }
    mPedestrian->SetPosition2(mPulledOutCar->mPhysicsBody->GetWorldPoint(position));
    mPedestrian->SetOrientation(mPulledOutCar->mTransform.mOrientation + cxx::angle_t::from_degrees(step.mTurnAngle));
}

bool PedestrianStatesManager::IsPulledOut() const
{
    return (mPedestrian->mCurrentAnimID == ePedestrianAnim_PulledOutOfCar) || (mPedestrian->mCurrentAnimID == ePedestrianAnim_PulledOffBike);
}

bool PedestrianStatesManager::StateStunned_ProcessEvent(const PedestrianStateEvent& stateEvent)
{
    if (stateEvent.mID == ePedestrianStateEvent_ReceiveDamage)
    {
        // cars do not hit ped while it falls off bike or out of car
        const bool isFalling = (mPedestrian->mCurrentAnimID == ePedestrianAnim_FallOffBike) || IsPulledOut();
        if ((stateEvent.mDamageInfo.mDamageCause == eDamageCause_CarHit) && isFalling)
            return false;

        // ped that lies falls again
        if (stateEvent.mDamageInfo.mDamageCause == eDamageCause_Punch)
        {
            if (mPedestrian->mCurrentAnimID != ePedestrianAnim_LiesOnFloor)
                return false;

            StateStunned_ProcessEnter(stateEvent);
            return true;
        }

        return TryProcessDamage(stateEvent.mDamageInfo);
    }

    return TryProcessFall(stateEvent);
}

//////////////////////////////////////////////////////////////////////////

void PedestrianStatesManager::StatePunchBack_ProcessFrame()
{
    if (!mPedestrian->mCurrentAnimState.IsActive())
    {
        PedestrianStateEvent evData { ePedestrianStateEvent_None };
        ChangeState(ePedestrianState_StandingStill, evData);
        return;
    }
    mPedestrian->mWeapons[eWeapon_Fists].Fire(mPedestrian);
}

void PedestrianStatesManager::StatePunchBack_ProcessEnter(const PedestrianStateEvent& stateEvent)
{
    mPedestrian->mWeapons[eWeapon_Fists].ClearShotsCounter();
    mPedestrian->SetAnimation(ePedestrianAnim_PunchingWhileStanding, eSpriteAnimLoop_None);
}

bool PedestrianStatesManager::StatePunchBack_ProcessEvent(const PedestrianStateEvent& stateEvent)
{
    return (stateEvent.mID != ePedestrianStateEvent_WeaponChange) && StateIdle_ProcessEvent(stateEvent);
}

//////////////////////////////////////////////////////////////////////////

void PedestrianStatesManager::StateArrested_ProcessFrame()
{
    if (!mPedestrian->mCurrentAnimState.IsActive())
    {
        mPedestrian->SetAnimation(ePedestrianAnim_LiesOnFloor, eSpriteAnimLoop_FromStart);
    }
}

void PedestrianStatesManager::StateArrested_ProcessEnter(const PedestrianStateEvent& stateEvent)
{
    if (Vehicle* car = mPedestrian->mCurrentCar)
    {
        if (!IsOnBike())
        {
            car->SetDoorFrame(car->GetDoorIndexForSeat(mPedestrian->mCurrentSeat), OpenDoorFrame);
            car->StartDoorSound(true);
        }
        SetInCarPositionToDoor();
        mPedestrian->SetCarExited();
    }
    mPedestrian->mPhysicsBody->ClearForces();
    mPedestrian->SetAnimation(ePedestrianAnim_FallShort, eSpriteAnimLoop_None);
}

//////////////////////////////////////////////////////////////////////////

void PedestrianStatesManager::StateFalling_ProcessEnter(const PedestrianStateEvent& stateEvent)
{
    mPedestrian->SetAnimation(ePedestrianAnim_FallLong, eSpriteAnimLoop_FromStart);
}

void PedestrianStatesManager::StateFalling_ProcessExit()
{
    mPedestrian->mPhysicsBody->SetLinearVelocity({}); // force stop
}

bool PedestrianStatesManager::StateFalling_ProcessEvent(const PedestrianStateEvent& stateEvent)
{
    if (stateEvent.mID == ePedestrianStateEvent_FallFromHeightEnd)
    {
        ChangeState(ePedestrianState_StandingStill, stateEvent);
        return true;
    }

    if (stateEvent.mID == ePedestrianStateEvent_WaterContact)
    {
        ChangeState(ePedestrianState_Drowning, stateEvent);
        return true;
    }

    return false;
}

//////////////////////////////////////////////////////////////////////////

void PedestrianStatesManager::StateIdle_ProcessFrame()
{
    const PedestrianCtlState& ctlState = mPedestrian->GetCtlState();

    const bool isShooting = IsShooting();

    // do special sounds :)
    if (ctlState.mSpecial)
    {
        if (!mPedestrian->CheckGameObjectSoundPlaying(ePedSfxChannelIndex_Voice))
        {
            const SfxSampleIndex specialSound = gCarnageGame.mGameRand.random_chance(50) ?
                SfxLevel_SpecialSound1 :
                SfxLevel_SpecialSound2;
            mPedestrian->StartGameObjectSound(ePedSfxChannelIndex_Voice, eSfxSampleType_Level, specialSound, SfxFlags_RandomPitch);
        }
    }

    // update animation
    ePedestrianAnimID animID = DetectIdleAnimation(isShooting);
    if (animID != mPedestrian->mCurrentAnimID)
    {
        // force shoot animation
        if (isShooting)
        {
            mPedestrian->SetAnimation(animID, eSpriteAnimLoop_FromStart);
        }
        else if (mPedestrian->mCurrentAnimState.IsLastFrame())
        {
            mPedestrian->SetAnimation(animID, eSpriteAnimLoop_FromStart);
        }
    }

    // punch continues to end of its animation
    if (isShooting || (mPedestrian->mCurrentAnimID == ePedestrianAnim_PunchingWhileStanding))
    {
        mPedestrian->GetWeapon().Fire(mPedestrian);
        if (!mPedestrian->IsIdle()) // other ped punches back
            return;
    }

    // slide over or under car
    if (ctlState.mJump && (Convert::MetersPerSecondToPixelsPerTick(mPedestrian->GetMoveSpeed()) > 2.0f))
    {
        if (Vehicle* carObject = GetCarInBox(6, 4))
        {
            const bool canJumpOver = carObject->mCarInfo->mDimensions.y < gGameParams.mCarHeightSlideUnderThreshold;
            PedestrianStateEvent evData { ePedestrianStateEvent_None };
            ChangeState(canJumpOver ? ePedestrianState_SlideOnCar : ePedestrianState_SlideUnderCar, evData);
            return;
        }
    }

    // check next state
    ePedestrianState nextIdleState = GetNextIdleState();
    if ((nextIdleState != mCurrentStateID) && CanChangeStep(nextIdleState))
    {
        PedestrianStateEvent evData { ePedestrianStateEvent_None };
        ChangeState(nextIdleState, evData);
    }
}

void PedestrianStatesManager::StateIdle_ProcessEnter(const PedestrianStateEvent& stateEvent)
{
    ePedestrianAnimID animID = DetectIdleAnimation(IsShooting());
    const bool isWalkToRun = (mPedestrian->mCurrentAnimID == ePedestrianAnim_Walk) && IsRunAnimation(animID);
    mPedestrian->SetAnimation(animID, eSpriteAnimLoop_FromStart);
    if (isWalkToRun)
    {
        mPedestrian->mCurrentAnimState.mFrameCursor = RunStepFrame1;
        mPedestrian->SetAnimationSprite();
    }
}

bool PedestrianStatesManager::StateIdle_ProcessEvent(const PedestrianStateEvent& stateEvent)
{
    if (stateEvent.mID == ePedestrianStateEvent_WeaponChange)
    {
        ePedestrianAnimID animID = DetectIdleAnimation(IsShooting());
        mPedestrian->SetAnimation(animID, eSpriteAnimLoop_FromStart);
        return true;
    }

    if (stateEvent.mID == ePedestrianStateEvent_ReceiveDamage)
    {
        return TryProcessDamage(stateEvent.mDamageInfo);
    }

    return TryProcessFall(stateEvent);
}

//////////////////////////////////////////////////////////////////////////

void PedestrianStatesManager::StateDrowning_ProcessFrame()
{
    if (!mPedestrian->IsInWater())
    {
        PedestrianStateEvent evData { ePedestrianStateEvent_None };
        ChangeState(ePedestrianState_StandingStill, evData);
        return;
    }

    float drowningTime = mPedestrian->IsHumanPlayerCharacter() ? gGameParams.mPedestrianDrowningTime : 0.0f;
    if (!mPedestrian->IsInvincible() && (mPedestrian->mCurrentStateTime >= drowningTime))
    {
        DamageInfo damageInfo;
        damageInfo.SetWaterDamage();
        mPedestrian->DieFromDamage(damageInfo);
        mPedestrian->HideInWater();
        return;
    }

    const PedestrianCtlState& ctlState = mPedestrian->GetCtlState();
    if (ctlState.mShoot && !mPedestrian->GetWeapon().IsOutOfAmmunition())
    {
        mPedestrian->GetWeapon().Fire(mPedestrian);
    }

    bool isTurningInPlace = (ctlState.mTurnLeft || ctlState.mTurnRight) && (GetNextIdleState() == ePedestrianState_StandingStill);
    SpriteAnimation& animState = mPedestrian->mCurrentAnimState;
    mDrowningTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mDrowningTicks.NextTick())
    {
        if (isTurningInPlace)
        {
            StepDrowningAnimation();
        }
        animState.mFrameCursor = 0;
        StepDrowningAnimation();
    }
    mPedestrian->SetAnimationSprite();
}

void PedestrianStatesManager::StepDrowningAnimation()
{
    SpriteAnimation& animState = mPedestrian->mCurrentAnimState;
    if (mDrowningAnimCounter > 5)
    {
        animState.mFrameCursor = (animState.mFrameCursor == 0) ? 1 : 0;
        mDrowningAnimCounter = 0;
    }
    ++mDrowningAnimCounter;
}

void PedestrianStatesManager::StateDrowning_ProcessEnter(const PedestrianStateEvent& stateEvent)
{
    mPedestrian->SetAnimation(ePedestrianAnim_Drowning, eSpriteAnimLoop_None);
    mPedestrian->mCurrentAnimState.PauseAnimation();
    mDrowningTicks.Reset();
    mDrowningAnimCounter = 0;
}

//////////////////////////////////////////////////////////////////////////

void PedestrianStatesManager::StateElectrocuted_ProcessFrame()
{
    if (mPedestrian->mCurrentAnimID == ePedestrianAnim_FallShort)
    {
        UpdateShortFall();
    }

    if (!mPedestrian->mCurrentAnimState.IsActive())
    {
        if (mPedestrian->mCurrentAnimID == ePedestrianAnim_FallShort)
        {
            mPedestrian->SetAnimation(ePedestrianAnim_Electrocuted, eSpriteAnimLoop_None);
            return;
        }

        if (mPedestrian->mCurrentAnimID == ePedestrianAnim_Electrocuted)
        {
            DamageInfo damageInfo;
            damageInfo.SetElectricityDamage();
            mPedestrian->DieFromDamage(damageInfo);
            return;
        }
    }
}

void PedestrianStatesManager::StateElectrocuted_ProcessEnter(const PedestrianStateEvent& stateEvent)
{
    // ped turns around and falls on its back
    mPedestrian->SetOrientation(mPedestrian->mTransform.mOrientation + cxx::angle_t::from_degrees(180.0f));
    StartShortFall();
    mPedestrian->StartGameObjectSound(ePedSfxChannelIndex_Voice, eSfxSampleType_Level, SfxLevel_DieScream4, SfxFlags_RandomPitch);
}

//////////////////////////////////////////////////////////////////////////

void PedestrianStatesManager::StateShot_ProcessFrame()
{
    const SpriteAnimation& animState = mPedestrian->mCurrentAnimState;
    for (; mFallFrame < animState.mFrameCursor; ++mFallFrame)
    {
        Decoration* smear = gGameObjectsManager.CreateBlood(GameObjectType_BloodSmear, mPedestrian->mTransform.mPosition, mPedestrian);
        smear->SetLifeDuration(0);
    }

    // ped does not slide on last frame
    if (mFallFrame == (animState.mAnimDesc.GetFramesCount() - 1))
    {
        mPedestrian->mFallSlideSpeed = 0;
    }

    if (!animState.IsActive())
    {
        DamageInfo damageInfo;
        damageInfo.SetBulletDamage(mShooter);
        mPedestrian->DieFromDamage(damageInfo);
    }
}

void PedestrianStatesManager::StateShot_ProcessEnter(const PedestrianStateEvent& stateEvent)
{
    const GameObject* bullet = stateEvent.mDamageInfo.mSourceObject;
    mShooter = stateEvent.mDamageInfo.GetDamageCauser();
    mFallFrame = 0;

    // ped slides in bullet direction and falls on its back or face
    const cxx::angle_t bulletOrientation = bullet->mTransform.mOrientation;
    const bool isFromBehind = glm::dot(bullet->mTransform.GetDirectionVector(), mPedestrian->mTransform.GetDirectionVector()) >= 0.0f;
    mPedestrian->SetOrientation(isFromBehind ? bulletOrientation : (bulletOrientation + cxx::angle_t::from_degrees(180.0f)));
    mPedestrian->SetAnimation(isFromBehind ? ePedestrianAnim_ShotFromBehind : ePedestrianAnim_ShotInFront, eSpriteAnimLoop_None);
    mPedestrian->mFallSlideSpeed = isFromBehind ? ShotSlideSpeed : -ShotSlideSpeed;
}

//////////////////////////////////////////////////////////////////////////

void PedestrianStatesManager::StateTrain_ProcessEnter(const PedestrianStateEvent& stateEvent)
{
    mPedestrian->mTrainCarriage = stateEvent.mTargetCarriage;
    mPedestrian->SetAnimation(ePedestrianAnim_Walk, eSpriteAnimLoop_FromStart);
}

void PedestrianStatesManager::StateTrain_ProcessExit()
{
    mPedestrian->mTrainCarriage = nullptr;
}

void PedestrianStatesManager::StateEnterTrain_ProcessFrame()
{
    PedestrianStateEvent evData { ePedestrianStateEvent_None };
    if (!gTrains.IsTrainStopped(mPedestrian->mTrainCarriage) || (mPedestrian->mCurrentStateTime > gGameParams.mPedestrianEnterTrainMaxTime))
    {
        ChangeState(ePedestrianState_StandingStill, evData);
        return;
    }

    // run along the train to its middle, then walk to the door
    Transform& carriageTransform = mPedestrian->mTrainCarriage->mTransform;
    const glm::vec3 position = carriageTransform.GetPoint(mPedestrian->mTransform.mPosition, eTransformSpace_Local);
    const bool isAtDoor = std::fabs(position.x) < Convert::PixelsToMeters(TrainDoorHalfWidth);
    const float sideDistance = Convert::PixelsToMeters(isAtDoor ? TrainEnterDistance : TrainRunDistance);
    if (isAtDoor && (std::fabs(position.z) <= sideDistance))
    {
        evData.mTargetCarriage = mPedestrian->mTrainCarriage;
        ChangeState(ePedestrianState_RidingTrain, evData);
        return;
    }

    const glm::vec3 target = carriageTransform.GetPoint(glm::vec3(0.0f, 0.0f, (position.z > 0.0f) ? sideDistance : -sideDistance), eTransformSpace_World);
    mPedestrian->SetOrientation(glm::normalize(glm::vec2(target.x, target.z) - mPedestrian->mTransform.GetPosition2()));
    mPedestrian->SetAnimation(isAtDoor ? ePedestrianAnim_Walk : ePedestrianAnim_Run, eSpriteAnimLoop_FromStart);
}

void PedestrianStatesManager::StateExitTrain_ProcessFrame()
{
    const glm::vec3 position = mPedestrian->mTrainCarriage->mTransform.GetPoint(mPedestrian->mTransform.mPosition, eTransformSpace_Local);
    const bool isOnPlatform = std::fabs(position.z) >= Convert::PixelsToMeters(TrainExitDistance);
    if (isOnPlatform || (mPedestrian->mCurrentStateTime > gGameParams.mPedestrianEnterTrainMaxTime))
    {
        PedestrianStateEvent evData { ePedestrianStateEvent_None };
        ChangeState(ePedestrianState_StandingStill, evData);
    }
}

void PedestrianStatesManager::StateRideTrain_ProcessEnter(const PedestrianStateEvent& stateEvent)
{
    mPedestrian->mTrainCarriage = stateEvent.mTargetCarriage;
    mPedestrian->mPhysicsBody->ClearForces();
    mPedestrian->mObjectFlags = (mPedestrian->mObjectFlags | GameObjectFlags_Invisible);
    gTrains.GetFirstCarriage(mPedestrian->mTrainCarriage)->AttachObject(mPedestrian); // camera follows first carriage
    mPedestrian->SetTransform(glm::vec3(0.0f), cxx::angle_t());
}

void PedestrianStatesManager::StateRideTrain_ProcessExit()
{
    gTrains.StopDriving(mPedestrian);
    gTrains.GetFirstCarriage(mPedestrian->mTrainCarriage)->DetachObject(mPedestrian);
    mPedestrian->mTrainCarriage = nullptr;
    mPedestrian->mObjectFlags = (mPedestrian->mObjectFlags & ~GameObjectFlags_Invisible);
}
