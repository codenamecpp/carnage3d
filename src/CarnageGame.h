#pragma once

#include "GameMapManager.h"
#include "GameObjectsManager.h"
#include "HumanPlayer.h"
#include "GameplayGamestate.h"
#include "MainMenuGamestate.h"
#include "GameRequests.h"
#include "GameMission.h"
#include "HighScores.h"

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

    bool RequestMissionStart(std::string_view cityId, int missionSection);
    bool RequestMissionQuit(eMissionResult result = eMissionResult_Quit);
    void EndLevel(eMissionResult result) { mMission.EndLevel(result); }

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

    // Only one player can pause the game
    void SetPaused(bool isPaused);
    bool IsPaused() const { return mIsPaused; }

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

    // Get player that gets points for death of pedestrian, or null
    HumanPlayer* GetKillScorePlayer(const Pedestrian* pedestrian, const Pedestrian* attacker, ePedestrianDeathReason deathReason) const;

    // Whether position is on screen of any player
    // @param position: Position on map, meters
    // @param expandByHalfWidth: Make screen area larger by half of its width on each side
    bool IsWithinPlayerView(const glm::vec2& position, bool expandByHalfWidth) const;

    // cities and mission
    const auto& GetAllCities() const { return mCities; }

    const GameCityInfo* GetCurrentCity() const;
    const GameCityInfo* GetCity(std::string_view cityId) const;
    // @param missionSection: 0 for first mission of city
    const GameMissionInfo* GetMission(std::string_view cityId, int missionSection) const;
    const std::vector<GameMissionInfo>& GetCityMissions(const GameCityInfo& cityInfo) const;
    const GameMission& GetGameMission() const { return mMission; }
    // @returns map of the loaded mission, or map of the city when no mission is loaded
    const std::string& GetMapName(const GameCityInfo& cityInfo) const;
    const HighScores& GetHighScores() const { return mHighScores; }

    // playable characters
    const auto& GetAllPlayableCharacters() const { return mPlayableCharacters; }

    bool SetPlayableCharacterName(std::string_view characterId, std::string_view customName);
    bool ResetPlayableCharacterName(std::string_view characterId);
    // @returns false if this name is not a cheat
    bool EnableCheat(std::string_view characterName);
    const PlayableCharacterInfo* GetPlayableCharacter(std::string_view characterId) const;
    const PlayableCharacterInfo* GetCurrentPlayableCharacter() const;
    void SetCurrentPlayableCharacter(std::string_view characterId);

    // notifications
    void ScreenResolutionChanged();

private:
    bool SetInputActionsFromConfig();
    bool DetectGameVersion();

    std::string GetTextsLanguageFileName(const std::string& languageID) const;
    std::string GetMissionFileName() const;

    bool ReadCities(eGtaGameVersion gameVersion);
    bool ReadPlayers(eGtaGameVersion gameVersion);

    // current player and names of players
    void LoadPlayersConfig();
    void SavePlayersConfig() const;

    bool HasFrontendImplementation(eGtaGameVersion gameVersion) const;

    bool StartScenario(std::string_view cityId, int missionSection);
    void ShutdownCurrentScenario();

    void ChangeGamestate(GenericGamestate* gamestate);

    void ProcessDebugCvars();
    void ProcessPendingRequests();
    void ProcessRequest(const GameRequest_StartMission& request);
    void ProcessRequest(const GameRequest_QuitMission& request);

private:
    GameplayGamestate mGameplayGamestate;
    MainMenuGamestate mFrontendGamestate;
    
    bool mIsPaused = false;
    std::list<GameRequest> mRequestsQueue;
    GameMission mMission;

    // persistent data
    std::vector<GameCityInfo> mCities;
    std::vector<PlayableCharacterInfo> mPlayableCharacters;
    std::string mCurrentCharacterId = "p7";
    GameCheats mCheats;
    HighScores mHighScores;
};

extern CarnageGame gCarnageGame;