#include "stdafx.h"
#include "GameplayGamestate.h"
#include "GameObjectHelpers.h"
#include "CarnageGame.h"
#include "Pedestrian.h"
#include "TimeManager.h"
#include "SpriteManager.h"
#include "PhysicsManager.h"
#include "WeatherManager.h"
#include "ParticleEffectsManager.h"
#include "TrafficManager.h"
#include "TrafficLights.h"
#include "Trains.h"
#include "AiManager.h"
#include "PoliceManager.h"
#include "AmbulanceManager.h"
#include "FireTruckManager.h"

void GameplayGamestate::OnGamestateEnter()
{
    // todo
}

void GameplayGamestate::OnGamestateLeave()
{
    gCarnageGame.SetPaused(false);
}

void GameplayGamestate::OnGamestateFrame()
{
    if (gCarnageGame.IsPaused())
        return;

    float deltaTime = gTimeManager.mGameFrameDelta;
    gCarnageGame.ProcessDebugCvars();
    // advance game state
    gSpriteManager.UpdateBlocksAnimations(deltaTime);
    gPhysics.UpdateFrame();
    gGameObjectsManager.UpdateFrame();
    gCarnageGame.mMission.UpdateFrame();
    gWeatherManager.UpdateFrame();
    gParticleManager.UpdateFrame();
    gTrafficManager.UpdateFrame();
    gTrains.UpdateFrame();
    gPolice.UpdateFrame();
    gAmbulances.UpdateFrame();
    gFireTrucks.UpdateFrame();
    gTrafficLights.UpdateFrame();
    gAiManager.UpdateFrame();
}

void GameplayGamestate::OnGamestateInputEvent(KeyInputEvent& inputEvent)
{
    HUD& playerHUD = gCarnageGame.mHumanPlayers[0]->mHUD;
    if (inputEvent.HasPressed(eKeycode_ESCAPE))
    {
        inputEvent.SetConsumed();
        gCarnageGame.SetPaused(false);
        playerHUD.ShowQuitQuestion(!playerHUD.IsQuitQuestionVisible());
    }

    // game goes on until player confirms
    if (inputEvent.HasPressed(eKeycode_ENTER) && playerHUD.IsQuitQuestionVisible())
    {
        inputEvent.SetConsumed();
        gCarnageGame.RequestMissionQuit();
        return;
    }

    for (HumanPlayer* currPlayer: gCarnageGame.mHumanPlayers)
    {
        if (currPlayer)
        {
            currPlayer->InputEvent(inputEvent);
        }
    }
}

void GameplayGamestate::OnGamestateInputEvent(MouseButtonInputEvent& inputEvent)
{
    for (HumanPlayer* currPlayer: gCarnageGame.mHumanPlayers)
    {
        if (currPlayer)
        {
            currPlayer->InputEvent(inputEvent);
        }
    }
}

void GameplayGamestate::OnGamestateInputEvent(MouseMovedInputEvent& inputEvent)
{
    for (HumanPlayer* currPlayer: gCarnageGame.mHumanPlayers)
    {
        if (currPlayer)
        {
            currPlayer->InputEvent(inputEvent);
        }
    }
}

void GameplayGamestate::OnGamestateInputEvent(MouseScrollInputEvent& inputEvent)
{
    for (HumanPlayer* currPlayer: gCarnageGame.mHumanPlayers)
    {
        if (currPlayer)
        {
            currPlayer->InputEvent(inputEvent);
        }
    }
}

void GameplayGamestate::OnGamestateInputEvent(KeyCharEvent& inputEvent)
{
    // do nothing
}

void GameplayGamestate::OnGamestateInputEvent(GamepadInputEvent& inputEvent)
{
    // quit question is on screen of first player, other players cannot answer it
    const HumanPlayer* firstPlayer = gCarnageGame.mHumanPlayers[0];
    const bool isFirstPlayer = (inputEvent.mGamepad == firstPlayer->mActionsMapping.mGamepadID);
    const eKeycode menuKeycode = isFirstPlayer ? inputEvent.GetMenuKeycode() : eKeycode_null;
    const bool isMenuButton = (menuKeycode != eKeycode_null);
    const bool isBackButton = (inputEvent.mButton == eGamepadButton_Back);
    if (!isMenuButton || !firstPlayer->mHUD.IsQuitQuestionVisible())
    {
        if (isMenuButton && !isBackButton && gCarnageGame.IsPaused())
        {
            gCarnageGame.SetPaused(false);
            inputEvent.SetConsumed();
            return;
        }

        for (HumanPlayer* currPlayer: gCarnageGame.mHumanPlayers)
        {
            if (currPlayer)
            {
                currPlayer->InputEvent(inputEvent);
            }
        }

        // back button can have an action in config
        if (!isMenuButton || !isBackButton || inputEvent.mConsumed)
            return;
    }

    KeyInputEvent keyEvent (menuKeycode, 0, 0, true);
    OnGamestateInputEvent(keyEvent);
    inputEvent.SetConsumed();
}

void GameplayGamestate::OnGamestateInputEventLost()
{
    for (HumanPlayer* currPlayer: gCarnageGame.mHumanPlayers)
    {
        if (currPlayer)
        {
            currPlayer->InputEventLost();
        }
    }
}
