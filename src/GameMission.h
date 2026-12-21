#pragma once

#include "MissionFile.h"

class GameMission final: public cxx::noncopyable
{
public:
    bool Start(const std::string& fileName, const GameMissionInfo& missionInfo, const GameCityInfo& cityInfo);
    void Clear();

public:
    std::vector<GameMissionPlayerStart> mPlayerStarts;

private:
    void CreateParkedCar(const MissionObjectLine& objectLine);

private:
    MissionFile mMissionFile;
    int mSection = 0;
};
