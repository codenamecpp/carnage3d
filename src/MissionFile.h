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
    eMissionObjectType_Clock,
    eMissionObjectType_Dummy,
    eMissionObjectType_Spray,
    eMissionObjectType_Barrier,
    eMissionObjectType_Escort,
    eMissionObjectType_CarBomb,
    eMissionObjectType_BombShop,
    eMissionObjectType_Escorted,
    eMissionObjectType_Stopped,
    eMissionObjectType_Init,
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
    eMissionObjectType_MyModel,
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
    eMissionObjectType_SetupSpeed,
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

struct MissionObjectLine
{
public:
    int mLineNumber = 0;
    int mFlag = -1; // -1 when the line has no flag
    glm::ivec3 mPosition {0, 0, 0}; // blocks or pixels, z counts from the top of the map
    eMissionObjectType mType = eMissionObjectType_COUNT;
    int mParams[MISSION_OBJECT_MAX_PARAMS] {};
};

class MissionTextReader;

class MissionFile final: public cxx::noncopyable
{
public:
    bool LoadSection(const std::string& fileName, int sectionNumber);
    void Clear();

public:
    std::string mMapName;
    int mStyleNumber = 0;
    std::vector<MissionObjectLine> mObjectLines;

private:
    bool ReadObjectLine(MissionTextReader& reader, int lineNumber);
};
