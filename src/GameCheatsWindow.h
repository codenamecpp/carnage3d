#pragma once

#include "DebugWindow.h"

class GameCheatsWindow: public DebugWindow
{
public:
    bool mEnableMapCollisions;
    bool mEnableGravity;
    bool mEnableFenceCollisions;
    bool mEnableObjectCollisions;
    bool mEnableBikeFall;
    bool mEnableBlocksAnimation;
    bool mEnableDebugDraw;
    bool mEnableDrawDecorations;
    bool mEnableDrawObstacles;
    bool mEnableDrawPedestrians;
    bool mEnableDrawVehicles;
    bool mEnableDrawCityMesh;
    bool mEnableDrawTrafficLanes;
    bool mEnableTrafficPedsGeneration;
    bool mEnableTrafficCarsGeneration;
    bool mEnableResprayCarColors;
    bool mEnablePolice;
    bool mEnableInvinciblePlayer;

public:
    GameCheatsWindow();

private:
    // process window state
    // @param deltaTime: Time since last frame
    void DoUI(ImGuiIO& imguiContext) override;

    void CreateCarNearby(VehicleInfo* carStyle, Pedestrian* pedestrian);
    void CreatePowerupNearby(ePowerupType powerupType, int amount, bool isInCrate, Pedestrian* pedestrian);

    // Find near walkable block that has no cars or objects, block at position is not used
    // @param outPosition: Ground position at center of block, meters
    // @returns false if not found
    bool FindFreeBlockNearby(const glm::vec3& position, glm::vec3& outPosition) const;
};

extern GameCheatsWindow gGameCheatsWindow;