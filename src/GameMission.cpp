#include "stdafx.h"
#include "GameMission.h"
#include "CarnageGame.h"
#include "GameMapManager.h"
#include "Pedestrian.h"
#include "Vehicle.h"

bool GameMission::Load(const std::string& fileName, const GameMissionInfo& missionInfo)
{
    Clear();

    mSection = missionInfo.mSection;
    return mMissionFile.LoadSection(fileName, mSection);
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
            case eMissionObjectType_Driver:
            {
                const MissionObjectLine* carLine = mMissionFile.GetObjectLine(objectLine.mParams[1]);
                GameMissionPlayerStart& playerStart = mPlayerStarts.emplace_back();
                playerStart.mBlock = mMissionObjects.GetMapBlock(carLine ? *carLine : objectLine);
                playerStart.mCarID = carLine ? carLine->mObjectID : GAMEOBJECT_ID_NULL;
            }
            break;
            case eMissionObjectType_Parked:
            case eMissionObjectType_ParkedPixels:
                mMissionObjects.CreateCar(objectLine);
            break;
            case eMissionObjectType_CarBomb:
                if (Vehicle* car = mMissionObjects.CreateCar(objectLine))
                {
                    car->SetBomb((eCarBomb) objectLine.mParams[2]);
                }
            break;
            case eMissionObjectType_Model:
                mMissionObjects.CreateModelCar(objectLine);
            break;
            case eMissionObjectType_Car:
                if (Vehicle* car = mMissionObjects.CreateCar(objectLine))
                {
                    mMissionObjects.StartDriving(car);
                }
            break;
            case eMissionObjectType_Escort:
            case eMissionObjectType_Escorted:
            case eMissionObjectType_Stopped:
                if (Vehicle* car = mMissionObjects.CreateCar(objectLine))
                {
                    mMissionObjects.CreateDriver(car);
                }
            break;
            case eMissionObjectType_DriverPark:
            {
                Vehicle* car = mMissionObjects.CreateCar(objectLine);
                if (car && (car->mCarInfo->mClassID == eVehicleClass_Motorcycle)) // other cars stay without driver
                {
                    mMissionObjects.CreateDriver(car);
                }
            }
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
                mMissionObjects.CreateObject(objectLine, objectLine.GetPosition(), GameObjectType_Phone, objectLine.mParams[1]);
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
        if (objectLine.mType == eMissionObjectType_Driver)
        {
            ++iplayer; // game does not store player of this line
        }
        else if ((objectLine.mType == eMissionObjectType_Player) && (iplayer < GAME_MAX_PLAYERS))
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
