#include "stdafx.h"
#include "GameMission.h"
#include "GameMapManager.h"
#include "GameObjectsManager.h"
#include "Vehicle.h"

static glm::ivec3 GetMapBlock(const MissionObjectLine& objectLine)
{
    return glm::ivec3(objectLine.mPosition.x, objectLine.mPosition.y, MAP_LAYERS_COUNT - objectLine.mPosition.z);
}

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
    for (const MissionObjectLine& objectLine: mMissionFile.mObjectLines)
    {
        switch (objectLine.mType)
        {
            case eMissionObjectType_Player:
            {
                GameMissionPlayerStart& playerStart = mPlayerStarts.emplace_back();
                playerStart.mBlock = GetMapBlock(objectLine);
                playerStart.mDirection = objectLine.mParams[1];
            }
            break;
            case eMissionObjectType_Parked:
                CreateParkedCar(objectLine);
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

void GameMission::Clear()
{
    mMissionFile.Clear();
    mPlayerStarts.clear();
    mSection = 0;
}

void GameMission::CreateParkedCar(const MissionObjectLine& objectLine)
{
    const glm::ivec3 block = GetMapBlock(objectLine);
    const bool isInsideMap = (block.x >= 0) && (block.x < MAP_DIMENSIONS) && (block.y >= 0) && (block.y < MAP_DIMENSIONS) && (block.z >= 0) && (block.z < MAP_LAYERS_COUNT);
    if (!isInsideMap)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Parked car at line %d of mission %d is outside the map", objectLine.mLineNumber, mSection);
        return;
    }

    glm::vec3 position = Convert::MapUnitsToMeters(glm::vec3(block.x + 0.5f, block.z * 1.0f, block.y + 0.5f));
    position.y = gGameMap.GetHeightAtPosition(position);

    Vehicle* car = nullptr;
    eVehicleModel carModel;
    if (cxx::parse_enum_int(objectLine.mParams[0], carModel))
    {
        car = gGameObjectsManager.CreateVehicle(position, Convert::Fix16ToOrientation(objectLine.mParams[1]), carModel);
    }
    if (car == nullptr)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot create parked car at line %d of mission %d with model %d", objectLine.mLineNumber, mSection, objectLine.mParams[0]);
        return;
    }
    car->SetRemap(NO_REMAP);
}
