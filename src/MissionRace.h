#pragma once

#include "MissionFile.h"

class HumanPlayer;

// Players drive through checkpoints in the same order, first player at the last one wins
class MissionRace final: public cxx::noncopyable
{
public:
    MissionRace(const MissionFile& missionFile);

    void Start();
    void Clear();
    void UpdateTick();

    // @returns true when all players are at the end of race
    bool IsFinished() const;
    // @param objectLine: Checkpoint, optional
    bool HasEveryonePassed(const MissionObjectLine* objectLine) const;

private:
    void PassCheckpoint(HumanPlayer* player, int playerIndex);

private:
    const MissionFile& mMissionFile;
    std::vector<const MissionObjectLine*> mCheckpoints; // last one is finish
    int mPassedCounts[GAME_MAX_PLAYERS] {}; // number of checkpoints that player passed
};
