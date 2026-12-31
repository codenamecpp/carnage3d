#include "stdafx.h"
#include "MissionDoors.h"
#include "AudioManager.h"
#include "CarnageGame.h"
#include "GameMapManager.h"
#include "Pedestrian.h"
#include "SpriteManager.h"
#include "Vehicle.h"

static const int GarageDoorFramesCount = 8;

void MissionDoor::SetOpen(bool isOpen)
{
    mIsOpen = isOpen;
    gGameMap.SetDoorOpen(mMapTile, isOpen);
}

MissionDoors::MissionDoors(MissionFile& missionFile)
    : mMissionFile(missionFile)
{
}

void MissionDoors::Create()
{
    for (const MissionObjectLine& objectLine: mMissionFile.mObjectLines)
    {
        CreateDoor(objectLine);
    }
}

void MissionDoors::Start()
{
    for (const MissionDoor& currDoor: mDoors)
    {
        gSpriteManager.SetDoorTexture(currDoor.mMapTile, currDoor.mFirstTile);
    }
}

void MissionDoors::Clear()
{
    mDoors.clear();
}

void MissionDoors::Reset()
{
    for (MissionDoor& currDoor: mDoors)
    {
        if (!currDoor.mObjectLine->IsPermanent())
        {
            currDoor.SetOpen(false);
            currDoor.mIsEnabled = false;
        }
    }
}

void MissionDoors::CreateDoor(const MissionObjectLine& objectLine)
{
    const int* params = objectLine.mParams;
    MissionDoor door;
    door.mObjectLine = &objectLine;
    door.mFirstTile = params[1];
    int floorTile = 0;
    switch (objectLine.mType)
    {
        case eMissionObjectType_Door:
        case eMissionObjectType_SpecificDoor:
        case eMissionObjectType_SpecificDoorBomb:
            door.mFramesCount = GarageDoorFramesCount;
            door.mRadius = (objectLine.mType == eMissionObjectType_SpecificDoor) ? gGameParams.mSpecificDoorRadius : gGameParams.mDoorRadius;
            floorTile = params[2];
        break;
        case eMissionObjectType_ModelDoor:
            door.mFramesCount = params[2];
            door.mRadius = gGameParams.mDoorRadius;
            floorTile = params[3];
        break;
        case eMissionObjectType_Barrier:
        case eMissionObjectType_BasicBarrier:
            door.mFramesCount = params[1];
            door.mFirstTile = params[2];
            door.mRadius = gGameParams.mBarrierRadius;
        break;
        case eMissionObjectType_ModelBarrier:
            door.mFramesCount = params[2];
            door.mRadius = gGameParams.mBarrierRadius;
        break;
        case eMissionObjectType_SpecificBarr:
            door.mFramesCount = params[2];
            door.mRadius = gGameParams.mDoorRadius;
        break;
        default:
            return;
    }

    const int lastTile = door.mFirstTile + door.mFramesCount - 1;
    const bool isValid = (params[0] >= eBlockFace_W) && (params[0] <= eBlockFace_S) && (door.mFramesCount > 0) &&
        (door.mFirstTile >= 0) && (lastTile < gGameMap.mStyleData.GetBlockTexturesCount(eBlockType_Aux));
    if (isValid)
    {
        // position of door is its own block, not ground block below it
        const glm::ivec3 doorBlock = objectLine.GetMapBlock() - glm::ivec3(0, 0, 1);
        door.mMapTile = gGameMap.AddDoor(doorBlock, (eBlockFace) params[0], floorTile);
    }
    if (door.mMapTile == 0)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot create door at mission line %d", objectLine.mLineNumber);
        return;
    }
    mDoors.push_back(door);
}

void MissionDoors::UpdateTick()
{
    for (MissionDoor& currDoor: mDoors)
    {
        if (currDoor.IsMoving())
        {
            UpdateAnimation(currDoor);
        }
        else if (currDoor.mIsEnabled)
        {
            UpdatePlayers(currDoor);
        }
    }
}

MissionDoor* MissionDoors::GetDoor(int objectLineNumber)
{
    for (MissionDoor& currDoor: mDoors)
    {
        if (currDoor.mObjectLine->mLineNumber == objectLineNumber)
            return &currDoor;
    }
    return nullptr;
}

MissionDoor* MissionDoors::GetDoorByIndex(int doorIndex)
{
    return ((doorIndex >= 0) && (doorIndex < (int) mDoors.size())) ? &mDoors[doorIndex] : nullptr;
}

void MissionDoors::UpdateAnimation(MissionDoor& door)
{
    if (++door.mFrameTicks < gGameParams.mDoorFrameTicks)
        return;

    door.mFrameTicks = 0;
    door.mFrame += door.mIsOpen ? 1 : -1;
    gSpriteManager.SetDoorTexture(door.mMapTile, door.mFirstTile + door.mFrame);
    if (!door.IsMoving())
    {
        gAudioManager.StartPositionalSound(eSfxSampleType_Level, SfxLevel_DoorStop, SfxFlags_RandomPitch,
            Convert::MapBlockToMeters(door.mObjectLine->GetMapBlock()));
    }
}

void MissionDoors::UpdatePlayers(MissionDoor& door)
{
    bool isPlayerNear = false;
    for (HumanPlayer* currPlayer: gCarnageGame.mHumanPlayers)
    {
        if (currPlayer == nullptr)
            continue;

        const glm::ivec2 playerBlock = currPlayer->GetMapBlock();
        const bool isInRadius = door.mObjectLine->IsInRadius(playerBlock, door.mRadius);
        if (isInRadius && !door.mIsOpen && CanPlayerOpen(door, currPlayer))
        {
            door.SetOpen(true);
            return;
        }
        isPlayerNear |= isInRadius || IsPlayerInside(door, playerBlock);
    }

    if (door.mIsOpen && !isPlayerNear)
    {
        door.SetOpen(false);
    }
}

bool MissionDoors::IsPlayerInside(const MissionDoor& door, const glm::ivec2& playerBlock) const
{
    const glm::ivec2 distance = playerBlock - glm::ivec2(door.mObjectLine->mPosition);
    const int maxDistance = gGameParams.mDoorInsideDistance;
    switch (door.mObjectLine->mParams[0])
    {
        case eBlockFace_W: return (distance.y == 0) && (distance.x >= 0) && (distance.x <= maxDistance);
        case eBlockFace_E: return (distance.y == 0) && (distance.x <= 0) && (distance.x >= -maxDistance);
        case eBlockFace_N: return (distance.x == 0) && (distance.y >= 0) && (distance.y <= maxDistance);
        default: return (distance.x == 0) && (distance.y <= 0) && (distance.y >= -maxDistance);
    }
}

bool MissionDoors::CanPlayerOpen(const MissionDoor& door, HumanPlayer* player) const
{
    const Vehicle* car = player->mCharacter->GetControlledCar();
    if (car == nullptr)
        return false;

    const eVehicleModel carModel = car->mCarInfo->mModelID;
    const int* params = door.mObjectLine->mParams;
    switch (door.mObjectLine->mType)
    {
        case eMissionObjectType_Barrier: // fire truck cannot open it
            return (carModel == eVehicle_Police) || (carModel == eVehicle_Ambulance) || (carModel == eVehicle_Tanker) || (carModel == eVehicle_Tank);

        case eMissionObjectType_ModelDoor:
            return (carModel == params[4]);

        case eMissionObjectType_ModelBarrier:
            return (carModel == params[3]);

        case eMissionObjectType_SpecificDoor:
        case eMissionObjectType_SpecificBarr:
        {
            const MissionObjectLine* carLine = mMissionFile.GetObjectLine(params[3]);
            const bool isSameCar = (params[3] < 0) || (carLine && (carLine->mObjectID == car->mObjectID));
            return isSameCar && ((params[4] < 0) || (params[4] == car->mRemapIndex));
        }
        case eMissionObjectType_SpecificDoorBomb: // color is not tested
        {
            const MissionObjectLine* carLine = mMissionFile.GetObjectLine(params[3]);
            const bool isAnyCar = (params[3] < 0) || (carLine && (carLine->mType == eMissionObjectType_FutureCar));
            return (car->mBombType != eCarBomb_None) && (isAnyCar || (carLine && (carLine->mObjectID == car->mObjectID)));
        }
        default:
            return true;
    }
}
