#pragma once

#include "GameDefs.h"
#include "StyleData.h"

// this class manages GTA map and style data which get loaded from CMP/G24-files
class GameMapManager final: public cxx::noncopyable
{
public:
    // readonly
    StyleData mStyleData;

    std::vector<StartupObjectPosStruct> mStartupObjects;
    std::vector<std::vector<glm::ivec3>> mPoliceRoutes; // map blocks of police patrols
    std::vector<std::vector<glm::ivec3>> mRoadblocks; // first map blocks of roads that police closes around junction

    // audio bank and style numbers
    int mStyleFileNumber = 0;
    int mAudioFileNumber = 0;

public:
    // load map data from specific file, returns false on error
    // @param filename: Target file name
    // @param styleNumber: Style file number, 0 to use the style number from map header
    bool LoadFromFile(const std::string& filename, int styleNumber);

    // free currently loaded map data
    void Cleanup();

    // test whether city scape data was loaded, including style data
    bool IsLoaded() const;

    // get map block info at specific location
    // note that location coords should never exceed MAP_DIMENSIONS for x,y and MAP_LAYERS_COUNT for layer
    // @param coordx, coordy, layer: Block location
    const MapBlockInfo* GetBlockInfo(int coordx, int coordy, int layer) const;
    const MapBlockInfo* GetBlockInfo(const glm::ivec2& block, int layer) const { return GetBlockInfo(block.x, block.y, layer); }
    const MapBlockInfo* GetBlockInfo(const glm::ivec3& block) const { return GetBlockInfo(block.x, block.y, block.z); }

    // @param position: Current position on map, meters
    const MapBlockInfo* GetBlockAtPosition(const glm::vec3& position) const;
    static int GetLayerAtPosition(const glm::vec3& position);
    // @returns number of blocks on x and y axis of map
    static glm::ivec2 GetBlockDistance(const glm::vec3& positionA, const glm::vec3& positionB);

    // Get navigation data sector at specific map point
    // @param position: Current position on map, meters
    // @returns null if there is no district
    const DistrictInfo* GetDistrictAtPosition2(const glm::vec2& position) const;
    const DistrictInfo* GetDistrict(int coordx, int coordy) const;

    // Get side of district where position is, meters
    // @returns Text ID: n, s, e, w, ne, nw, se, sw or c, empty if district is small
    std::string GetDistrictSide(const DistrictInfo& district, const glm::vec2& position) const;

    // Get real height at specified map point
    // @param position: Current position on map, meters
    float GetHeightAtPosition(const glm::vec3& position, bool excludeWater = true) const;

    // Get first ground at or below map layer, as in original game
    // @param position: Point on map, meters
    // @param layer: Map layer where search starts
    float GetGroundHeight(const glm::vec2& position, int layer, bool excludeWater) const;

    // Whether position is inside solid block or under solid block lid
    // @param position: Current position on map, meters
    bool IsUnderRoof(const glm::vec3& position) const;

    // Get map blocks (x, y and layer) of service bases, nearest to position is first
    std::vector<glm::ivec3> GetServiceBases(eAccidentServise service, const glm::vec3& position) const;

    // @param block: Block location, x, y and layer
    static bool IsInsideMap(const glm::ivec3& block);

    // Whether positions are in the same cell when map is divided into square cells
    // @param positionA, positionB: Points on map, meters
    // @param cellSize: Side of cell, blocks
    static bool IsSameMapCell(const glm::vec3& positionA, const glm::vec3& positionB, int cellSize);

    // Whether block is inside map and pedestrians can walk on it
    // @param coordx, coordy, layer: Block location
    bool IsWalkableBlock(int coordx, int coordy, int layer) const;

    // Whether block has no ground, slope or road direction
    // @param coordx, coordy, layer: Block location
    bool IsEmptyBlock(int coordx, int coordy, int layer) const;

    // Whether ground type of block at position is water
    // @param position: Current position on map, meters
    bool IsWaterAtPosition(const glm::vec3& position) const;

    // Change block while game runs, map mesh and collision shape need update after this
    // @param blockType: Type bits as in map file
    void ChangeBlockType(const glm::ivec3& block, int blockType);
    void ChangeBlockFace(const glm::ivec3& block, eBlockFace face, int tile);

    // Put closed door to block, it gets its own side tile
    // @param floorTile: Lid tile for floor at door, 0 to not change floor
    // @returns side tile of door or 0 on error
    int AddDoor(const glm::ivec3& block, eBlockFace face, int floorTile);
    void SetDoorOpen(int doorTile, bool isOpen);
    int GetDoorsCount() const { return (int) mOpenDoors.size(); }

    // Closed doors are fences too
    bool IsFenceTile(int tile) const;

    // Whether fence on block face stops projectiles
    // @param block: Block location, x, y and layer
    bool IsProjectileFence(const glm::ivec3& block, eBlockFace face) const;

    // Whether block face touches box
    // @param corners: Corners of rotated box, clockwise, meters
    static bool IsBlockFaceInRotatedBox(const glm::ivec3& block, eBlockFace face, const glm::vec2 (&corners)[4]);

    // Whether fence on block face is in box, posts are ignored
    // @param center, extents: Box, meters
    // @param layer: Map layer of box
    bool IsFenceInBox(const glm::vec2& center, const glm::vec2& extents, int layer) const;

    // Whether closed side of slope block is in box
    // @param center, extents: Box, meters
    // @param layer: Map layer of box
    // @param canUseSteepSlopes: Pedestrians and motorcycles can use steep slopes (usually stairs)
    bool IsSlopeSideInBox(const glm::vec2& center, const glm::vec2& extents, int layer, bool canUseSteepSlopes) const;

    // Whether corner of box is in building block
    // @param center, extents: Box, meters
    // @param layer: Map layer of box
    bool IsBuildingInBox(const glm::vec2& center, const glm::vec2& extents, int layer) const;

    // Whether object can go through side of slope block
    // @param canUseSteepSlopes: Pedestrians and motorcycles can use steep slopes (usually stairs)
    // @param isAcrossLayers: Object corners are on two map layers
    static bool IsSlopeSideOpen(int slopeType, eBlockFace face, bool canUseSteepSlopes, bool isAcrossLayers);

    // Whether block face is wall at high end of slope
    // @param block: Block location, x, y and layer
    bool IsSlopeEnd(const glm::ivec3& block, eBlockFace face) const;

    // get intersection with solid blocks on specific map layer, ignores slopes
    // @param origin: Start position
    // @param destination: End position
    // @param height: Z coord which is map layer
    // @param outPoint: Intersection point
    // @returns true if intersection detected or false otherwise
    bool TraceSegment2D(const glm::vec2& origin, const glm::vec2& destination, float height, glm::vec2& outPoint);

private:
    MapBlockInfo& GetBlock(int coordx, int coordy, int layer) { return const_cast<MapBlockInfo&>(*GetBlockInfo(coordx, coordy, layer)); }

    // Reading map data internals
    // @param file: Source stream
    bool ReadCompressedMapData(std::istream& file, int columnLength, int blockLength);
    bool ReadStartupObjects(std::istream& file, int dataSize);
    bool ReadRoutes(std::istream& file, int dataSize);
    bool ReadServiceBaseLocations(std::ifstream& file);
    bool ReadNavData(std::ifstream& file, int dataSize);

    std::string GetStyleFileName(int styleNumber) const;

private:
    MapBlockInfo mMapTiles[MAP_LAYERS_COUNT][MAP_DIMENSIONS][MAP_DIMENSIONS]; // z, y, x
    int mBaseTilesData[MAP_DIMENSIONS][MAP_DIMENSIONS]; // y x

    // accident service base locations
    std::vector<glm::ivec3> mAccidentServicesBases[eAccidentServise_COUNT];

    std::vector<DistrictInfo> mDistricts;

    std::vector<bool> mOpenDoors; // side tiles of doors go after side tiles of style
};

extern GameMapManager gGameMap;