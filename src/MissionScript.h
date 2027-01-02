#pragma once

#include "MissionCrane.h"
#include "MissionHelicopter.h"
#include "MissionRace.h"

class HumanPlayer;
class SfxEmitter;
class MissionDoors;
class MissionObjects;

// Starts process or respray shop when its condition is true, for example player comes to its place
struct MissionTrigger
{
public:
    const MissionObjectLine* mObjectLine = nullptr;
    bool mIsEnabled = true;
    bool mIsPhoneUsed = false; // phones ring again after player goes away from them
    int mWaitTicks = 0; // mission car stands for this time
    VehicleHandle mPlayerCar; // first car that player drives at this place, until it leaves

    // process that stops when trigger starts its script, optional
    int mKillLineNumber = 0;
    int mKillNumber = 0;
};

struct MissionAlarm
{
public:
    const MissionObjectLine* mObjectLine = nullptr;
    SfxEmitter* mSoundEmitter = nullptr;
};

enum eMissionProcessType
{
    eMissionProcessType_Normal,
    eMissionProcessType_Permanent, // mission reset does not stop it
    eMissionProcessType_KillFrenzy, // stops when kill frenzy ends
};

// Runs one script line in each tick, many processes can run at the same time
struct MissionProcess
{
public:
    MissionCommandLine* mCommandLine = nullptr; // null when process is free
    HumanPlayer* mPlayer = nullptr;
    MissionTrigger* mTrigger = nullptr; // works again when process ends, optional
    eMissionProcessType mType = eMissionProcessType_Normal;
    int mKickLineNumber = 0; // command line of its group, 0 when process has no group
    int mKickNumber = 0; // number in group, starts from 1
    bool mIsNewCommand = true;
    int mWaitTicks = 0;
    GameObjectID mParkingCarID = GAMEOBJECT_ID_NULL; // player cannot park other car
};

enum eMissionCommandResult
{
    eMissionCommandResult_Wait, // run same command again on next tick
    eMissionCommandResult_Next,
    eMissionCommandResult_Branch, // condition is false, go to other line
};

class MissionScript final: public cxx::noncopyable
{
public:
    MissionScript(MissionFile& missionFile, MissionObjects& missionObjects, MissionDoors& missionDoors);

    void Start(HumanPlayer* player);
    void Clear();
    // Show result page after some time, first result counts
    void EndLevel(eMissionResult result, int ticks = FailedLevelEndTicks);
    void UpdateFrame();

private:
    static const int FailedLevelEndTicks = 90;

    void CreateCranes();
    MissionCrane* GetCrane(int objectLineNumber);

    void CreateTriggers();
    void UpdateTriggers();
    // @returns car or pedestrian of this object line, null when it is not on map
    GameObject* GetMissionObject(int objectLineNumber) const;
    void UpdateCarWait(MissionTrigger& trigger) const;
    bool IsCarWaitOver(const MissionTrigger& trigger) const;
    // Trigger keeps car of player, player can be on foot when car is destroyed
    bool IsPlayerCarDestroyed(MissionTrigger& trigger, HumanPlayer* player) const;
    bool IsTriggered(MissionTrigger& trigger, HumanPlayer* player) const;
    bool IsPlayerAtTrigger(const MissionTrigger& trigger, HumanPlayer* player) const;
    void EnableTrigger(int objectLineNumber, bool isEnabled);
    // Start and stop of clock only turn each other on and off, game shows no time
    void UseClockTrigger(const MissionObjectLine& clockLine);
    // Used phones can ring again
    void ResetPhones(int objectLineNumber);

    // Repair car and remove wanted level, cars of mission get shop color too
    void UseResprayShop(const MissionObjectLine& shopLine, HumanPlayer* player);
    void UseBombShop(HumanPlayer* player);

    // Script that has unsupported commands does not start, mission must not stop in the middle
    bool IsScriptSupported(MissionCommandLine* startLine);
    bool IsCommandSupported(const MissionCommandLine& commandLine);

    // @returns null when there is no free process
    MissionProcess* StartProcess(MissionCommandLine* commandLine, HumanPlayer* player);
    // Run commands without ticks until script waits, so crates and doors are ready when game starts
    void RunStartCommands(MissionProcess& process);
    void EndProcess(MissionProcess& process);
    void UpdateProcess(MissionProcess& process);
    // Split screen players see the same arrows and messages
    template<typename TFunc>
    void ShowToPlayers(TFunc showProc) const;
    void EndKillFrenzyProcesses(const MissionProcess& currentProcess);

    eMissionCommandResult RunCommand(MissionProcess& process, const MissionCommandLine& commandLine);
    // Wait until condition is true, branch when command has time limit and it ends
    eMissionCommandResult WaitForGoal(MissionProcess& process, bool isDone);
    eMissionCommandResult WaitForPowerup(MissionProcess& process);
    // Wait until player drives car into garage, then player gets out in front of door
    eMissionCommandResult WaitForParking(MissionProcess& process);
    // @param huntType: Number from mission file
    void StartHunt(Vehicle* car, Pedestrian* target, int huntType);
    // Player drives bomb model cars until target is destroyed
    eMissionCommandResult WaitForModelCars(MissionProcess& process);
    // @param startLine: Command that gives model cars, it keeps count of remaining cars
    bool StartModelCar(HumanPlayer* player, MissionCommandLine& startLine);
    // Player sells car to crane
    eMissionCommandResult WaitForCrane(const MissionProcess& process);
    // Start next process of group
    // @param kickLine: First command of group, it keeps count of processes
    void Kickstart(const MissionProcess& process, MissionCommandLine& kickLine);
    void EndGroupProcess(int kickLineNumber, int kickNumber);
    // Ring group of phones until player takes one of them, script goes to line of this phone
    eMissionCommandResult RingPhones(MissionProcess& process);
    eMissionCommandResult WaitForDriverExit(MissionProcess& process);
    eMissionCommandResult WaitForAnswer(MissionProcess& process);
    // @returns null when phone cannot ring or its script has unsupported commands
    Obstacle* GetGroupPhone(const MissionCommandLine& commandLine, int phoneIndex);
    // @returns first script line of phone
    MissionCommandLine* GetPhoneCommandLine(const MissionCommandLine& commandLine, int phoneIndex);
    bool ArePhonesRinging() const;

    // Stop other processes, disable triggers and doors, remove objects of current mission
    void ResetMission(const MissionProcess& currentProcess);

    void StartAlarm(const MissionObjectLine& objectLine);
    void StopAlarm(const MissionObjectLine& objectLine);
    void StopAlarms();
    void UpdateAlarms();

    glm::vec3 GetArrowPosition(const MissionObjectLine& objectLine) const;

    void CreatePowerup(const MissionObjectLine& objectLine);
    // @returns crate or powerup that is still on map
    GameObject* FindPowerup(const MissionObjectLine& objectLine) const;

private:
    MissionFile& mMissionFile;
    MissionObjects& mMissionObjects;
    MissionDoors& mMissionDoors;
    std::vector<MissionTrigger> mTriggers;
    std::vector<MissionCrane> mCranes;
    MissionRace mMissionRace { mMissionFile };
    MissionHelicopter mMissionHelicopter;
    std::vector<MissionAlarm> mAlarms;
    MissionProcess mProcesses[GAME_MAX_MISSION_PROCESSES];
    GameTicksCounter mTicksCounter;
    int mStartVoiceTicks = 0; // time until voice at start of level, 0 when it is not necessary
    int mLevelEndTicks = 0; // time until level ends, 0 when its script is not finished
    eMissionResult mLevelResult = eMissionResult_Quit;
};
