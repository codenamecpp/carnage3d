#pragma once

#include "MissionDoors.h"
#include "MissionScript.h"

class GameMission final: public cxx::noncopyable
{
public:
    // read mission section before the map loads
    bool Load(const std::string& fileName, const GameMissionInfo& missionInfo, const GameCityInfo& cityInfo);
    // call this before map mesh is built
    void CreateDoors() { mMissionDoors.Create(); }
    // make mission objects after the map loads
    void Start();
    // run mission commands after players enter the game
    void StartScript(HumanPlayer* player);
    void UpdateFrame();
    void Clear();

    // @returns 0 when the mission uses the style of the map
    int GetStyleNumber() const { return mMissionFile.mStyleNumber; }

public:
    std::vector<GameMissionPlayerStart> mPlayerStarts;

private:
    void CreateParkedCar(MissionObjectLine& objectLine, glm::vec3 position);

private:
    MissionFile mMissionFile;
    MissionDoors mMissionDoors { mMissionFile };
    MissionScript mMissionScript { mMissionFile, mMissionDoors };
    int mSection = 0;
};
