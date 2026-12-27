#pragma once

#include "GameDefs.h"

// Junctions with traffic lights, built from the traffic light blocks of the map
class TrafficLightsManager final: public cxx::noncopyable
{
public:
    void EnterWorld();
    void ClearWorld();
    void UpdateFrame();

    enum eLightColor
    {
        eLightColor_Red,
        eLightColor_Yellow,
        eLightColor_Flash, // yellow and off in turn
        eLightColor_Green,
    };

    // Get junction and light color at map block, returns false when there are no lights
    bool GetLight(int mapx, int mapy, int& junction, eLightColor& color) const;

    // Set all lights of junction at map block to red for short time, usual cycle continues after it
    void StopJunction(int mapx, int mapy);

private:
    // direction of line of light blocks
    enum eLineDirection
    {
        eLineDirection_Up, // y - 1
        eLineDirection_Down, // y + 1
        eLineDirection_Right, // x + 1
        eLineDirection_Left, // x - 1
    };

    // junction shape, by sides that have light lines
    enum eJunctionShape
    {
        eJunctionShape_Cross,
        eJunctionShape_NoBottom,
        eJunctionShape_NoTop,
        eJunctionShape_NoRight,
        eJunctionShape_NoLeft,
        eJunctionShape_TopLeft,
        eJunctionShape_TopRight,
        eJunctionShape_BottomLeft,
        eJunctionShape_BottomRight,
        eJunctionShape_VerticalLines,
        eJunctionShape_HorizontalLines,
    };

    // side of junction where light line is
    enum eLightSide
    {
        eLightSide_Top,
        eLightSide_Bottom,
        eLightSide_Left,
        eLightSide_Right,
    };

    struct LightPhase
    {
        eLightColor mColor;
        int mUpdates;
    };
    static const LightPhase Phases[];

    // line of light blocks
    struct JunctionArm
    {
        eLineDirection mDirection = eLineDirection_Up;
        bool mHasLaneChange = false;
        glm::ivec3 mRoadStart = glm::ivec3(0); // first road block
        glm::ivec3 mLaneChange = glm::ivec3(0); // last road block where lane direction changes
        glm::ivec3 mRoadEnd = glm::ivec3(0); // first block after road

        // Move light blocks one block back on axis
        void MoveBack(int axis)
        {
            --mRoadStart[axis];
            --mLaneChange[axis];
        }

        // Move first road block to last road block on axis and lane change block one block back
        void MoveToRoadEnd(int axis)
        {
            mRoadStart[axis] = mRoadEnd[axis] - 1;
            --mLaneChange[axis];
        }
    };

    struct TrafficLight
    {
        int mPhase = 0;
        int mPhaseUpdates = 0;
        int mStopUpdates = 0; // light is red until this gets to 0
        int mJunction = 0;
        bool mIsCycling = false; // false: light stays green, junction has one line
        Decoration* mLight = nullptr;
    };

    void BuildJunctions();
    void AddJunction(const glm::ivec2& startBlock);
    void CreateLight(const glm::ivec3& lightBlock, eLightSide side, bool isCycling);
    void UpdateLights();

    // Add light lines next to block to junction, then continue from end of each line
    // @returns Number of lines next to block
    int FloodJunction(const glm::ivec2& mapBlock);

    // Add line of light blocks to junction
    // @returns Number of blocks in line
    int AddArm(eLineDirection direction, const glm::ivec2& startBlock);

    static glm::ivec2 GetLineStep(eLineDirection direction);

    // Get top map layer with traffic light block, or -1
    int GetLightLayer(int mapx, int mapy) const;
    bool IsJunctionBlock(int mapx, int mapy) const;
    int GetSpriteFrame(eLightColor color) const;

    static eLightColor GetColor(const TrafficLight& light);

private:
    std::vector<TrafficLight> mLights;
    std::vector<JunctionArm> mArms; // of junction being built
    std::vector<int> mBlockLights; // light index for each junction block, or -1
    int mJunctionsCount = 0;
    int mLastPattern = 0;
    int mUpdateTicks = 0;
    bool mIsFlashOn = false;
    GameTicksCounter mTicks;
};

extern TrafficLightsManager gTrafficLights;
