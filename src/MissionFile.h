#pragma once

#include "GameDefs.h"

enum eMissionObjectType
{
    eMissionObjectType_Car,
    eMissionObjectType_Ped,
    eMissionObjectType_Object,
    eMissionObjectType_Player,
    eMissionObjectType_Driver,
    eMissionObjectType_Parked,
    eMissionObjectType_Model,
    eMissionObjectType_Telephone,
    eMissionObjectType_Trigger,
    eMissionObjectType_Door,
    eMissionObjectType_Target,
    eMissionObjectType_Future,
    eMissionObjectType_Counter,
    eMissionObjectType_Crane,
    eMissionObjectType_Clock, // game ignores this line
    eMissionObjectType_Dummy,
    eMissionObjectType_Spray,
    eMissionObjectType_Barrier,
    eMissionObjectType_Escort,
    eMissionObjectType_CarBomb,
    eMissionObjectType_BombShop,
    eMissionObjectType_Escorted,
    eMissionObjectType_Stopped,
    eMissionObjectType_Init, // game ignores this line
    eMissionObjectType_FuturePed,
    eMissionObjectType_CarTrigger,
    eMissionObjectType_FutureDrop,
    eMissionObjectType_Hells,
    eMissionObjectType_DriverPark,
    eMissionObjectType_FutureCar,
    eMissionObjectType_OneTrigger,
    eMissionObjectType_ModelBarrier,
    eMissionObjectType_MovingTrig,
    eMissionObjectType_SpecificBarr,
    eMissionObjectType_MPhones,
    eMissionObjectType_ModelDoor,
    eMissionObjectType_GtaDemand,
    eMissionObjectType_MyModel, // game ignores this line
    eMissionObjectType_BombShopCost,
    eMissionObjectType_PhoneTogg,
    eMissionObjectType_SpecificDoor,
    eMissionObjectType_TargetScore,
    eMissionObjectType_DumMissionTrig,
    eMissionObjectType_CorrectModTrig,
    eMissionObjectType_CorrectCarTrig,
    eMissionObjectType_ClockStart,
    eMissionObjectType_ClockStop,
    eMissionObjectType_MidpointMulti,
    eMissionObjectType_MidMultiSetup,
    eMissionObjectType_FinalMulti,
    eMissionObjectType_PowerUp,
    eMissionObjectType_BlockInfo,
    eMissionObjectType_SpecificDoorBomb,
    eMissionObjectType_MovingTrigHired,
    eMissionObjectType_SetupSpeed, // game ignores this line
    eMissionObjectType_CarBombTrig,
    eMissionObjectType_DamageTrig,
    eMissionObjectType_GunTrig,
    eMissionObjectType_GunScreenTrig,
    eMissionObjectType_CarDestroyTrig,
    eMissionObjectType_CarWaitTrig,
    eMissionObjectType_PedCarTrig,
    eMissionObjectType_CannonStart,
    eMissionObjectType_DumPedBlockTrig,
    eMissionObjectType_ParkedPixels,
    eMissionObjectType_ChopperEndpoint,
    eMissionObjectType_MissionCounter,
    eMissionObjectType_SecretMissionCounter,
    eMissionObjectType_MissionTotal,
    eMissionObjectType_CarStuckTrig,
    eMissionObjectType_BasicBarrier,
    eMissionObjectType_AltDamageTrig,
    eMissionObjectType_COUNT
};

decl_enum_strings(eMissionObjectType);

#define MISSION_OBJECT_MAX_PARAMS 5

// First param of mission pedestrian
enum eMissionPedTask
{
    eMissionPedTask_Stand = 0,
    eMissionPedTask_Shoot = 1,
    eMissionPedTask_EnterCar = 2,
    eMissionPedTask_Walk = 4,
    eMissionPedTask_Follow = 5,
    eMissionPedTask_Walk2 = 6,
    eMissionPedTask_RunAway = 7,
    eMissionPedTask_Chase = 8, // runs to target and shoots
    eMissionPedTask_StandEnemy = 9,
    eMissionPedTask_WalkSlow = 10,
    eMissionPedTask_Follow2 = 11,
    eMissionPedTask_ShootCar = 12,
    eMissionPedTask_ChaseCar = 13,
    eMissionPedTask_Stand2 = 14,

    // enemies and friends of player, with three aim levels
    eMissionPedTask_EnemyShootBad = 21,
    eMissionPedTask_EnemyShootGood = 22,
    eMissionPedTask_EnemyShootExact = 23,
    eMissionPedTask_EnemyChaseBad = 24,
    eMissionPedTask_EnemyChaseGood = 25,
    eMissionPedTask_EnemyChaseExact = 26,
    eMissionPedTask_FriendShootBad = 41,
    eMissionPedTask_FriendShootGood = 42,
    eMissionPedTask_FriendShootExact = 43,
    eMissionPedTask_FriendChaseBad = 44,
    eMissionPedTask_FriendChaseGood = 45,
    eMissionPedTask_FriendChaseExact = 46,
};

struct MissionObjectLine
{
public:
    bool IsPermanent() const { return mFlag > 0; } // mission reset does not change it
    // @returns position in meters
    glm::vec3 GetPosition() const;
    glm::ivec3 GetMapBlock() const { return glm::ivec3(mPosition.x, mPosition.y, MAP_LAYERS_COUNT - mPosition.z); }
    // @param radius: Blocks in each direction, area is square
    bool IsInRadius(const glm::ivec2& block, int radius) const
    {
        return (std::abs(block.x - mPosition.x) <= radius) && (std::abs(block.y - mPosition.y) <= radius);
    }

public:
    int mLineNumber = 0;
    int mFlag = -1; // -1 when the line has no flag
    glm::ivec3 mPosition {0, 0, 0}; // blocks or pixels, z counts from the top of the map
    eMissionObjectType mType = eMissionObjectType_COUNT;
    int mParams[MISSION_OBJECT_MAX_PARAMS] {}; // script changes value of counters
    int mStartValue = 0; // first parameter before script changes it
    GameObjectID mObjectID = GAMEOBJECT_ID_NULL; // set when object is on map
    int mOwnerLineNumber = 0; // pedestrian that comes back to stolen car, optional
};

enum eMissionCommand
{
    eMissionCommand_Startup,
    eMissionCommand_Kickstart,
    eMissionCommand_NextKick,
    eMissionCommand_KillProcess,
    eMissionCommand_KillSideProc,
    eMissionCommand_KillSpecProc,
    eMissionCommand_KeepThisProc,
    eMissionCommand_Reset,
    eMissionCommand_ResetWithBriefs,
    eMissionCommand_MissionEnd,
    eMissionCommand_DoNowt,
    eMissionCommand_DriveOn, // same as DONOWT
    eMissionCommand_Xxxx, // same as DONOWT
    eMissionCommand_Enable,
    eMissionCommand_Disable,
    eMissionCommand_SetKillTrig,
    eMissionCommand_Survive,

    eMissionCommand_IncCount,
    eMissionCommand_DecCount,
    eMissionCommand_Compare,

    eMissionCommand_DeadArrested,
    eMissionCommand_IsPedInCar,
    eMissionCommand_DropWantedLevel,
    eMissionCommand_AddALife,

    eMissionCommand_Goto,
    eMissionCommand_Locate,
    eMissionCommand_LocateStopped,
    eMissionCommand_WaitForPlayer,
    eMissionCommand_Destroy,
    eMissionCommand_IsGoalDead,
    eMissionCommand_GeneralOnscreen,
    eMissionCommand_PlayerAreBothOnscreen,
    eMissionCommand_AreBothOnscreen,

    eMissionCommand_ParkedOn,
    eMissionCommand_CheckCar,
    eMissionCommand_Steal,
    eMissionCommand_LockDoor,
    eMissionCommand_UnlockDoor,
    eMissionCommand_ExplodeCar,
    eMissionCommand_KillCar,
    eMissionCommand_RemapCar,

    eMissionCommand_StartModel,
    eMissionCommand_DoModel,
    eMissionCommand_ReturnControl,

    eMissionCommand_BankRobbery,
    eMissionCommand_BankAlarmOn,
    eMissionCommand_BankAlarmOff,
    eMissionCommand_DelayCrime,
    eMissionCommand_StartChopper,
    eMissionCommand_IncHeads,
    eMissionCommand_ScoreCheck,
    eMissionCommand_FreezeEnter,
    eMissionCommand_UnfreezeEnter,
    eMissionCommand_FreezeTimed,
    eMissionCommand_SetNoCollide,
    eMissionCommand_SetCollide,
    eMissionCommand_FreeUpCar,
    eMissionCommand_ParkedPixelsOn,
    eMissionCommand_Crane,
    eMissionCommand_DoGta,
    eMissionCommand_End,

    eMissionCommand_MPhone,
    eMissionCommand_Answer,
    eMissionCommand_MakeObj,
    eMissionCommand_KillObj,
    eMissionCommand_PedOn,
    eMissionCommand_PedSendTo,
    eMissionCommand_WaitForPed,
    eMissionCommand_RemapPed,
    eMissionCommand_ChangePedType,
    eMissionCommand_KillPed,
    eMissionCommand_ExplPed,
    eMissionCommand_PedWeapon,
    eMissionCommand_PedPolice,
    eMissionCommand_IsPedArrested,
    eMissionCommand_SetPedSpeed,
    eMissionCommand_IsPedStunned,
    eMissionCommand_CarOn,
    eMissionCommand_PixelCarOn,
    eMissionCommand_HellOn,
    eMissionCommand_DummyOn,
    eMissionCommand_DummyOff,
    eMissionCommand_DummyDriveOn,
    eMissionCommand_PedOutOfCar,
    eMissionCommand_GetDriverInfo,
    eMissionCommand_GetCarInfo,
    eMissionCommand_PedBack,
    eMissionCommand_CheckPedBack,
    eMissionCommand_SendTo,
    eMissionCommand_Escort,
    eMissionCommand_StartHiredEsc,
    eMissionCommand_GarageSend,
    eMissionCommand_SetupRepo,
    eMissionCommand_DoRepo,
    eMissionCommand_Obtain,
    eMissionCommand_Throw,
    eMissionCommand_ThrowToPoint,
    eMissionCommand_HuntOn,
    eMissionCommand_HuntOff,
    eMissionCommand_ModelHunt,
    eMissionCommand_ModelFuture,
    eMissionCommand_SetBomb,
    eMissionCommand_ArmedMess,
    eMissionCommand_DisarmMess,
    eMissionCommand_Explode,
    eMissionCommand_ExplNoFire,
    eMissionCommand_PlainExplBuilding,
    eMissionCommand_ExplLast,
    eMissionCommand_DropOn,
    eMissionCommand_KillDrop,
    eMissionCommand_GotoDropoff,

    eMissionCommand_Arrow,
    eMissionCommand_ArrowCar,
    eMissionCommand_ArrowPed,
    eMissionCommand_ArrowOff,
    eMissionCommand_RedArrow,
    eMissionCommand_RedArrowOff,

    eMissionCommand_PowerUpOn,
    eMissionCommand_PowerUpOff,
    eMissionCommand_IsPowerUpDone,

    eMissionCommand_IsPlayerOnTrain,
    eMissionCommand_WaitForPlayers,
    eMissionCommand_WreckTrain,
    eMissionCommand_WreckCurrTrain,
    eMissionCommand_IsATrainWrecked,

    eMissionCommand_ChangeBlock,
    eMissionCommand_ChangeType,

    eMissionCommand_DoorOn,
    eMissionCommand_DoorOff,
    eMissionCommand_OpenDoor,
    eMissionCommand_CloseDoor,
    eMissionCommand_Park,

    eMissionCommand_MessageBrief,
    eMissionCommand_FrenzyBrief,
    eMissionCommand_PhoneBrief,
    eMissionCommand_SpeechBrief,
    eMissionCommand_MobileBrief,
    eMissionCommand_PagerBrief,
    eMissionCommand_PagerBriefTimed,
    eMissionCommand_CancelBriefing,

    eMissionCommand_KfProcess,
    eMissionCommand_ResetKf,
    eMissionCommand_FrenzySet,
    eMissionCommand_FrenzyCheck,
    eMissionCommand_StopFrenzy,
    eMissionCommand_KfBriefTimed,
    eMissionCommand_KfCancelBriefing,
    eMissionCommand_KfBriefGeneral,
    eMissionCommand_KfCancelGeneral,

    eMissionCommand_COUNT // unsupported command
};

decl_enum_strings(eMissionCommand);

#define MISSION_COMMAND_PARAMS 5

struct MissionCommandLine
{
public:
    int mLineNumber = 0;
    eMissionCommand mCommand = eMissionCommand_COUNT;
    int mParams[MISSION_COMMAND_PARAMS] {}; // script can store values here
};

class MissionTextReader;

class MissionFile final: public cxx::noncopyable
{
public:
    bool LoadSection(const std::string& fileName, int sectionNumber);
    void Clear();

    MissionObjectLine* GetObjectLine(int lineNumber);
    MissionCommandLine* GetCommandLine(int lineNumber);
    MissionCommandLine* GetStartCommandLine();

    // Get line where script goes from this one
    // @param lineNumber: 0 is the line below, negative value ends the script
    // @returns null when script ends or line does not exist
    MissionCommandLine* GetNextCommandLine(const MissionCommandLine& commandLine, int lineNumber);

public:
    std::string mMapName;
    int mStyleNumber = 0;
    std::vector<MissionObjectLine> mObjectLines;
    std::vector<MissionCommandLine> mCommandLines;

private:
    bool ReadObjectLines(MissionTextReader& reader);
    bool ReadObjectLine(MissionTextReader& reader, int lineNumber);
    bool ReadCommandLines(MissionTextReader& reader);
};
