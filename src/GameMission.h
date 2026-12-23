#pragma once

#include "MissionFile.h"

class GameMission final: public cxx::noncopyable
{
public:
    // read mission section before the map loads
    bool Load(const std::string& fileName, const GameMissionInfo& missionInfo, const GameCityInfo& cityInfo);
    // make mission objects after the map loads
    void Start();
    void Clear();

    // @returns 0 when the mission uses the style of the map
    int GetStyleNumber() const { return mMissionFile.mStyleNumber; }

public:
    std::vector<GameMissionPlayerStart> mPlayerStarts;

private:
    void CreateParkedCar(const MissionObjectLine& objectLine, glm::vec3 position);
    void RunStartCommands();
    void CreatePowerup(int objectLineNumber);

private:
    MissionFile mMissionFile;
    int mSection = 0;
};
