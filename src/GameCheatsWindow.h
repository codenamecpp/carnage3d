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

public:
    GameCheatsWindow();

private:
    // process window state
    // @param deltaTime: Time since last frame
    void DoUI(ImGuiIO& imguiContext) override;

    void CreateCarNearby(VehicleInfo* carStyle, Pedestrian* pedestrian);
};

extern GameCheatsWindow gGameCheatsWindow;