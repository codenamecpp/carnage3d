#pragma once

#include "MissionDoors.h"
#include "MissionObjects.h"
#include "MissionScript.h"

class GameMission final: public cxx::noncopyable
{
public:
    // read mission section before the map loads
    bool Load(const std::string& fileName, const GameMissionInfo& missionInfo, const GameCityInfo& cityInfo);
    void CreateDoors() { mMissionDoors.Create(); }
    // make mission objects after the map loads
    void Start();
    // run mission commands after players enter the game
    void StartScript(HumanPlayer* player);
    void UpdateFrame();
    void Clear();

    // @returns 0 when the mission uses the style of the map
    int GetStyleNumber() const { return mMissionFile.mStyleNumber; }

    int GetTargetScore() const { return GetObjectParam(eMissionObjectType_TargetScore, 0); }
    int GetTotalMissionsCount() const { return GetObjectParam(eMissionObjectType_MissionTotal, 0); }
    int GetTotalSecretMissionsCount() const { return GetObjectParam(eMissionObjectType_SecretMissionCounter, 1); }
    // @param counterType: Counter of missions or secret missions
    int GetPassedMissionsCount(eMissionObjectType counterType) const { return GetObjectParam(counterType, 1) - GetObjectParam(counterType, 0); }

public:
    std::vector<GameMissionPlayerStart> mPlayerStarts;

private:
    // @returns parameter of last object line of this type, or 0
    int GetObjectParam(eMissionObjectType objectType, int paramIndex) const;

private:
    MissionFile mMissionFile;
    MissionDoors mMissionDoors { mMissionFile };
    MissionObjects mMissionObjects { mMissionFile };
    MissionScript mMissionScript { mMissionFile, mMissionObjects, mMissionDoors };
    int mSection = 0;
};
