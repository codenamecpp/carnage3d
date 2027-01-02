#pragma once

#include "MissionDoors.h"
#include "MissionObjects.h"
#include "MissionScript.h"

class GameMission final: public cxx::noncopyable
{
public:
    // read mission section before the map loads
    bool Load(const std::string& fileName, const GameMissionInfo& missionInfo);
    void CreateDoors() { mMissionDoors.Create(); }
    // make mission objects after the map loads
    void Start();
    // run mission commands after players enter the game
    void StartScript(HumanPlayer* player);
    void EndLevel(eMissionResult result) { mMissionScript.EndLevel(result); }
    void UpdateFrame();
    void Clear();

    // @returns empty name when no mission is loaded
    const std::string& GetMapName() const { return mMissionFile.mMapName; }

    // @returns 0 when the mission uses the style of the map
    int GetStyleNumber() const { return mMissionFile.mStyleNumber; }

    int GetSection() const { return mSection; }
    int GetTargetScore() const { return GetLastObjectLine(eMissionObjectType_TargetScore).mStartValue; }
    int GetTotalMissionsCount() const { return GetLastObjectLine(eMissionObjectType_MissionTotal).mStartValue; }
    int GetTotalSecretMissionsCount() const { return GetLastObjectLine(eMissionObjectType_SecretMissionCounter).mStartValue; }
    // @param counterType: Counter of missions or secret missions
    int GetPassedMissionsCount(eMissionObjectType counterType) const;

public:
    std::vector<GameMissionPlayerStart> mPlayerStarts;

private:
    // @returns empty line when mission has no line of this type
    MissionObjectLine GetLastObjectLine(eMissionObjectType objectType) const;

private:
    MissionFile mMissionFile;
    MissionDoors mMissionDoors { mMissionFile };
    MissionObjects mMissionObjects { mMissionFile };
    MissionScript mMissionScript { mMissionFile, mMissionObjects, mMissionDoors };
    int mSection = 0;
};
