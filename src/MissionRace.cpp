#include "stdafx.h"
#include "MissionRace.h"
#include "CarnageGame.h"
#include "GameTextsManager.h"

MissionRace::MissionRace(const MissionFile& missionFile)
    : mMissionFile(missionFile)
{
}

void MissionRace::Start()
{
    for (const MissionObjectLine& objectLine: mMissionFile.mObjectLines)
    {
        if ((objectLine.mType == eMissionObjectType_MidpointMulti) || (objectLine.mType == eMissionObjectType_FinalMulti))
        {
            mCheckpoints.push_back(&objectLine);
        }
    }
}

void MissionRace::Clear()
{
    mCheckpoints.clear();
    std::fill(std::begin(mPassedCounts), std::end(mPassedCounts), 0);
}

void MissionRace::UpdateTick()
{
    for (int iplayer = 0; iplayer < GAME_MAX_PLAYERS; ++iplayer)
    {
        HumanPlayer* player = gCarnageGame.mHumanPlayers[iplayer];
        if (!player || (mPassedCounts[iplayer] == (int) mCheckpoints.size()))
            continue;

        const MissionObjectLine& checkpoint = *mCheckpoints[mPassedCounts[iplayer]];
        const int radius = checkpoint.mParams[(checkpoint.mType == eMissionObjectType_FinalMulti) ? 0 : 1];
        if (checkpoint.IsInRadius(player->GetMapBlock(), radius))
        {
            PassCheckpoint(player, iplayer);
        }
    }
}

void MissionRace::PassCheckpoint(HumanPlayer* player, int playerIndex)
{
    const bool isFirst = (mPassedCounts[playerIndex] == *std::max_element(std::begin(mPassedCounts), std::end(mPassedCounts)));
    const int passedCount = ++mPassedCounts[playerIndex];
    if (passedCount < (int) mCheckpoints.size())
    {
        player->PlayVoice(isFirst ? SfxVoice_RaceLeader : SfxVoice_RaceFollower);
        player->mHUD.PushMissionMessage(gGameTexts.GetText(isFirst ? "1st_over_checkpoint" : "second_checkpoint"), eSpriteID_Arrow_SpeechMessage);
        player->mHUD.ShowArrow(eHUDArrow_Mission, mCheckpoints[passedCount]->GetPosition());
        return;
    }

    player->mHUD.HideArrow(eHUDArrow_Mission);
    if (isFirst)
    {
        player->PlayVoice(SfxVoice_Excellent);
    }
    for (HumanPlayer* currPlayer: gCarnageGame.mHumanPlayers)
    {
        // all players see it when race has a winner
        if (currPlayer && (isFirst || (currPlayer == player)))
        {
            const bool isWinner = isFirst && (currPlayer == player);
            currPlayer->mHUD.PushMissionMessage(gGameTexts.GetText(isWinner ? "win_race" : "lost_race"), eSpriteID_Arrow_SpeechMessage);
        }
    }
}

bool MissionRace::IsFinished() const
{
    return !mCheckpoints.empty() && HasEveryonePassed(mCheckpoints.back());
}

bool MissionRace::HasEveryonePassed(const MissionObjectLine* objectLine) const
{
    const auto checkpoint = std::find(mCheckpoints.begin(), mCheckpoints.end(), objectLine);
    if (checkpoint == mCheckpoints.end())
        return true;

    const int checkpointIndex = (int) (checkpoint - mCheckpoints.begin());
    for (int iplayer = 0; iplayer < GAME_MAX_PLAYERS; ++iplayer)
    {
        if (gCarnageGame.mHumanPlayers[iplayer] && (mPassedCounts[iplayer] <= checkpointIndex))
            return false;
    }
    return true;
}
