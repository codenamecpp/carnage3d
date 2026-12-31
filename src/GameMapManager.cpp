#include "stdafx.h"
#include "GameMapManager.h"
#include "CarnageGame.h"
#include "cvars.h"

GameMapManager gGameMap;

enum
{
    GTA_CMPFILE_VERSION_CODE = 331,
};

struct GTAFileHeaderCMP
{
    int version_code;
    union {
        struct {
            char style_number;
            char sample_number;
            char reserved_1;
            char reserved_2;
        };
        int _numbers;
    };
    int route_size;
    int object_pos_size;
    int column_size;
    int block_size;
    int nav_data_size;
};

bool GameMapManager::LoadFromFile(const std::string& filename, int styleNumber)
{
    Cleanup();

    gConsole.LogMessage(eLogMessage_Info, "Loading map data '%s'", filename.c_str());

    std::ifstream file;
    if (!gFiles.OpenBinaryFile(filename, file))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot open map data file");
        return false;
    }

    GTAFileHeaderCMP header;
    if (!cxx::read_from_stream(file, header) || header.version_code != GTA_CMPFILE_VERSION_CODE)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Invalid map file header");
        return false;
    }

    if (!ReadCompressedMapData(file, header.column_size, header.block_size))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot read compressed map data");
        return false;
    }

    if (!ReadStartupObjects(file, header.object_pos_size))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot read startup objects data");
        return false;
    }

    if (!ReadRoutes(file, header.route_size))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot read routes data");
        return false;
    }

    if (!ReadServiceBaseLocations(file))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot read service base locations data");
        return false;
    }

    if (!ReadNavData(file, header.nav_data_size))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot read nav data");
        return false;
    }

    if (styleNumber == 0)
    {
        styleNumber = header.style_number;
    }

    // load corresponding style data
    std::string styleName = GetStyleFileName(styleNumber);

    gConsole.LogMessage(eLogMessage_Info, "Loading style data '%s'", styleName.c_str());
    if (!mStyleData.LoadFromFile(styleName))
    {
        Cleanup();
        return false;
    }
    mStyleFileNumber = styleNumber;
    mAudioFileNumber = styleNumber;
    return true;
}

void GameMapManager::Cleanup()
{
    mStyleData.Cleanup();
    for (int tiley = 0; tiley < MAP_DIMENSIONS; ++tiley)
    for (int tilex = 0; tilex < MAP_DIMENSIONS; ++tilex)
    {
        for (int tilez = 0; tilez < MAP_LAYERS_COUNT; ++tilez)
        {
            mMapTiles[tilez][tiley][tilex] = {};
        }
    }
    mStartupObjects.clear();
    mPoliceRoutes.clear();
    mRoadblocks.clear();
    mOpenDoors.clear();
    for (int ibase = 0; ibase < eAccidentServise_COUNT; ++ibase)
    {
        mAccidentServicesBases[ibase].clear();
    }
    mStyleFileNumber = 0;
    mAudioFileNumber = 0;
}

bool GameMapManager::IsLoaded() const
{
    return mStyleData.IsLoaded();
}

static void SetBlockType(MapBlockInfo& blockInfo, int blockType, int blockTypeExt)
{
    blockInfo.mUpDirection = (blockType & 0x01) > 0;
    blockInfo.mDownDirection = (blockType & 0x02) > 0;
    blockInfo.mLeftDirection = (blockType & 0x04) > 0;
    blockInfo.mRightDirection = (blockType & 0x08) > 0;
    blockInfo.mGroundType = static_cast<eGroundType>((blockType >> 4) & 0x07);
    blockInfo.mIsFlat = (blockType & 0x80) > 0;
    blockInfo.mSlopeType = (blockType >> 8) & 0x3F;
    blockInfo.mLidRotation = static_cast<eLidRotation>((blockType >> 14) & 0x03);

    switch (blockTypeExt & 0x07)
    {
        case 0: blockInfo.mTrafficHint = eTrafficHint_None; break;
        case 1: blockInfo.mTrafficHint = eTrafficHint_TrafficLights; break;
        case 2:
        case 3: 
            debug_assert(false);
        break;
        case 4: blockInfo.mTrafficHint = eTrafficHint_TrainTurnEnd; break;
        case 5: blockInfo.mTrafficHint = eTrafficHint_TrainTurnStart; break;
        case 6: blockInfo.mTrafficHint = eTrafficHint_TrainStationEnd; break;
        case 7: blockInfo.mTrafficHint = eTrafficHint_TrainStationStart; break;
    };
    blockInfo.mRemap = (blockTypeExt >> 3) & 0x03;
    blockInfo.mFlipTopBottomFaces = (blockTypeExt & 0x20) > 0;
    blockInfo.mFlipLeftRightFaces = (blockTypeExt & 0x40) > 0;
    blockInfo.mIsRailway = (blockTypeExt & 0x80) > 0;
}

bool GameMapManager::ReadCompressedMapData(std::istream& file, int columnLength, int blocksLength)
{
    // reading base data
    const int baseDataLength = MAP_DIMENSIONS * MAP_DIMENSIONS * sizeof(int);
    if (!file.read(reinterpret_cast<char*>(mBaseTilesData), baseDataLength))
        return false;

    // reading column data
    std::vector<unsigned short> columnData;
    if (columnLength)
    {
        assert((columnLength % sizeof(unsigned short)) == 0);
        columnData.resize(columnLength / sizeof(unsigned short));

        if (!file.read(reinterpret_cast<char*>(columnData.data()), columnLength))
            return false;
    }

    std::vector<MapBlockInfo> blocksData;

    const int blockSize = sizeof(unsigned short) + sizeof(unsigned char) * 6;
    if (blocksLength)
    {
        assert((blocksLength % blockSize) == 0);
        blocksData.resize(blocksLength / blockSize);

        for (MapBlockInfo& blockInfo: blocksData)
        {
            unsigned short type_map;
            READ_I16(file, type_map);

            unsigned char type_map_ext;
            READ_I8(file, type_map_ext);
            SetBlockType(blockInfo, type_map, type_map_ext);

            // read sides
            READ_I8(file, blockInfo.mFaces[eBlockFace_W]);
            READ_I8(file, blockInfo.mFaces[eBlockFace_E]);
            READ_I8(file, blockInfo.mFaces[eBlockFace_N]);
            READ_I8(file, blockInfo.mFaces[eBlockFace_S]);
            READ_I8(file, blockInfo.mFaces[eBlockFace_Lid]);
        }
    }

    // decompress

    for (int tiley = 0; tiley < MAP_DIMENSIONS; ++tiley)
    for (int tilex = 0; tilex < MAP_DIMENSIONS; ++tilex)
    {
        const int columnElement = mBaseTilesData[tiley][tilex] / sizeof(unsigned short);
        assert((mBaseTilesData[tiley][tilex] % sizeof(unsigned short)) == 0);
        const int columnHeight = MAP_LAYERS_COUNT - columnData[columnElement];
        for (int tilez = 0; tilez < columnHeight; ++tilez)
        {
            int srcBlock = columnData[columnElement + columnHeight - tilez];
            mMapTiles[tilez][tiley][tilex] = blocksData[srcBlock];
        }
    }
    return true;
}

const MapBlockInfo* GameMapManager::GetBlockInfo(int coordx, int coordz, int layer) const
{
    layer = glm::clamp(layer, 0, MAP_LAYERS_COUNT - 1);
    coordx = glm::clamp(coordx, 0, MAP_DIMENSIONS - 1);
    coordz = glm::clamp(coordz, 0, MAP_DIMENSIONS - 1);

    return &mMapTiles[layer][coordz][coordx];
}

std::vector<glm::ivec3> GameMapManager::GetServiceBases(eAccidentServise service, const glm::vec3& position) const
{
    std::vector<glm::ivec3> bases;
    for (const glm::ivec3& currBase: mAccidentServicesBases[service])
    {
        bases.emplace_back(currBase.x, currBase.z, currBase.y);
    }

    const glm::ivec2 mapBlock = Convert::MetersToMapUnits(glm::vec2(position.x, position.z));
    std::stable_sort(bases.begin(), bases.end(), [&mapBlock](const glm::ivec3& left, const glm::ivec3& right)
    {
        const glm::ivec2 leftDistance = glm::abs(glm::ivec2(left) - mapBlock);
        const glm::ivec2 rightDistance = glm::abs(glm::ivec2(right) - mapBlock);
        return std::max(leftDistance.x, leftDistance.y) < std::max(rightDistance.x, rightDistance.y);
    });
    return bases;
}

bool GameMapManager::IsInsideMap(const glm::ivec3& block)
{
    const Rect mapArea(0, 0, MAP_DIMENSIONS, MAP_DIMENSIONS);
    return mapArea.PointWithin(Point(block.x, block.y)) && (block.z >= 0) && (block.z < MAP_LAYERS_COUNT);
}

bool GameMapManager::IsSameMapCell(const glm::vec3& positionA, const glm::vec3& positionB, int cellSize)
{
    const glm::ivec3 blockA = Convert::MetersToMapUnits(positionA);
    const glm::ivec3 blockB = Convert::MetersToMapUnits(positionB);
    return (blockA.x / cellSize == blockB.x / cellSize) && (blockA.z / cellSize == blockB.z / cellSize);
}

bool GameMapManager::IsWalkableBlock(int coordx, int coordy, int layer) const
{
    if (!IsInsideMap(glm::ivec3(coordx, coordy, layer)))
        return false;

    const eGroundType groundType = GetBlockInfo(coordx, coordy, layer)->mGroundType;
    return (groundType == eGroundType_Field) || (groundType == eGroundType_Pawement) || (groundType == eGroundType_Road);
}

bool GameMapManager::IsEmptyBlock(int coordx, int coordy, int layer) const
{
    const MapBlockInfo* blockInfo = GetBlockInfo(coordx, coordy, layer);
    return (blockInfo->mGroundType == eGroundType_Air) && (blockInfo->mSlopeType == 0) && !blockInfo->HasDirection();
}

const MapBlockInfo* GameMapManager::GetBlockAtPosition(const glm::vec3& position) const
{
    const glm::ivec3 mapBlock = Convert::MetersToMapUnits(position);
    return GetBlockInfo(mapBlock.x, mapBlock.z, mapBlock.y);
}

int GameMapManager::GetLayerAtPosition(const glm::vec3& position)
{
    return (int) Convert::MetersToMapUnits(position).y;
}

glm::ivec2 GameMapManager::GetBlockDistance(const glm::vec3& positionA, const glm::vec3& positionB)
{
    const glm::ivec3 distance = glm::ivec3(Convert::MetersToMapUnits(positionA)) - glm::ivec3(Convert::MetersToMapUnits(positionB));
    return glm::abs(glm::ivec2(distance.x, distance.z));
}

bool GameMapManager::IsWaterAtPosition(const glm::vec3& position) const
{
    return GetBlockAtPosition(position)->mGroundType == eGroundType_Water;
}

bool GameMapManager::IsSlopeSideOpen(int slopeType, eBlockFace face, bool canUseSteepSlopes, bool isAcrossLayers)
{
    // slopes go up to N, S, W, E: low end is always open; high end only when object already reaches layer above
    static const eBlockFace lowEnd[] = { eBlockFace_S, eBlockFace_N, eBlockFace_E, eBlockFace_W };
    static const eBlockFace highEnd[] = { eBlockFace_N, eBlockFace_S, eBlockFace_W, eBlockFace_E };

    int direction = 0;
    bool isLowPart = false;
    bool isHighPart = false;
    if (slopeType >= 9 && slopeType <= 40) // 7 degrees, 8 parts
    {
        direction = (slopeType - 9) / 8;
        isLowPart = ((slopeType - 9) % 8) == 0;
        isHighPart = !isLowPart;
    }
    else if (slopeType >= 1 && slopeType <= 8 && canUseSteepSlopes) // 26 degrees, 2 parts
    {
        direction = (slopeType - 1) / 2;
        isLowPart = ((slopeType - 1) % 2) == 0;
        isHighPart = !isLowPart;
    }
    else if (slopeType >= 41 && slopeType <= 44 && canUseSteepSlopes) // 45 degrees, 1 part
    {
        direction = slopeType - 41;
        isLowPart = true;
        isHighPart = true;
    }
    return (isLowPart && (face == lowEnd[direction])) || (isHighPart && isAcrossLayers && (face == highEnd[direction]));
}

bool GameMapManager::IsSlopeEnd(const glm::ivec3& block, eBlockFace face) const
{
    // only last part of slope has wall, 7 degree slopes have 8 parts
    const int slopeType = GetBlockInfo(block)->mSlopeType;
    if ((slopeType % 8 != 0) || !IsSlopeSideOpen(slopeType, face, false, true))
        return false;

    const int neighbourX = block.x + (face == eBlockFace_E) - (face == eBlockFace_W);
    const int neighbourY = block.y + (face == eBlockFace_S) - (face == eBlockFace_N);
    return GetBlockInfo(neighbourX, neighbourY, block.z)->mSlopeType == 0;
}

// Whether block face line touches box, box is in map units
static bool IsBlockFaceInBox(int x, int y, eBlockFace face, const glm::vec2& boxMin, const glm::vec2& boxMax)
{
    if ((face == eBlockFace_W) || (face == eBlockFace_E))
    {
        const int faceX = x + (face == eBlockFace_E);
        return (boxMin.x <= faceX) && (faceX <= boxMax.x) && (boxMin.y <= y + 1) && (y <= boxMax.y);
    }
    const int faceY = y + (face == eBlockFace_S);
    return (boxMin.y <= faceY) && (faceY <= boxMax.y) && (boxMin.x <= x + 1) && (x <= boxMax.x);
}

int GameMapManager::AddDoor(const glm::ivec3& block, eBlockFace face, int floorTile)
{
    const int doorTile = mStyleData.GetBlockTexturesCount(eBlockType_Side) + GetDoorsCount();
    if (doorTile > 255) // tile is one byte in map block
        return 0;

    const bool isWestEast = (face == eBlockFace_W) || (face == eBlockFace_E);
    if (floorTile != 0)
    {
        for (int offset = -1; offset <= 1; ++offset)
        {
            GetBlock(block.x + (isWestEast ? 0 : offset), block.y + (isWestEast ? offset : 0), block.z - 1).mFaces[eBlockFace_Lid] = floorTile;
        }
    }

    MapBlockInfo& doorBlock = GetBlock(block.x, block.y, block.z);
    doorBlock.mFaces[face] = 0;
    doorBlock.mIsFlat = true;
    doorBlock.mGroundType = eGroundType_Field;

    // sides of flat block are at its west and north, so door on other side belongs to next block
    MapBlockInfo& sideBlock = GetBlock(block.x + (face == eBlockFace_E), block.y + (face == eBlockFace_S), block.z);
    sideBlock.mFaces[isWestEast ? eBlockFace_W : eBlockFace_N] = doorTile;
    sideBlock.mFaces[isWestEast ? eBlockFace_E : eBlockFace_S] = doorTile;
    sideBlock.mIsFlat = true;

    mOpenDoors.push_back(false);
    return doorTile;
}

void GameMapManager::ChangeBlockType(const glm::ivec3& block, int blockType)
{
    SetBlockType(GetBlock(block.x, block.y, block.z), blockType & 0xFFFF, blockType >> 16);
}

void GameMapManager::ChangeBlockFace(const glm::ivec3& block, eBlockFace face, int tile)
{
    GetBlock(block.x, block.y, block.z).mFaces[face] = tile;
}

void GameMapManager::SetDoorOpen(int doorTile, bool isOpen)
{
    mOpenDoors[doorTile - mStyleData.GetBlockTexturesCount(eBlockType_Side)] = isOpen;
}

bool GameMapManager::IsFenceTile(int tile) const
{
    const int doorIndex = tile - mStyleData.GetBlockTexturesCount(eBlockType_Side);
    if ((doorIndex >= 0) && (doorIndex < GetDoorsCount()))
        return !mOpenDoors[doorIndex];

    const GameCityInfo* cityInfo = gCarnageGame.GetCurrentCity();
    return cityInfo && cxx::contains(cityInfo->mFenceTiles, tile);
}

bool GameMapManager::IsProjectileFence(const glm::ivec3& block, eBlockFace face) const
{
    // fences are on west and north faces only
    const MapBlockInfo* blockInfo = GetBlockInfo(block);
    const int tile = blockInfo->mFaces[face];
    if (!blockInfo->mIsFlat || (tile == 0) || ((face != eBlockFace_W) && (face != eBlockFace_N)))
        return false;

    const GameCityInfo* cityInfo = gCarnageGame.GetCurrentCity();
    return !cityInfo || !cxx::contains(cityInfo->mProjectilePassTiles, tile);
}

bool GameMapManager::IsBlockFaceInRotatedBox(const glm::ivec3& block, eBlockFace face, const glm::vec2 (&corners)[4])
{
    const bool isWestEast = (face == eBlockFace_W) || (face == eBlockFace_E);
    const glm::vec2 halfFace = isWestEast ? glm::vec2(0.0f, 0.5f) : glm::vec2(0.5f, 0.0f);
    const glm::vec2 faceStart (block.x + (face == eBlockFace_E), block.y + (face == eBlockFace_S));
    return cxx::is_box_overlapping(corners, Convert::MapUnitsToMeters(faceStart + halfFace), Convert::MapUnitsToMeters(halfFace));
}

bool GameMapManager::IsFenceInBox(const glm::vec2& center, const glm::vec2& extents, int layer) const
{
    if ((layer < 0) || (layer >= MAP_LAYERS_COUNT))
        return false;

    const glm::vec2 boxMin = Convert::MetersToMapUnits(center - extents);
    const glm::vec2 boxMax = Convert::MetersToMapUnits(center + extents);
    const glm::ivec2 blockMin = glm::max(glm::ivec2(glm::floor(boxMin)) - 1, 0);
    const glm::ivec2 blockMax = glm::min(glm::ivec2(glm::floor(boxMax)), MAP_DIMENSIONS - 1);
    for (int y = blockMin.y; y <= blockMax.y; ++y)
    {
        for (int x = blockMin.x; x <= blockMax.x; ++x)
        {
            const MapBlockInfo* blockData = GetBlockInfo(x, y, layer);
            if (!blockData->mIsFlat)
                continue;

            // fences are on west and north faces only
            for (eBlockFace face: {eBlockFace_W, eBlockFace_N})
            {
                if (IsBlockFaceInBox(x, y, face, boxMin, boxMax) && IsFenceTile(blockData->mFaces[face]))
                    return true;
            }
        }
    }
    return false;
}

bool GameMapManager::IsSlopeSideInBox(const glm::vec2& center, const glm::vec2& extents, int layer, bool canUseSteepSlopes) const
{
    if ((layer < 0) || (layer >= MAP_LAYERS_COUNT))
        return false;

    const glm::vec2 boxMin = Convert::MetersToMapUnits(center - extents);
    const glm::vec2 boxMax = Convert::MetersToMapUnits(center + extents);
    const glm::ivec2 blockMin = glm::max(glm::ivec2(glm::floor(boxMin)) - 1, 0);
    const glm::ivec2 blockMax = glm::min(glm::ivec2(glm::floor(boxMax)), MAP_DIMENSIONS - 1);
    for (int y = blockMin.y; y <= blockMax.y; ++y)
    {
        for (int x = blockMin.x; x <= blockMax.x; ++x)
        {
            const MapBlockInfo* blockData = GetBlockInfo(x, y, layer);
            if ((blockData->mSlopeType == 0) || (blockData->mGroundType == eGroundType_Air))
                continue;

            for (eBlockFace face: {eBlockFace_W, eBlockFace_E, eBlockFace_N, eBlockFace_S})
            {
                if (!IsBlockFaceInBox(x, y, face, boxMin, boxMax))
                    continue;

                // side between two slope blocks is open
                const int neighbourX = x + (face == eBlockFace_E) - (face == eBlockFace_W);
                const int neighbourY = y + (face == eBlockFace_S) - (face == eBlockFace_N);
                if ((neighbourX < 0) || (neighbourX >= MAP_DIMENSIONS) || (neighbourY < 0) || (neighbourY >= MAP_DIMENSIONS))
                    continue;

                if (GetBlockInfo(neighbourX, neighbourY, layer)->mSlopeType != 0)
                    continue;

                if (!IsSlopeSideOpen(blockData->mSlopeType, face, canUseSteepSlopes, false))
                    return true;
            }
        }
    }
    return false;
}

bool GameMapManager::IsBuildingInBox(const glm::vec2& center, const glm::vec2& extents, int layer) const
{
    if (layer >= MAP_LAYERS_COUNT) // on roof of highest building
        return false;

    for (const glm::vec2& corner: {glm::vec2(-1, -1), glm::vec2(1, -1), glm::vec2(1, 1), glm::vec2(-1, 1)})
    {
        if (GetBlockInfo(Convert::MetersToMapUnits(center + corner * extents), layer)->mGroundType == eGroundType_Building)
            return true;
    }
    return false;
}

bool GameMapManager::IsUnderRoof(const glm::vec3& position) const
{
    glm::ivec3 blockPosition = Convert::MetersToMapUnits(position);
    if (blockPosition.y >= MAP_LAYERS_COUNT)
        return false;

    // solid block at position also counts, but slope does not
    const MapBlockInfo* blockInfo = GetBlockInfo(blockPosition.x, blockPosition.z, blockPosition.y);
    if (blockInfo->mFaces[eBlockFace_Lid] && !blockInfo->mIsFlat && (blockInfo->mSlopeType == 0))
        return true;

    for (int layer = blockPosition.y + 1; layer < MAP_LAYERS_COUNT; ++layer)
    {
        blockInfo = GetBlockInfo(blockPosition.x, blockPosition.z, layer);
        if (blockInfo->mFaces[eBlockFace_Lid] && !blockInfo->mIsFlat)
            return true;
    }
    return false;
}

const DistrictInfo* GameMapManager::GetDistrictAtPosition2(const glm::vec2& position) const
{
    glm::ivec2 blockPosition = Convert::MetersToMapUnits(position);

    return GetDistrict(blockPosition.x, blockPosition.y);
}

const DistrictInfo* GameMapManager::GetDistrict(int coordx, int coordy) const
{
    const Point point (coordx, coordy);
    for (const DistrictInfo& currDistrict: mDistricts)
    {
        if (currDistrict.mArea.PointWithin(point))
            return &currDistrict;
    }
    return nullptr;
}

// @returns 'c' for middle part, 0 if size is small
static char GetDistrictPart(int offset, int size, char firstPart, char lastPart)
{
    const int MinSizeOfTwoParts = 7; // map blocks
    const int MinSizeOfThreeParts = 13;

    if (size < MinSizeOfTwoParts)
        return 0;

    if (size < MinSizeOfThreeParts)
        return (offset < size / 2) ? firstPart : lastPart;

    if (offset < size / 3)
        return firstPart;

    return (offset < size * 2 / 3) ? 'c' : lastPart;
}

std::string GameMapManager::GetDistrictSide(const DistrictInfo& district, const glm::vec2& position) const
{
    const glm::ivec2 blockPosition = Convert::MetersToMapUnits(position);
    const char partY = GetDistrictPart(blockPosition.y - district.mArea.y, district.mArea.h, 'n', 's');
    const char partX = GetDistrictPart(blockPosition.x - district.mArea.x, district.mArea.w, 'w', 'e');

    std::string side;
    for (char part: {partY, partX})
    {
        if (part && (part != 'c'))
        {
            side += part;
        }
    }
    if (side.empty() && (partX || partY))
    {
        side = "c";
    }
    return side;
}

float GameMapManager::GetHeightAtPosition(const glm::vec3& position, bool excludeWater) const
{
    glm::ivec3 mapBlock = Convert::MetersToMapUnits(position);
    return GetGroundHeight(glm::vec2(position.x, position.z), mapBlock.y, excludeWater);
}

float GameMapManager::GetGroundHeight(const glm::vec2& position, int layer, bool excludeWater) const
{
    glm::vec2 mapPosition = Convert::MetersToMapUnits(position);
    glm::ivec2 mapBlock = mapPosition;

    const int searchLayer = std::max(layer, 1);
    layer = std::min(searchLayer, MAP_LAYERS_COUNT - 1);
    for (; layer > 1; --layer)
    {
        const MapBlockInfo* blockData = GetBlockInfo(mapBlock, layer);
        if (blockData->mGroundType != eGroundType_Air && (blockData->mGroundType != eGroundType_Water || !excludeWater))
            break;
    }

    const MapBlockInfo* blockData = GetBlockInfo(mapBlock, layer);
    if (blockData->mSlopeType == 0)
    {
        if ((blockData->mGroundType == eGroundType_Building) && (layer < searchLayer))
        {
            ++layer; // search starts above building, its roof is one block higher
        }
        // flat ground is 1 pixel above block
        return Convert::MapUnitsToMeters(layer + Convert::PixelsToMapUnits(1));
    }

    glm::vec2 positionInBlock = mapPosition - glm::vec2(mapBlock);
    float slopeHeight = GameMapHelpers::GetSlopeHeight(blockData->mSlopeType, positionInBlock.x, positionInBlock.y);
    return Convert::MapUnitsToMeters(layer + slopeHeight);
}

bool GameMapManager::TraceSegment2D(const glm::vec2& origin, const glm::vec2& destination, float height, glm::vec2& outPoint)
{
    glm::ivec2 mapcoord_start = origin;
    glm::ivec2 mapcoord_end = destination;

    int mapcoord_z = (int) height;

    if (GetBlockInfo(mapcoord_start, mapcoord_z)->mGroundType == eGroundType_Building)
    {
        outPoint = origin;
        return true;
    }

    glm::vec2 direction = glm::normalize(destination - origin);

    // find all cells intersecting with line

    float posX = origin.x;
    float posY = origin.y;

    glm::ivec2 mapcoord_curr = mapcoord_start;

    float sideDistX;
    float sideDistY;

    //length of ray from one x or y-side to next x or y-side
    float deltaDistX = std::abs(1.0f / direction.x);
    float deltaDistY = std::abs(1.0f / direction.y);

    //what direction to step in x or y-direction (either +1 or -1)
    int stepX;
    int stepY;

    int side; //was a NS or a EW wall hit?

    //calculate step and initial sideDist
    if (direction.x < 0.0f)
    {
        stepX = -1;
        sideDistX = (posX - mapcoord_curr.x) * deltaDistX;
    }
    else
    {
        stepX = 1;
        sideDistX = (mapcoord_curr.x + 1.0f - posX) * deltaDistX;
    }

    if (direction.y < 0.0f)
    {
        stepY = -1;
        sideDistY = (posY - mapcoord_curr.y) * deltaDistY;
    }
    else
    {
        stepY = 1;
        sideDistY = (mapcoord_curr.y + 1.0f - posY) * deltaDistY;
    }

    //perform DDA
    const int MaxSteps = 16;
    for (int istep = 0; ; ++istep)
    {
        if ((istep == MaxSteps) || (mapcoord_curr == mapcoord_end))
            return false;

        //jump to next map square, OR in x-direction, OR in y-direction
        if (sideDistX < sideDistY)
        {
            sideDistX += deltaDistX;
            mapcoord_curr.x += stepX;
            side = 0;
        }
        else
        {
            sideDistY += deltaDistY;
            mapcoord_curr.y += stepY;
            side = 1;
        }

        // detect hit
        const MapBlockInfo* blockData = GetBlockInfo(mapcoord_curr, mapcoord_z);
        if (blockData->mGroundType == eGroundType_Building)
        {
            float perpWallDist;
            if (side == 0) perpWallDist = (mapcoord_curr.x - posX + (1 - stepX) / 2) / direction.x;
            else           perpWallDist = (mapcoord_curr.y - posY + (1 - stepY) / 2) / direction.y;

            outPoint = (origin + direction * perpWallDist);
            return true;
        }
    }
}

bool GameMapManager::ReadStartupObjects(std::istream& file, int dataSize)
{
    const unsigned int RecordSize = 14;
    debug_assert(dataSize % RecordSize == 0);

    int numRecords = dataSize / RecordSize;

    mStartupObjects.resize(numRecords);
    for (StartupObjectPosStruct& currRecord: mStartupObjects)
    {
        READ_I16(file, currRecord.mX);
        READ_I16(file, currRecord.mY);
        READ_I16(file, currRecord.mZ);

        READ_I8(file, currRecord.mType);
        READ_I8(file, currRecord.mRemap);

        READ_I16(file, currRecord.mRotation);
        READ_I16(file, currRecord.mPitch);
        READ_I16(file, currRecord.mRoll);
    }

    // remove duplicates, objects list contains a number of identical car records for some reason
    // keep file order, it sets draw order of objects at same height
    std::set<StartupObjectPosStruct> seenObjects;
    std::vector<StartupObjectPosStruct> uniqueObjects;
    for (const StartupObjectPosStruct& currRecord: mStartupObjects)
    {
        if (seenObjects.insert(currRecord).second)
        {
            uniqueObjects.push_back(currRecord);
        }
    }
    mStartupObjects.swap(uniqueObjects);
    return true;
}

bool GameMapManager::ReadRoutes(std::istream& file, int dataSize)
{
    const int PoliceRouteType = 255;
    const int UnknownRouteType = 254;

    std::vector<unsigned char> routesData(dataSize);
    if (!file.read((char*) routesData.data(), dataSize))
        return false;

    for (int offset = 0; offset + 2 <= dataSize; )
    {
        const int pointsCount = routesData[offset];
        const int routeType = routesData[offset + 1];
        const unsigned char* point = routesData.data() + offset + 2;
        offset += 2 + pointsCount * 3;
        if ((routeType == UnknownRouteType) || (offset > dataSize))
            continue;

        std::vector<glm::ivec3> route;
        for (int ipoint = 0; ipoint < pointsCount; ++ipoint, point += 3)
        {
            const glm::ivec3 mapBlock (point[0], point[1], INVERT_MAP_LAYER(point[2]));
            const bool isRepeated = !route.empty() && (route.back() == mapBlock);
            if ((mapBlock.x > 0) && !isRepeated) // last point is empty
            {
                route.push_back(mapBlock);
            }
        }
        if (route.empty())
            continue;

        if (routeType == PoliceRouteType)
        {
            mPoliceRoutes.push_back(route);
        }
        else
        {
            mRoadblocks.resize(std::max((int) mRoadblocks.size(), routeType + 1));
            mRoadblocks[routeType] = route;
        }
    }
    return true;
}

bool GameMapManager::ReadServiceBaseLocations(std::ifstream& file)
{
    struct LocationData
    {
        unsigned char x;
        unsigned char y;
        unsigned char z;
    };
    const int LocationDataSize = sizeof(LocationData);
    const int MaxLocations = 6;

    struct AllLocationData
    {
        LocationData police[MaxLocations];
        LocationData hospitals[MaxLocations];
        LocationData unused1[MaxLocations];
        LocationData unused2[MaxLocations];
        LocationData fireStations[MaxLocations];
        LocationData unused3[MaxLocations];
    };
    AllLocationData locations;

    const int DataSize = sizeof(locations);
    static_assert(DataSize == (MaxLocations * 6 * LocationDataSize), "Invalid locations data size");

    if (!file.read((char*)&locations, DataSize))
    {
        debug_assert(false);
        return false;
    }

    // police stations
    for (int i = 0; i < MaxLocations; ++i)
    {   
        if ((locations.police[i].x) || (locations.police[i].y) || (locations.police[i].z))
        {
            mAccidentServicesBases[eAccidentServise_PoliceStation].push_back({
                locations.police[i].x, 
                INVERT_MAP_LAYER(locations.police[i].z), 
                locations.police[i].y});
        }
    }

    // hospitals
    for (int i = 0; i < MaxLocations; ++i)
    {
        if ((locations.hospitals[i].x) || (locations.hospitals[i].y) || (locations.hospitals[i].z))
        {
            mAccidentServicesBases[eAccidentServise_Hospital].push_back({
                locations.hospitals[i].x, 
                INVERT_MAP_LAYER(locations.hospitals[i].z), 
                locations.hospitals[i].y});
        }
    }

    // fire stations
    for (int i = 0; i < MaxLocations; ++i)
    {
        if ((locations.fireStations[i].x) || (locations.fireStations[i].y) || (locations.fireStations[i].z))
        {
            mAccidentServicesBases[eAccidentServise_FireStation].push_back({
                locations.fireStations[i].x, 
                INVERT_MAP_LAYER(locations.fireStations[i].z), 
                locations.fireStations[i].y});
        }
    }

    return true;
}

bool GameMapManager::ReadNavData(std::ifstream& file, int dataSize)
{
    struct nav_data_struct
    {
        unsigned char x, y;
        unsigned char w, h;
        unsigned char sam;
        char name[30];
    };
    const int NavDataStructSize = sizeof(nav_data_struct);

    mDistricts.clear();

    int sectorsCount = dataSize / NavDataStructSize;
    debug_assert((dataSize % NavDataStructSize) == 0);

    nav_data_struct navDataStruct;
    for (int i = 0; i < sectorsCount; ++i)
    {
        if (!cxx::read_from_stream(file, navDataStruct))
        {
            debug_assert(false);
            return false;
        }

        if (navDataStruct.w == 0 || navDataStruct.h == 0)
            continue;

        // area of whole city is not a district
        const int CityAreaMinSize = MAP_DIMENSIONS - 4;
        if (navDataStruct.w > CityAreaMinSize && navDataStruct.h > CityAreaMinSize)
            continue;

        mDistricts.emplace_back();
        DistrictInfo& navSector = mDistricts.back();
        navSector.mArea.x = navDataStruct.x;
        navSector.mArea.y = navDataStruct.y;
        navSector.mArea.w = navDataStruct.w;
        navSector.mArea.h = navDataStruct.h;
        navSector.mSampleIndex = navDataStruct.sam;
        navSector.mDebugName = navDataStruct.name;
    }

    // sort by size
    std::sort(mDistricts.begin(), mDistricts.end(),
        [](const DistrictInfo& lhs, const DistrictInfo& rhs)
        {
            if (lhs.mArea.w != rhs.mArea.w)
                return (lhs.mArea.w < rhs.mArea.w);

            return (lhs.mArea.h < rhs.mArea.h);
        });
    return true;
}

std::string GameMapManager::GetStyleFileName(int styleNumber) const
{
    if (gCvarGameVersion.mValue == eGtaGameVersion_MissionPack2_London61)
    {
        std::string styleName = cxx::va("Sty%03d.g24", styleNumber);
        return styleName;
    }

    if (gCvarGameVersion.mValue == eGtaGameVersion_MissionPack1_London69)
    {
        std::string styleName = cxx::va("Style%03d.g24", styleNumber);
        return styleName;
    }

    debug_assert((gCvarGameVersion.mValue == eGtaGameVersion_Demo) || (gCvarGameVersion.mValue == eGtaGameVersion_Full));
    
    std::string styleName = cxx::va("STYLE%03d.G24", styleNumber);
    return styleName;
}
