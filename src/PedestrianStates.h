#pragma once

#include "GameDefs.h"
#include "DamageInfo.h"

enum ePedestrianStateEvent
{
    ePedestrianStateEvent_None, // dummy event

    ePedestrianStateEvent_Spawn,
    ePedestrianStateEvent_EnterCar,
    ePedestrianStateEvent_ExitCar,
    ePedestrianStateEvent_ReceiveDamage,
    ePedestrianStateEvent_PullOutFromCar,
    ePedestrianStateEvent_Die,
    ePedestrianStateEvent_FallFromHeightStart,
    ePedestrianStateEvent_FallFromHeightEnd,
    ePedestrianStateEvent_WeaponChange, 
    ePedestrianStateEvent_WaterContact,
    ePedestrianStateEvent_FallOffBike,
    ePedestrianStateEvent_FallAtBikeExit,
};

// defines state event
struct PedestrianStateEvent
{
public:
    PedestrianStateEvent(ePedestrianStateEvent eventID): mID(eventID)
    {
    }
public:
    ePedestrianStateEvent mID;

    Vehicle* mTargetCar = nullptr;
    eCarSeat mTargetSeat;
    Decoration* mTargetCarriage = nullptr; // train

    DamageInfo mDamageInfo; // Die, ReceiveDamage
    ePedestrianDeathReason mDeathReason; // Die
};

// Place of pedestrian and door sprite in one step of car enter or exit
struct CarDoorStep
{
    int mForward; // pixels, from door
    int mSide; // pixels, positive is away from car
    int mDoorFrame;
};

//////////////////////////////////////////////////////////////////////////

class PedestrianStatesManager: public cxx::noncopyable
{
public:
    PedestrianStatesManager(Pedestrian* pedestrian);

    // ped gets on or off bike and stands at its side
    bool IsBesideBike() const;

    // rider is pulled off and is still above bike
    bool IsPulledOverBike() const;

    // get current state identifier
    inline ePedestrianState GetCurrentStateID() const { return mCurrentStateID; }

    // changes current pedestrian state, note that switching to the same state will be ignored
    // @param nextState: New state
    // @param transitionEvent: Transition event, it will be handled by new state on enter
    void ChangeState(ePedestrianState nextState, const PedestrianStateEvent& evData);

    // send event to current state
    bool ProcessEvent(const PedestrianStateEvent& evData);

    // update current state
    void ProcessFrame();
    void ProcessSimulationFrame();

private:
    void InitFuncsTable();
    
    ePedestrianState GetNextIdleState();

    // Character changes between walk and run only when step ends
    bool CanChangeStep(ePedestrianState nextState) const;
    bool IsRunAnimation(ePedestrianAnimID animID) const;

    // anims helpers
    bool IsShooting() const;
    ePedestrianAnimID DetectIdleAnimation(bool isShooting) const;

    void SetInCarPositionToDoor();
    void SetCarDoorStep(const CarDoorStep& step);
    glm::vec2 GetPositionFromDoor(const Vehicle* car, int forwardPixels, int sidePixels) const;
    void PullOutPrevPassenger();
    void SetPulledOutStep();
    void StartShortFall();
    void UpdateShortFall(); // ped slides back until last frame
    bool IsPulledOut() const;
    bool IsOnBike() const;
    void SetInCarPositionToSeat();

    bool TryProcessDamage(const DamageInfo& damageInfo);
    // Pedestrian falls from height or into water
    bool TryProcessFall(const PedestrianStateEvent& stateEvent);

    // get car in square box ahead of pedestrian
    // @param boxOffset: Distance from pedestrian to box center, pixels
    // @param boxHalfSize: Half size of box, pixels
    Vehicle* GetCarInBox(int boxOffset, int boxHalfSize) const;

    // state unspecified
    void StateDummy_ProcessFrame() {}
    void StateDummy_ProcessEnter(const PedestrianStateEvent& stateEvent) {}
    void StateDummy_ProcessExit() {}
    bool StateDummy_ProcessEvent(const PedestrianStateEvent& stateEvent) { return false; }
    void StateDummy_ProcessSimulationFrame() {}

    // state dead
    void StateDead_ProcessEnter(const PedestrianStateEvent& stateEvent);

    // state driving car
    void StateDriveCar_ProcessEnter(const PedestrianStateEvent& stateEvent);
    void StateDriveCar_ProcessExit();
    bool StateDriveCar_ProcessEvent(const PedestrianStateEvent& stateEvent);

    // state exit car
    void StateExitCar_ProcessFrame();
    void StateExitCar_ProcessEnter(const PedestrianStateEvent& stateEvent);
    void StateExitCar_ProcessExit();

    // state enter car
    void StateEnterCar_ProcessFrame();
    void StateEnterCar_ProcessEnter(const PedestrianStateEvent& stateEvent);
    void StateEnterCar_ProcessExit();

    // state slide on car
    void StateSlideCar_ProcessFrame();
    void StateSlideCar_ProcessEnter(const PedestrianStateEvent& stateEvent);
    bool StateSlideCar_ProcessEvent(const PedestrianStateEvent& stateEvent);

    // state slide under car
    void StateSlideUnderCar_ProcessFrame();
    void StateSlideUnderCar_ProcessEnter(const PedestrianStateEvent& stateEvent);

    // state knocked down
    void StateStunned_ProcessFrame();
    void StateStunned_ProcessEnter(const PedestrianStateEvent& stateEvent);
    bool StateStunned_ProcessEvent(const PedestrianStateEvent& stateEvent);

    // state punches back
    void StatePunchBack_ProcessFrame();
    void StatePunchBack_ProcessEnter(const PedestrianStateEvent& stateEvent);
    bool StatePunchBack_ProcessEvent(const PedestrianStateEvent& stateEvent);

    void StateArrested_ProcessFrame();
    void StateArrested_ProcessEnter(const PedestrianStateEvent& stateEvent);

    // state falling
    void StateFalling_ProcessEnter(const PedestrianStateEvent& stateEvent);
    void StateFalling_ProcessExit();
    bool StateFalling_ProcessEvent(const PedestrianStateEvent& stateEvent);

    // states standing, walking, running, shooting
    void StateIdle_ProcessFrame();
    void StateIdle_ProcessEnter(const PedestrianStateEvent& stateEvent);
    bool StateIdle_ProcessEvent(const PedestrianStateEvent& stateEvent);

    // states drowning
    void StateDrowning_ProcessFrame();
    void StateDrowning_ProcessEnter(const PedestrianStateEvent& stateEvent);
    void StepDrowningAnimation();

    // state electrocuted, die
    void StateElectrocuted_ProcessFrame();
    void StateElectrocuted_ProcessEnter(const PedestrianStateEvent& stateEvent);

    // state shot, falls and dies
    void StateShot_ProcessFrame();
    void StateShot_ProcessEnter(const PedestrianStateEvent& stateEvent);

    // states entering, exiting, riding train
    void StateEnterTrain_ProcessFrame();
    void StateExitTrain_ProcessFrame();
    void StateTrain_ProcessEnter(const PedestrianStateEvent& stateEvent);
    void StateTrain_ProcessExit();
    void StateRideTrain_ProcessEnter(const PedestrianStateEvent& stateEvent);
    void StateRideTrain_ProcessExit();

private:

    struct StateFuncs
    {
        using PFStateEnter = void (PedestrianStatesManager::*)(const PedestrianStateEvent& stateEvent);
        PFStateEnter pfStateEnter = nullptr;

        using PFStateExit = void (PedestrianStatesManager::*)();
        PFStateExit pfStateExit = nullptr;

        using PFStateFrame = void (PedestrianStatesManager::*)();
        PFStateFrame pfStateFrame = nullptr;

        using PFStateEvent = bool (PedestrianStatesManager::*)(const PedestrianStateEvent& stateEvent);
        PFStateEvent pfStateEvent = nullptr;

        using PFStateSimulationFrame = void (PedestrianStatesManager::*)();
        PFStateSimulationFrame pfStateSimulationFrame = nullptr;

        StateFuncs(PFStateEnter _pfEnter, PFStateExit _pfExit, PFStateFrame _pfFrame, PFStateEvent _pfEvent, PFStateSimulationFrame _pfSimulationFrame)
            : pfStateEnter(_pfEnter)
            , pfStateExit(_pfExit)
            , pfStateFrame(_pfFrame)
            , pfStateEvent(_pfEvent)
            , pfStateSimulationFrame(_pfSimulationFrame)
        {
        }
        StateFuncs() = default;
    };

    Pedestrian* mPedestrian;
    GameTicksCounter mDrowningTicks;
    int mDrowningAnimCounter = 0;
    float mStandUpTime = 0.0f; // stunned state time when ped stands up
    int mFallFrame = 0; // last frame of fall that is done
    int mBikeExitSpeed = 0; // pixels per tick, not for player
    PedestrianHandle mShooter; // optional
    VehicleHandle mPulledOutCar;
    ePedestrianState mCurrentStateID = ePedestrianState_Unspecified;
    ePedestrianState mPrevStateID = ePedestrianState_Unspecified;
    StateFuncs mFuncsTable[ePedestrianState_COUNT];
};

