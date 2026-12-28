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
    if (inputEvent.mPressed && ((inputEvent.mButton == eGamepadButton_A) || (inputEvent.mButton == eGamepadButton_B)))
    {
        if (gCarnageGame.IsPaused())
        {
            gCarnageGame.SetPaused(false);
            inputEvent.SetConsumed();
            return;
        }

        HUD& playerHUD = gCarnageGame.mHumanPlayers[0]->mHUD;
        if (playerHUD.IsQuitQuestionVisible())
        {
            const eKeycode keycode = (inputEvent.mButton == eGamepadButton_A) ? eKeycode_ENTER : eKeycode_ESCAPE;
            KeyInputEvent keyEvent(keycode, 0, 0, true);
            OnGamestateInputEvent(keyEvent);
            inputEvent.SetConsumed();
            return;
        }
    }

    for (HumanPlayer* currPlayer: gCarnageGame.mHumanPlayers)
    {
        if (currPlayer)
        {
            currPlayer->InputEvent(inputEvent);
        }
    }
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
