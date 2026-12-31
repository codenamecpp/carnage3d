#pragma once

#include "MissionFile.h"

class HumanPlayer;

// Garage door or barrier, opens when player comes in correct car
struct MissionDoor
{
public:
    void SetOpen(bool isOpen);
    bool IsMoving() const { return mFrame != (mIsOpen ? (mFramesCount - 1) : 0); }

public:
    const MissionObjectLine* mObjectLine = nullptr;
    int mMapTile = 0; // side tile of map blocks that shows current frame
    int mFirstTile = 0;
    int mFramesCount = 0;
    int mRadius = 0; // blocks
    int mFrame = 0;
    int mFrameTicks = 0;
    bool mIsOpen = false;
    bool mIsEnabled = false;
};

class MissionDoors final: public cxx::noncopyable
{
public:
    MissionDoors(MissionFile& missionFile);

    void Create();
    // Set door textures after level sprites are ready
    void Start();
    void Clear();
    // Close and disable doors that belong to one mission
    void Reset();
    void UpdateTick();

    MissionDoor* GetDoor(int objectLineNumber);
    // @param doorIndex: Doors have same order as their lines in mission file
    MissionDoor* GetDoorByIndex(int doorIndex);

private:
    void CreateDoor(const MissionObjectLine& objectLine);
    void UpdateAnimation(MissionDoor& door);
    void UpdatePlayers(MissionDoor& door);
    bool IsPlayerInside(const MissionDoor& door, const glm::ivec2& playerBlock) const;
    bool CanPlayerOpen(const MissionDoor& door, HumanPlayer* player) const;

private:
    MissionFile& mMissionFile;
    std::vector<MissionDoor> mDoors;
};
