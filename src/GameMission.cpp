#include "stdafx.h"
#include "GameMission.h"
#include "CarnageGame.h"
#include "GameMapManager.h"
#include "Pedestrian.h"

bool GameMission::Load(const std::string& fileName, const GameMissionInfo& missionInfo, const GameCityInfo& cityInfo)
{
    Clear();

    mSection = missionInfo.mSection;
    if (!mMissionFile.LoadSection(fileName, mSection))
        return false;

    if (cxx_stricmp(mMissionFile.mMapName.c_str(), cityInfo.mMapName.c_str()) != 0)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Mission %d is for map '%s', but the city map is '%s'",
            mSection, mMissionFile.mMapName.c_str(), cityInfo.mMapName.c_str());
        Clear();
        return false;
    }
    return true;
}

void GameMission::Start()
{
    mMissionDoors.Start();
    for (MissionObjectLine& objectLine: mMissionFile.mObjectLines)
    {
        switch (objectLine.mType)
        {
            case eMissionObjectType_Player:
            {
                GameMissionPlayerStart& playerStart = mPlayerStarts.emplace_back();
                playerStart.mBlock = objectLine.GetMapBlock();
                playerStart.mDirection = objectLine.mParams[1];
            }
            break;
            case eMissionObjectType_Parked:
            case eMissionObjectType_ParkedPixels:
                mMissionObjects.CreateCar(objectLine);
            break;
            case eMissionObjectType_Hells:
                mMissionObjects.CreateBiker(objectLine, objectLine.mParams[0]);
            break;
            case eMissionObjectType_Ped:
            {
                Pedestrian* pedestrian = mMissionObjects.CreatePedestrian(objectLine, objectLine.mParams[2]);
                mMissionObjects.SetPedestrianTask(pedestrian, objectLine.mParams[0], mMissionFile.GetObjectLine(objectLine.mParams[3]));
            }
            break;
            case eMissionObjectType_Telephone:
                mMissionObjects.CreateObject(objectLine, GameObjectType_Phone, objectLine.mParams[1]);
            break;
            default:
            break;
        }
    }

    if (mPlayerStarts.empty())
    {
        gConsole.LogMessage(eLogMessage_Warning, "Mission %d has no player start", mSection);
    }
    for (int istart = 0; istart < (int) mPlayerStarts.size(); ++istart)
    {
        const glm::ivec3& block = mPlayerStarts[istart].mBlock;
        if (!gGameMap.IsWalkableBlock(block.x, block.y, block.z))
        {
            gConsole.LogMessage(eLogMessage_Warning, "Player start %d of mission %d is not on walkable ground", istart + 1, mSection);
            mPlayerStarts.clear();
            break;
        }
    }
}

MissionObjectLine GameMission::GetLastObjectLine(eMissionObjectType objectType) const
{
    MissionObjectLine lastLine;
    for (const MissionObjectLine& objectLine: mMissionFile.mObjectLines)
    {
        if (objectLine.mType == objectType)
        {
            lastLine = objectLine;
        }
    }
    return lastLine;
}

int GameMission::GetPassedMissionsCount(eMissionObjectType counterType) const
{
    const MissionObjectLine counterLine = GetLastObjectLine(counterType);
    return counterLine.mStartValue - counterLine.mParams[0];
}

void GameMission::StartScript(HumanPlayer* player)
{
    int iplayer = 0;
    for (MissionObjectLine& objectLine: mMissionFile.mObjectLines)
    {
        if ((objectLine.mType == eMissionObjectType_Player) && (iplayer < GAME_MAX_PLAYERS))
        {
            const HumanPlayer* currPlayer = gCarnageGame.mHumanPlayers[iplayer++];
            objectLine.mObjectID = currPlayer ? currPlayer->mCharacter->mObjectID : GAMEOBJECT_ID_NULL;
        }
    }
    mMissionScript.Start(player);
}

void GameMission::UpdateFrame()
{
    mMissionScript.UpdateFrame();
}

void GameMission::Clear()
{
    mMissionScript.Clear();
    mMissionDoors.Clear();
    mMissionObjects.Clear();
    mMissionFile.Clear();
    mPlayerStarts.clear();
    mSection = 0;
}
