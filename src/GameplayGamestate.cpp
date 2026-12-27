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
    gBroadcastEvents.UpdateFrame();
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

void GameplayGamestate::OnGamestateBroadcastEvent(const BroadcastEvent& broadcastEvent)
{
    if (broadcastEvent.mEventType == eBroadcastEvent_PedestrianDead)
    {
        Pedestrian* pedestrian = ToPedestrian(broadcastEvent.mSubject);
        if (pedestrian && pedestrian->IsHumanPlayerCharacter())
        {
            int playerIndex = gCarnageGame.GetHumanPlayerIndex(pedestrian);
            OnHumanPlayerDie(playerIndex);
        }

        const Pedestrian* attacker = broadcastEvent.mCharacter;
        HumanPlayer* player = pedestrian ? gCarnageGame.GetKillScorePlayer(pedestrian, attacker, pedestrian->mDeathReason) : nullptr;
        if (player)
        {
            player->OnKillPedestrian(pedestrian, attacker, pedestrian->mDeathReason);
        }
        return;
    }

    if (broadcastEvent.mEventType == eBroadcastEvent_StartDriveCar)
    {
        Pedestrian* pedestrian = broadcastEvent.mCharacter;
        if (pedestrian && pedestrian->IsHumanPlayerCharacter())
        {
            OnHumanPlayerStartDriveCar(pedestrian->GetHumanPlayer());
        }
        return;
    }
}

void GameplayGamestate::OnHumanPlayerDie(int playerIndex)
{
    debug_assert(playerIndex != -1);

    HumanPlayer* humanPlayer = gCarnageGame.mHumanPlayers[playerIndex];

    debug_assert(humanPlayer);
    debug_assert(humanPlayer->mCharacter);

    humanPlayer->mCharacter->StartGameObjectSound(ePedSfxChannelIndex_Voice, eSfxSampleType_Voice, SfxVoice_PlayerDies, SfxFlags_None);

    humanPlayer->LoseLife();
    humanPlayer->SetRespawnTimer();

    gConsole.LogMessage(eLogMessage_Info, "Player %d died (%s)", (playerIndex + 1), cxx::enum_to_string(humanPlayer->mCharacter->mDeathReason));

    humanPlayer->mHUD.ShowBigFontMessage(eHUDBigFontMessage_Wasted);
}

void GameplayGamestate::OnHumanPlayerStartDriveCar(HumanPlayer* humanPlayer)
{
    debug_assert(humanPlayer);
    debug_assert(humanPlayer->mCharacter);

    Vehicle* currentCar = humanPlayer->mCharacter->mCurrentCar;
    debug_assert(currentCar);
    if (currentCar)
    {
        eVehicleModel carModel = currentCar->mCarInfo->mModelID;
        humanPlayer->mHUD.ShowCarNameMessage(carModel);
    }   
}
