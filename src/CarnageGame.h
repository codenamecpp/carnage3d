#pragma once

#include "GameMapManager.h"
#include "GameObjectsManager.h"
#include "HumanPlayer.h"
#include "GameplayGamestate.h"
#include "MainMenuGamestate.h"

// top level game application controller
class CarnageGame final: public InputEventsHandler
{
    friend class GameplayGamestate;
    friend class MainMenuGamestate;

public:
    cxx::randomizer mGameRand;

    // readonly
    GenericGamestate* mCurrentGamestate = nullptr;
    HumanPlayer* mHumanPlayers[GAME_MAX_PLAYERS];

public:
    // one time init/deinit
    bool Initialize();
    void Deinit();

    // Common processing
    void UpdateFrame();

    // override InputEventsHandler
    void InputEvent(KeyInputEvent& inputEvent) override;
    void InputEvent(MouseButtonInputEvent& inputEvent) override;
    void InputEvent(MouseMovedInputEvent& inputEvent) override;
    void InputEvent(MouseScrollInputEvent& inputEvent) override;
    void InputEvent(KeyCharEvent& inputEvent) override;
    void InputEvent(GamepadInputEvent& inputEvent) override;
    void InputEventLost() override;

    // Current game state
    bool IsFrontendState() const;
    bool IsGameplayState() const;

    // Initialize player data
    void SetupHumanPlayer(int playerIndex, Pedestrian* pedestrian);
    void DeleteHumanPlayer(int playerIndex);

    // Lay out the player view areas and HUD for the current screen resolution
    void LayoutPlayerViewAreas();
    // Set up the screen layout for the start of a scenario
    void SetupScreenLayout();

    // Get index or human player in players list
    // @returns -1 on error
    int GetHumanPlayerIndex(Pedestrian* pedestrian) const;
    int GetHumanPlayersCount() const;

private:
    bool SetInputActionsFromConfig();
    bool DetectGameVersion();

    std::string GetTextsLanguageFileName(const std::string& languageID) const;

    bool StartScenario(const std::string& mapName);
    void ShutdownCurrentScenario();

    void ChangeGamestate(GenericGamestate* gamestate);

    void ProcessDebugCvars();

private:
    GameplayGamestate mGameplayGamestate;
    MainMenuGamestate mFrontendGamestate;
    Point mScreenLayoutResolution { 0, 0 }; // screen resolution the player view areas were laid out for
};

extern CarnageGame gCarnageGame;