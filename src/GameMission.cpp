#include "stdafx.h"
#include "GameMission.h"
#include "GameMapManager.h"
#include "GameObjectsManager.h"
#include "Vehicle.h"

static glm::vec3 GetPixelPosition(const MissionObjectLine& objectLine)
{
    const int layer = MAP_LAYERS_COUNT - (objectLine.mPosition.z / PIXELS_PER_MAP_UNIT);
    return glm::vec3(Convert::PixelsToMeters(objectLine.mPosition.x), Convert::MapUnitsToMeters(layer * 1.0f), Convert::PixelsToMeters(objectLine.mPosition.y));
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
                CreateParkedCar(objectLine, Convert::MapBlockToMeters(objectLine.GetMapBlock()));
            break;
            case eMissionObjectType_ParkedPixels:
                CreateParkedCar(objectLine, GetPixelPosition(objectLine));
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

void GameMission::StartScript(HumanPlayer* player)
{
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
    mMissionFile.Clear();
    mPlayerStarts.clear();
    mSection = 0;
}

void GameMission::CreateParkedCar(MissionObjectLine& objectLine, glm::vec3 position)
{
    const glm::vec2 mapPosition = Convert::MetersToMapUnits(glm::vec2(position.x, position.z));
    const float layer = Convert::MetersToMapUnits(position.y);
    const bool isInsideMap = (mapPosition.x >= 0.0f) && (mapPosition.x < MAP_DIMENSIONS) && (mapPosition.y >= 0.0f) && (mapPosition.y < MAP_DIMENSIONS) && (layer >= 0.0f) && (layer < MAP_LAYERS_COUNT);
    if (!isInsideMap)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Parked car at line %d of mission %d is outside the map", objectLine.mLineNumber, mSection);
        return;
    }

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
    car->mIsMissionCar = true;
    objectLine.mObjectID = car->mObjectID;
}
