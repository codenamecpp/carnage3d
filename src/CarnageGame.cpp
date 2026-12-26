#include "stdafx.h"
#include "CarnageGame.h"
#include "RenderingManager.h"
#include "SpriteManager.h"
#include "ConsoleWindow.h"
#include "GameCheatsWindow.h"
#include "GuiManager.h"
#include "PhysicsManager.h"
#include "GameObjectHelpers.h"
#include "Pedestrian.h"
#include "TimeManager.h"
#include "TrafficManager.h"
#include "TrafficLights.h"
#include "Trains.h"
#include "PoliceManager.h"
#include "AmbulanceManager.h"
#include "FireTruckManager.h"
#include "AiManager.h"
#include "GameTextsManager.h"
#include "AudioManager.h"
#include "cvars.h"
#include "ParticleEffectsManager.h"
#include "WeatherManager.h"

//////////////////////////////////////////////////////////////////////////

static const char* InputsConfigPath = "config/inputs.json";
static const char* PlayersConfigPath = "config/players.json";

//////////////////////////////////////////////////////////////////////////
// cvars
//////////////////////////////////////////////////////////////////////////

CvarBoolean gCvarMouseAiming("mouse_aiming", false, "Enable mouse aiming", CvarFlags_Archive);

CvarString gCvarCity("g_city", "", "Current city name", CvarFlags_Init);
CvarString gCvarCurrentBaseDir("g_basedir", "", "Current gta data location", CvarFlags_Init);
CvarEnum<eGtaGameVersion> gCvarGameVersion("g_gamever", eGtaGameVersion_Unknown, "Current gta game version", CvarFlags_Init);
CvarString gCvarGameLanguage("g_gamelang", "en", "Current game language", CvarFlags_Init);
CvarInt gCvarNumPlayers("g_numplayers", 1, "Number of players in split screen mode", CvarFlags_Init);

// debug
CvarVoid gCvarDbgDumpSpriteDeltas("dbg_dumpSpriteDeltas", "Dump sprite deltas", CvarFlags_None);
CvarVoid gCvarDbgDumpBlockTextures("dbg_dumpBlocks", "Dump block textures", CvarFlags_None);
CvarVoid gCvarDbgDumpSprites("dbg_dumpSprites", "Dump all sprites", CvarFlags_None);
CvarVoid gCvarDbgDumpCarSprites("dbg_dumpCarSprites", "Dump car sprites", CvarFlags_None);

//////////////////////////////////////////////////////////////////////////

CarnageGame gCarnageGame;

//////////////////////////////////////////////////////////////////////////

bool CarnageGame::Initialize()
{
    debug_assert(mCurrentGamestate == nullptr);

    // init randomizer
    std::chrono::milliseconds ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch());
    mGameRand.set_seed((unsigned int) ms.count());

    gGameParams.SetToDefaults();
    if (!gGameParams.LoadScores())
    {
        gConsole.LogMessage(eLogMessage_Warning, "Fail to read scores, wanted points and shop prices");
    }

    if (!DetectGameVersion())
    {
        gConsole.LogMessage(eLogMessage_Debug, "Fail to detect game version");
    }

    if (!ReadCities(gCvarGameVersion.mValue))
    {
        gConsole.LogMessage(eLogMessage_Error, "Cannot load any playable cities");
        return false;
    }

    if (!ReadPlayers(gCvarGameVersion.mValue))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Fail to read player avatars");
    }
    mHighScores.Load();
    LoadPlayersConfig();

    ::memset(mHumanPlayers, 0, sizeof(mHumanPlayers));

    gGameCheatsWindow.mWindowShown = true; // show by default

    // init texts
    if (!gCvarGameLanguage.mValue.empty())
    {
        gConsole.LogMessage(eLogMessage_Debug, "Set game language: '%s'", gCvarGameLanguage.mValue.c_str());
    }

    std::string textsFilename = GetTextsLanguageFileName(gCvarGameLanguage.mValue);
    gConsole.LogMessage(eLogMessage_Debug, "Loading game texts from '%s'", textsFilename.c_str());

    gGameTexts.Initialize();
    if (!gGameTexts.LoadTexts(textsFilename))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Fail to load game texts for current language");
        gGameTexts.Deinit();
    }

    if (!gAudioManager.PreloadFrontendSounds())
    {
        cxx_assert(false);
    }

    // preinit gamestates
    mFrontendGamestate.OnGameInitialize();
    mGameplayGamestate.OnGameInitialize();

    const std::string autoloadCity = gCvarCity.mValue;
    gCvarCity.ClearModified();
    if (autoloadCity.empty())
    {
        if (HasFrontendImplementation(gCvarGameVersion.mValue))
        {
            ChangeGamestate(&mFrontendGamestate);
            return true;
        }
    }

    if (!StartScenario(autoloadCity, 0))
    {
        ShutdownCurrentScenario();
        gConsole.LogMessage(eLogMessage_Warning, "Fail to start game"); 
        return false;
    }
    return true;
}

void CarnageGame::Deinit()
{
    ShutdownCurrentScenario();
    debug_assert(mCurrentGamestate == nullptr);

    // finalize gamestates
    mGameplayGamestate.OnGameDeinit();
    mFrontendGamestate.OnGameDeinit();

    mCities.clear();
    mPlayableCharacters.clear();
    mRequestsQueue.clear();

    gGameTexts.Deinit();
}

bool CarnageGame::IsFrontendState() const
{
    return mCurrentGamestate == &mFrontendGamestate;
}

bool CarnageGame::IsGameplayState() const
{
    return mCurrentGamestate == &mGameplayGamestate;
}

void CarnageGame::SetPaused(bool isPaused)
{
    if ((mIsPaused == isPaused) || (GetHumanPlayersCount() > 1))
        return;

    mIsPaused = isPaused;
    const float timeScale = isPaused ? 0.0f : 1.0f;
    gTimeManager.SetGameTimeScale(timeScale);
    mHumanPlayers[0]->mHUD.ShowPause(isPaused);

    if (isPaused)
    {
        gAudioManager.PauseAllSounds();
        gAudioManager.StartSound(eSfxSampleType_Level, SfxLevel_Pause, SfxFlags_None, mHumanPlayers[0]->mCharacter->mTransform.mPosition);
    }
    else
    {
        gAudioManager.ResumeAllSounds();
    }
}

void CarnageGame::UpdateFrame()
{
    ProcessPendingRequests();

    if (gCvarMouseAiming.IsModified())
    {
        gCvarMouseAiming.ClearModified();
        if (mHumanPlayers[0])
        {
            mHumanPlayers[0]->SetMouseAiming(gCvarMouseAiming.mValue);
        }
    }

    if (mCurrentGamestate)
    {
        mCurrentGamestate->OnGamestateFrame();
    }
}

void CarnageGame::InputEventLost()
{
    if (mCurrentGamestate)
    {
        mCurrentGamestate->OnGamestateInputEventLost();
    }
}

void CarnageGame::InputEvent(KeyInputEvent& inputEvent)
{
    if (inputEvent.HasPressed(eKeycode_F3))
    {
        gRenderManager.ReloadRenderPrograms();
        return;
    }

    if (IsGameplayState() && inputEvent.HasPressed(eKeycode_C))
    {
        gGameCheatsWindow.mWindowShown = !gGameCheatsWindow.mWindowShown;
        return;
    }

    if (mCurrentGamestate)
    {
        mCurrentGamestate->OnGamestateInputEvent(inputEvent);
    }
}

void CarnageGame::InputEvent(MouseButtonInputEvent& inputEvent)
{
    if (mCurrentGamestate)
    {
        mCurrentGamestate->OnGamestateInputEvent(inputEvent);
    }
}

void CarnageGame::InputEvent(MouseMovedInputEvent& inputEvent)
{
    if (mCurrentGamestate)
    {
        mCurrentGamestate->OnGamestateInputEvent(inputEvent);
    }
}

void CarnageGame::InputEvent(MouseScrollInputEvent& inputEvent)
{
    if (mCurrentGamestate)
    {
        mCurrentGamestate->OnGamestateInputEvent(inputEvent);
    }
}

void CarnageGame::InputEvent(KeyCharEvent& inputEvent)
{
    if (mCurrentGamestate)
    {
        mCurrentGamestate->OnGamestateInputEvent(inputEvent);
    }
}

void CarnageGame::InputEvent(GamepadInputEvent& inputEvent)
{
    if (mCurrentGamestate)
    {
        mCurrentGamestate->OnGamestateInputEvent(inputEvent);
    }
}

bool CarnageGame::SetInputActionsFromConfig()
{
    // force default mapping for first player
    for (int ihuman = 0; ihuman < GAME_MAX_PLAYERS; ++ihuman)
    {
        HumanPlayer* currentPlayer = mHumanPlayers[ihuman];
        if (currentPlayer == nullptr)
            continue;

        currentPlayer->mActionsMapping.Clear();
        currentPlayer->mActionsMapping.mGamepadID = (eGamepadID) ihuman; // sticks need no mapping
        if (ihuman == 0) 
        {
            currentPlayer->mActionsMapping.SetDefaults();
        }  
    }

    // open config document
    cxx::json_document configDocument;
    if (!gFiles.ReadConfig(InputsConfigPath, configDocument))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot load inputs config from '%s'", InputsConfigPath);
        return false;
    }

    std::string tempString;
    for (int ihuman = 0; ihuman < GAME_MAX_PLAYERS; ++ihuman)
    {
        HumanPlayer* currentPlayer = mHumanPlayers[ihuman];
        if (currentPlayer == nullptr)
            continue;

        tempString = cxx::va("player%d", ihuman + 1);

        cxx::json_document_node rootNode = configDocument.get_root_node();
        cxx::json_document_node configNode = rootNode[tempString];
        currentPlayer->mActionsMapping.LoadConfig(configNode);
        if (ihuman == 0)
        {
            // actions that are not in config
            currentPlayer->mActionsMapping.SetDefaults();
        }
        else if (!configNode["actions"])
        {
            currentPlayer->mActionsMapping.CopyGamepadButtons(mHumanPlayers[0]->mActionsMapping);
        }
    }

    return true;
}

void CarnageGame::SetupHumanPlayer(int humanIndex, Pedestrian* pedestrian)
{
    if (mHumanPlayers[humanIndex])
    {
        debug_assert(false);
        return;
    }

    debug_assert(humanIndex < GAME_MAX_PLAYERS);
    debug_assert(pedestrian);

    HumanPlayer* humanPlayer = new HumanPlayer(pedestrian);
    mHumanPlayers[humanIndex] = humanPlayer;

    // enable mouse aiming for player 0
    if (humanIndex == 0)
    {
        humanPlayer->SetMouseAiming(gCvarMouseAiming.mValue);
    }

    humanPlayer->EnterGameScenario();
}

void CarnageGame::DeleteHumanPlayer(int playerIndex)
{
    debug_assert(playerIndex < GAME_MAX_PLAYERS);

    if (mHumanPlayers[playerIndex])
    {
        mHumanPlayers[playerIndex]->LeaveGameScenario();
        SafeDelete(mHumanPlayers[playerIndex]);
    }
}

void CarnageGame::LayoutPlayerViewAreas()
{   
    const int MaxCols = 2;
    const int playersCount = GetHumanPlayersCount();

    debug_assert(playersCount > 0);

    const Point screenResolution = gGraphicsDevice.mScreenResolution;

    const int numRows = (playersCount + MaxCols - 1) / MaxCols;
    debug_assert(numRows > 0);

    int frameSizePerH = screenResolution.y / numRows;

    for (int icurr = 0; icurr < playersCount; ++icurr)
    {
        HumanPlayer* currHuman = mHumanPlayers[icurr];
        debug_assert(currHuman);

        const int currRow = icurr / MaxCols;
        const int currCol = icurr % MaxCols;

        const int colsOnCurrentRow = glm::clamp(playersCount - (currRow * MaxCols), 1, MaxCols);
        debug_assert(colsOnCurrentRow > 0);
        const int frameSizePerW = screenResolution.x / colsOnCurrentRow;

        const Rect viewportArea { currCol * (frameSizePerW + 1), currRow * frameSizePerH, frameSizePerW, frameSizePerH };
        currHuman->SetScreenViewArea(viewportArea);
    }
}

void CarnageGame::SetupScreenLayout()
{
    LayoutPlayerViewAreas();

    // every player starts a scenario in the follow camera
    const int playersCount = GetHumanPlayersCount();
    for (int icurr = 0; icurr < playersCount; ++icurr)
    {
        mHumanPlayers[icurr]->SetCurrentCameraMode(ePlayerCameraMode_Follow);
    }
}

int CarnageGame::GetHumanPlayerIndex(Pedestrian* pedestrian) const
{
    debug_assert(pedestrian);
    if ((pedestrian == nullptr) || (pedestrian->mController == nullptr))
        return -1;

    for (int icurr = 0; icurr < GAME_MAX_PLAYERS; ++icurr)
    {
        if (mHumanPlayers[icurr] == pedestrian->mController)
            return icurr;
    }
    return -1;
}

// players without own start stand on walkable blocks around first player
static void AddExtraPlayerStarts(std::vector<GameMissionPlayerStart>& playerStarts, int playersCount)
{
    static const glm::ivec2 ExtraPlayerOffsets[] = { {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, -1}, {1, -1}, {-1, 1} };

    const GameMissionPlayerStart firstStart = playerStarts.front();
    for (const glm::ivec2& offset: ExtraPlayerOffsets)
    {
        if ((int) playerStarts.size() >= playersCount)
            break;

        GameMissionPlayerStart extraStart = firstStart;
        extraStart.mBlock.x += offset.x;
        extraStart.mBlock.y += offset.y;
        extraStart.mCarID = GAMEOBJECT_ID_NULL;
        if (gGameMap.IsWalkableBlock(extraStart.mBlock.x, extraStart.mBlock.y, extraStart.mBlock.z))
        {
            playerStarts.push_back(extraStart);
        }
    }
}

bool CarnageGame::StartScenario(std::string_view cityId, int missionSection)
{
    if (!IsFrontendState())
    {
        ShutdownCurrentScenario();
    }

    if (cityId.empty())
    {
        gConsole.LogMessage(eLogMessage_Warning, "City id is not specified");
        return false;
    }

    const GameCityInfo* cityInfo = GetCity(cityId);
    if (cityInfo == nullptr)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Unknown or unavailable city '%.*s'", (int) cityId.size(), cityId.data());
        return false;
    }

    mMission.Clear();
    const GameMissionInfo* missionInfo = GetMission(cityId, missionSection);
    const bool isMissionLoaded = (missionInfo != nullptr) && mMission.Load(GetMissionFileName(), *missionInfo);

    const std::string& mapName = GetMapName(*cityInfo);
    if (!gGameMap.LoadFromFile(mapName, isMissionLoaded ? mMission.GetStyleNumber() : 0))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot load city map '%s'", mapName.c_str());
        return false;
    }

    // doors change map blocks and add side tiles, so create them before map mesh, sprites and physics
    if (isMissionLoaded)
    {
        mMission.CreateDoors();
    }

    // refresh current city var
    gCvarCity.mValue = cityId;
    gCvarCity.ClearModified();

    if (!gAudioManager.PreloadLevelSounds())
    {
        // ignore
    }
    gSpriteManager.Cleanup();
    gRenderManager.mMapRenderer.BuildMapMesh();
    if (!gSpriteManager.InitLevelSprites())
    {
        debug_assert(false);
    }

    gPhysics.EnterWorld();
    gParticleManager.EnterWorld();
    gGameObjectsManager.EnterWorld();

    gCvarNumPlayers.mValue = glm::clamp(gCvarNumPlayers.mValue, 1, GAME_MAX_PLAYERS);
    gConsole.LogMessage(eLogMessage_Info, "Num players: %d", gCvarNumPlayers.mValue);

    std::vector<GameMissionPlayerStart> playerStarts;
    if (isMissionLoaded)
    {
        mMission.Start();
        playerStarts = mMission.mPlayerStarts;
        if (!playerStarts.empty())
        {
            AddExtraPlayerStarts(playerStarts, gCvarNumPlayers.mValue);
        }
    }

    glm::vec3 pos[GAME_MAX_PLAYERS];

    // choose spawn point for players without mission start
    // it is temporary!
    int currFindPosIter = (int) playerStarts.size();
    for (int yBlock = 10; yBlock < 20 && currFindPosIter < gCvarNumPlayers.mValue; ++yBlock)
    {
        for (int xBlock = 10; xBlock < 20 && currFindPosIter < gCvarNumPlayers.mValue; ++xBlock)
        {
            for (int zBlock = MAP_LAYERS_COUNT - 1; zBlock > -1; --zBlock)
            {
                if (gGameMap.IsWalkableBlock(xBlock, yBlock, zBlock))
                {
                    pos[currFindPosIter++] = Convert::MapBlockToMeters(glm::ivec3(xBlock, yBlock, zBlock));
                    break;
                }
            }
        }
    }

    ePedestrianType playerPedTypes[GAME_MAX_PLAYERS] =
    {
        ePedestrianType_Player1,
        ePedestrianType_Player2,
        ePedestrianType_Player3,
        ePedestrianType_Player4,
    };

    for (int icurr = 0; icurr < gCvarNumPlayers.mValue; ++icurr)
    {
        Vehicle* car = nullptr;
        cxx::angle_t heading = cxx::angle_t::from_degrees(360.0f * gCarnageGame.mGameRand.generate_float());
        if (icurr < (int) playerStarts.size())
        {
            const GameMissionPlayerStart& playerStart = playerStarts[icurr];
            pos[icurr] = Convert::MapBlockToMeters(playerStart.mBlock);
            heading = Convert::Fix16ToOrientation(playerStart.mDirection);
            car = ToVehicle(gGameObjectsManager.GetGameObjectByID(playerStart.mCarID));
        }

        Pedestrian* pedestrian = gGameObjectsManager.CreatePedestrian(pos[icurr], heading, playerPedTypes[icurr]);
        SetupHumanPlayer(icurr, pedestrian);
        if (car && !car->GetCarDriver())
        {
            pedestrian->PutInsideCar(car, eCarSeat_Driver);
        }
    }

    if (GetHumanPlayersCount() == 1)
    {
        mHumanPlayers[0]->ApplyCheats(mCheats);
    }

    SetInputActionsFromConfig();
    SetupScreenLayout();

    if (isMissionLoaded)
    {
        mMission.StartScript(mHumanPlayers[0]);
    }

    gTrafficManager.StartupTraffic();
    gTrafficLights.EnterWorld();
    gTrains.EnterWorld();
    gPolice.EnterWorld();
    gWeatherManager.EnterWorld();

    ChangeGamestate(&mGameplayGamestate);
    return true;
}

void CarnageGame::ShutdownCurrentScenario()
{
    gCvarCity.mValue.clear();
    gCvarCity.ClearModified();

    ChangeGamestate(nullptr);
    for (int ihuman = 0; ihuman < GAME_MAX_PLAYERS; ++ihuman)
    {
        DeleteHumanPlayer(ihuman);
    }
    gAiManager.ReleaseAiControllers();
    gTrafficManager.CleanupTraffic();
    gTrafficLights.ClearWorld();
    gTrains.ClearWorld();
    gPolice.ClearWorld();
    gAmbulances.ClearWorld();
    gFireTrucks.ClearWorld();
    gWeatherManager.ClearWorld();
    mMission.Clear();
    gGameObjectsManager.ClearWorld();
    gPhysics.ClearWorld();
    gGameMap.Cleanup();
    gAudioManager.ReleaseLevelSounds();
    gParticleManager.ClearWorld();
}

HumanPlayer* CarnageGame::GetKillScorePlayer(const Pedestrian* pedestrian, const Pedestrian* attacker, ePedestrianDeathReason deathReason) const
{
    if (attacker && attacker->IsHumanPlayerCharacter())
        return (attacker != pedestrian) ? attacker->GetHumanPlayer() : nullptr;

    // single player also gets points for deaths that it sees
    const bool hasPoints = (deathReason == ePedestrianDeathReason_Shot) || (deathReason == ePedestrianDeathReason_Smashed) ||
        (deathReason == ePedestrianDeathReason_Electrocuted) || ((deathReason == ePedestrianDeathReason_BlownUp) && !pedestrian->mCurrentCar);
    if (!hasPoints || (GetHumanPlayersCount() != 1) || pedestrian->IsHumanPlayerCharacter())
        return nullptr;

    return IsWithinPlayerView(pedestrian->mTransform.GetPosition2(), false) ? mHumanPlayers[0] : nullptr;
}

int CarnageGame::GetHumanPlayersCount() const
{
    int playersCounter = 0;
    for (HumanPlayer* currPlayer: mHumanPlayers)
    {
        if (currPlayer)
        {
            ++playersCounter;
        }
    }
    return playersCounter;
}

bool CarnageGame::IsWithinPlayerView(const glm::vec2& position, bool expandByHalfWidth) const
{
    for (HumanPlayer* humanPlayer: mHumanPlayers)
    {
        if (humanPlayer == nullptr)
            continue;

        cxx::aabbox2d_t viewArea = humanPlayer->mViewCamera.mOnScreenMapArea;
        if (expandByHalfWidth)
        {
            const float halfWidth = (viewArea.mMax.x - viewArea.mMin.x) * 0.5f;
            viewArea.mMin -= halfWidth;
            viewArea.mMax += halfWidth;
        }

        if (viewArea.contains(position))
            return true;
    }
    return false;
}

bool CarnageGame::DetectGameVersion()
{
    bool useAutoDetection = (gCvarGameVersion.mValue == eGtaGameVersion_Unknown);
    if (useAutoDetection)
    {
        const int GameMapsCount = (int) gFiles.mGameMapsList.size();
        if (GameMapsCount == 0)
            return false;

        if (gFiles.IsFileExists("MISSUK.INI"))
        {
            gCvarGameVersion.mValue = eGtaGameVersion_MissionPack1_London69;
        }
        else if (gFiles.IsFileExists("missuke.ini"))
        {
            gCvarGameVersion.mValue = eGtaGameVersion_MissionPack2_London61;
        }
        else if (GameMapsCount < 3)
        {
            gCvarGameVersion.mValue = eGtaGameVersion_Demo;
        }
        else
        {
            gCvarGameVersion.mValue = eGtaGameVersion_Full;
        }
    }

    gConsole.LogMessage(eLogMessage_Debug, "Gta game version is '%s' (%s)", cxx::enum_to_string(gCvarGameVersion.mValue),
        useAutoDetection ? "autodetect" : "forced");
    
    return true;
}

std::string CarnageGame::GetTextsLanguageFileName(const std::string& languageID) const
{
    if ((gCvarGameVersion.mValue == eGtaGameVersion_Demo) || (gCvarGameVersion.mValue == eGtaGameVersion_Full))
    {
        if (cxx_stricmp(languageID.c_str(), "en") == 0)
        {
            return "ENGLISH.FXT";
        }

        if (cxx_stricmp(languageID.c_str(), "fr") == 0)
        {
            return "FRENCH.FXT";
        }

        if (cxx_stricmp(languageID.c_str(), "de") == 0)
        {
            return "GERMAN.FXT";
        }

        if (cxx_stricmp(languageID.c_str(), "it") == 0)
        {
            return "ITALIAN.FXT";
        }

        return "ENGLISH.FXT";
    }

    if (gCvarGameVersion.mValue == eGtaGameVersion_MissionPack1_London69)
    {
        if (cxx_stricmp(languageID.c_str(), "en") == 0)
        {
            return "ENGUK.FXT";
        }

        if (cxx_stricmp(languageID.c_str(), "fr") == 0)
        {
            return "FREUK.FXT";
        }

        if (cxx_stricmp(languageID.c_str(), "de") == 0)
        {
            return "GERUK.FXT";
        }

        if (cxx_stricmp(languageID.c_str(), "it") == 0)
        {
            return "ITAUK.FXT";
        }

        return "ENGUK.FXT";
    }

    if (gCvarGameVersion.mValue == eGtaGameVersion_MissionPack2_London61)
    {
        return "enguke.fxt";
    }
   
    return "ENGLISH.FXT";
}

std::string CarnageGame::GetMissionFileName() const
{
    if (gCvarGameVersion.mValue == eGtaGameVersion_MissionPack1_London69)
        return "MISSUK.INI";

    if (gCvarGameVersion.mValue == eGtaGameVersion_MissionPack2_London61)
        return "missuke.ini";

    return "MISSION.INI";
}

void CarnageGame::ProcessDebugCvars()
{
    if (gCvarDbgDumpSpriteDeltas.IsModified())
    {
        gCvarDbgDumpSpriteDeltas.ClearModified();
        std::string savePath = gFiles.mExecutableDirectory + "/sprite_deltas";
        gSpriteManager.DumpSpriteDeltas(savePath);
        gConsole.LogMessage(eLogMessage_Info, "Sprite deltas path is '%s'", savePath.c_str());
    }

    if (gCvarDbgDumpBlockTextures.IsModified())
    {
        gCvarDbgDumpBlockTextures.ClearModified();
        std::string savePath = gFiles.mExecutableDirectory + "/block_textures";
        gSpriteManager.DumpBlocksTexture(savePath);
        gConsole.LogMessage(eLogMessage_Info, "Blocks textures path is '%s'", savePath.c_str());
    }

    if (gCvarDbgDumpSprites.IsModified())
    {
        gCvarDbgDumpSprites.ClearModified();
        std::string savePath = gFiles.mExecutableDirectory + "/sprites";
        gSpriteManager.DumpSpriteTextures(savePath);
        gConsole.LogMessage(eLogMessage_Info, "Sprites path is '%s'", savePath.c_str());
    }

    if (gCvarDbgDumpCarSprites.IsModified())
    {
        gCvarDbgDumpCarSprites.ClearModified();
        std::string savePath = gFiles.mExecutableDirectory + "/car_sprites";
        gSpriteManager.DumpCarsTextures(savePath);
        gConsole.LogMessage(eLogMessage_Info, "Car sprites path is '%s'", savePath.c_str());
    }
}

void CarnageGame::ChangeGamestate(GenericGamestate* gamestate)
{
    if (mCurrentGamestate == gamestate)
        return;

    if (mCurrentGamestate)
    {
        mCurrentGamestate->OnGamestateLeave();
    }

    mCurrentGamestate = gamestate;
    if (mCurrentGamestate)
    {
        mCurrentGamestate->OnGamestateEnter();
    }
}

void CarnageGame::ScreenResolutionChanged()
{
    if (GetHumanPlayersCount() > 0)
    {
        LayoutPlayerViewAreas();
    }

    gGuiManager.OnScreenResolutionChanged();
}

static bool ReadMissions(cxx::json_node_array missionsNode, std::vector<GameMissionInfo>& missions)
{
    for (cxx::json_node_object missionNode = missionsNode.first_child();
        missionNode;
        missionNode = missionNode.next_sibling())
    {
        GameMissionInfo& missionInfo = missions.emplace_back();
        if (!cxx::json_get_attribute(missionNode, "section", missionInfo.mSection))
        {
            cxx_assert(false);
            return false;
        }
        missionInfo.mTitleTextId = cxx::va("mission%d", missionInfo.mSection);
    }
    return true;
}

bool CarnageGame::ReadCities(eGtaGameVersion gameVersion)
{
    cxx_assert(gameVersion < eGtaGameVersion_COUNT);

    cxx::json_document configDocument;
    if (!gFiles.ReadConfig("entities/cities.json", configDocument))
        return false;

    cxx::json_node_object rootNode = configDocument.get_root_node();
    cxx::json_node_array citiesNode = rootNode[cxx::enum_to_string(gameVersion)];

    mCities.clear();

    for (cxx::json_node_object cityNode = citiesNode.first_child();
        cityNode;
        cityNode = cityNode.next_sibling())
    {
        GameCityInfo cityInfo;
        if (!cxx::json_get_attribute(cityNode, "id", cityInfo.mId))
        {
            cxx_assert(false);
            return false;
        }
        if (!cxx::json_get_attribute(cityNode, "title_textid", cityInfo.mTitleTextId))
        {
            cxx_assert(false);
            return false;
        }
        if (!cxx::json_get_attribute(cityNode, "map", cityInfo.mMapName))
        {
            cxx_assert(false);
            return false;
        }

        if (!gFiles.IsFileExists(cityInfo.mMapName))
            continue;

        cxx::json_get_attribute(cityNode, "fences", cityInfo.mFenceTiles);
        cxx::json_get_attribute(cityNode, "posts", cityInfo.mPostTiles);
        cxx::json_get_attribute(cityNode, "projectile_pass_tiles", cityInfo.mProjectilePassTiles);
        cxx::json_get_attribute(cityNode, "dirt_lids", cityInfo.mDirtLids);
        cxx::json_get_attribute(cityNode, "second_lane_roadblocks", cityInfo.mHasSecondLaneRoadblocks);

        if (cxx::json_node_array levelPointsNode = cityNode["wanted_level_points"])
        {
            int wantedLevel = 0;
            for (cxx::json_node_numeric pointsNode = levelPointsNode.first_child();
                pointsNode && (wantedLevel < GAME_MAX_WANTED_LEVEL);
                pointsNode = pointsNode.next_sibling())
            {
                cityInfo.mWantedLevelPoints[wantedLevel++] = pointsNode.get_value_integer();
            }
        }

        // chance of each traffic car model is its count out of all counts
        if (cxx::json_node_object trafficCarModelsNode = cityNode["traffic_car_models"])
        {
            for (cxx::json_node_numeric countNode = trafficCarModelsNode.first_child();
                countNode;
                countNode = countNode.next_sibling())
            {
                const std::string modelName = countNode.get_element_name();
                const int count = countNode.get_value_integer();
                eVehicleModel carModel;
                if (!cxx::parse_enum(modelName.c_str(), carModel) || (count < 1))
                {
                    gConsole.LogMessage(eLogMessage_Warning, "Invalid traffic car model '%s' or count %d", modelName.c_str(), count);
                    continue;
                }
                cityInfo.mTrafficCarModels.insert(cityInfo.mTrafficCarModels.end(), count, carModel);
            }
        }

        cxx::json_node_array missionsNode = cityNode["missions"];
        cxx_assert(missionsNode);
        if (!missionsNode || !ReadMissions(missionsNode, cityInfo.mMissions))
            return false;

        cxx::json_node_array multiplayerMissionsNode = cityNode["multiplayer_missions"];
        if (multiplayerMissionsNode && !ReadMissions(multiplayerMissionsNode, cityInfo.mMultiplayerMissions))
            return false;

        mCities.push_back(std::move(cityInfo));
    }
    return !mCities.empty();
}

bool CarnageGame::ReadPlayers(eGtaGameVersion gameVersion)
{
    cxx_assert(gameVersion < eGtaGameVersion_COUNT);

    cxx::json_document configDocument;
    if (!gFiles.ReadConfig("entities/avatars.json", configDocument))
        return false;

    cxx::json_node_object rootNode = configDocument.get_root_node();
    cxx::json_node_array avatarsNode = rootNode[cxx::enum_to_string(gameVersion)];

    mPlayableCharacters.clear();

    for (cxx::json_node_object avatarNode = avatarsNode.first_child();
        avatarNode;
        avatarNode = avatarNode.next_sibling())
    {
        PlayableCharacterInfo avatarInfo;
        if (!cxx::json_get_attribute(avatarNode, "id", avatarInfo.mId))
        {
            cxx_assert(false);
            return false;
        }
        if (!cxx::json_get_attribute(avatarNode, "pic_id", avatarInfo.mPortraitId))
        {
            cxx_assert(false);
            return false;
        }
        if (!cxx::json_get_attribute(avatarNode, "default_name", avatarInfo.mDefaultName))
        {
            cxx_assert(false);
            return false;
        }
        mPlayableCharacters.push_back(std::move(avatarInfo));
    }
    bool isSuccess = !mPlayableCharacters.empty();
    cxx_assert(isSuccess);
    return isSuccess;
}

void CarnageGame::LoadPlayersConfig()
{
    cxx::json_document configDocument;
    if (!gFiles.IsFileExists(PlayersConfigPath) || !gFiles.ReadConfig(PlayersConfigPath, configDocument))
        return;

    cxx::json_node_object rootNode = configDocument.get_root_node();
    std::string currentId;
    if (cxx::json_get_attribute(rootNode, "current", currentId) && GetPlayableCharacter(currentId))
    {
        mCurrentCharacterId = currentId;
    }

    if (cxx::json_node_object namesNode = rootNode["names"])
    {
        for (PlayableCharacterInfo& currCharacter: mPlayableCharacters)
        {
            cxx::json_get_attribute(namesNode, currCharacter.mId, currCharacter.mCustomName);
        }
    }
}

void CarnageGame::SavePlayersConfig() const
{
    cxx::json_document configDocument;
    configDocument.create_document();

    cxx::json_document_node rootNode = configDocument.get_root_node();
    rootNode.create_string_node("current", mCurrentCharacterId);
    cxx::json_document_node namesNode = rootNode.create_object_node("names");
    for (const PlayableCharacterInfo& currCharacter: mPlayableCharacters)
    {
        if (!currCharacter.mCustomName.empty())
        {
            namesNode.create_string_node(currCharacter.mId, currCharacter.mCustomName);
        }
    }

    if (!gFiles.SaveConfig(PlayersConfigPath, configDocument))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot save players config");
    }
}

bool CarnageGame::RequestMissionStart(std::string_view cityId, int missionSection)
{
    bool cityExists = GetCity(cityId) != nullptr;
    cxx_assert(cityExists);
    if (!cityExists)
        return false;

    // drop pending mission requests
    cxx::erase_elements_if(mRequestsQueue, [](const GameRequest& req)
        {
            return std::holds_alternative<GameRequest_StartMission>(req);
        });

    GameRequest_StartMission& startMissionRequest = mRequestsQueue.emplace_back().emplace<GameRequest_StartMission>();
    startMissionRequest.mCityId = cityId;
    startMissionRequest.mMissionSection = missionSection;
    return true;
}

bool CarnageGame::RequestMissionQuit(eMissionResult result)
{
    if (!IsGameplayState())
        return false;

    bool wasRequested = cxx::contains_if(mRequestsQueue, [](const GameRequest& req)
        {
            return std::holds_alternative<GameRequest_QuitMission>(req);
        });
    
    if (!wasRequested)
    {
        mRequestsQueue.emplace_back().emplace<GameRequest_QuitMission>().mResult = result;
    }
    return true;
}

void CarnageGame::ProcessPendingRequests()
{
    GameRequest currRequest;
    while (!mRequestsQueue.empty())
    {
        std::swap(mRequestsQueue.front(), currRequest);
        mRequestsQueue.pop_front();

        std::visit([this](const auto& value)
            {
                this->ProcessRequest(value);
            }, 
            currRequest);
    }
}

void CarnageGame::ProcessRequest(const GameRequest_StartMission& request)
{
    if (!StartScenario(request.mCityId, request.mMissionSection))
    {
        mFrontendGamestate.OnMissionStartFailed(request.mCityId);
    }
}

void CarnageGame::ProcessRequest(const GameRequest_QuitMission& request)
{
    if (IsGameplayState())
    {
        const bool isSinglePlayer = (GetHumanPlayersCount() == 1);
        MissionResultInfo resultInfo;
        resultInfo.mResult = request.mResult;
        resultInfo.mSection = mMission.GetSection();
        resultInfo.mScore = mHumanPlayers[0]->GetScore();
        resultInfo.mPassedMissions = mMission.GetPassedMissionsCount(eMissionObjectType_MissionCounter);
        resultInfo.mTotalMissions = mMission.GetTotalMissionsCount();
        resultInfo.mPassedSecretMissions = mMission.GetPassedMissionsCount(eMissionObjectType_SecretMissionCounter);
        resultInfo.mTotalSecretMissions = mMission.GetTotalSecretMissionsCount();
        for (int icrime = 0; icrime < eCrime_COUNT; ++icrime)
        {
            resultInfo.mCrimes[icrime] = mHumanPlayers[0]->GetCrimesCount((eCrime) icrime);
        }

        ShutdownCurrentScenario();
        if (HasFrontendImplementation(gCvarGameVersion.mValue))
        {
            ChangeGamestate(&mFrontendGamestate);
            if (isSinglePlayer)
            {
                if (const PlayableCharacterInfo* character = GetCurrentPlayableCharacter())
                {
                    resultInfo.mHighScorePlace = mHighScores.AddScore(resultInfo.mSection, character->GetName(), resultInfo.mScore);
                }
                mFrontendGamestate.OnMissionFinished(resultInfo);
            }
        }
        else
        {
            gSystem.QuitRequest();
        }
    }
}

const GameCityInfo* CarnageGame::GetCurrentCity() const
{
    return GetCity(gCvarCity.mValue);
}

const GameCityInfo* CarnageGame::GetCity(std::string_view cityId) const
{
    if (cityId.empty())
        return nullptr;

    for (const GameCityInfo& roller: mCities)
    {
        if (roller.mId == cityId)
            return &roller;
    }
    return nullptr;
}

const GameMissionInfo* CarnageGame::GetMission(std::string_view cityId, int missionSection) const
{
    if (const GameCityInfo* cityInfo = GetCity(cityId))
    {
        const std::vector<GameMissionInfo>& missions = GetCityMissions(*cityInfo);
        if (missionSection == 0 && !missions.empty())
            return &missions.front();

        for (const GameMissionInfo& roller: missions)
        {
            if (roller.mSection == missionSection)
                return &roller;
        }
    }
    return nullptr;
}

const std::vector<GameMissionInfo>& CarnageGame::GetCityMissions(const GameCityInfo& cityInfo) const
{
    if (gCvarNumPlayers.mValue > 1 && !cityInfo.mMultiplayerMissions.empty())
        return cityInfo.mMultiplayerMissions;

    return cityInfo.mMissions;
}

const std::string& CarnageGame::GetMapName(const GameCityInfo& cityInfo) const
{
    const std::string& missionMapName = mMission.GetMapName();
    return missionMapName.empty() ? cityInfo.mMapName : missionMapName;
}

bool CarnageGame::HasFrontendImplementation(eGtaGameVersion gameVersion) const
{
    // todo: add frontend implementation for london 69/61
    return (gameVersion == eGtaGameVersion_Full) || (gameVersion == eGtaGameVersion_Demo);
}

const PlayableCharacterInfo* CarnageGame::GetPlayableCharacter(std::string_view avatarId) const
{
    if (avatarId.empty())
        return nullptr;

    for (const auto& roller: mPlayableCharacters)
    {
        if (roller.mId == avatarId)
            return &roller;
    }
    return nullptr;
}

bool CarnageGame::SetPlayableCharacterName(std::string_view characterId, std::string_view customName)
{
    if (customName.empty())
    {
        return ResetPlayableCharacterName(characterId);
    }

    if (characterId.empty())
        return false;

    for (auto& roller: mPlayableCharacters)
    {
        if (roller.mId == characterId)
        {
            roller.mCustomName = customName;
            SavePlayersConfig();
            return true;
        }
    }
    return false;
}

bool CarnageGame::ResetPlayableCharacterName(std::string_view characterId)
{
    if (characterId.empty())
        return false;

    for (auto& roller: mPlayableCharacters)
    {
        if (roller.mId == characterId)
        {
            roller.mCustomName.clear();
            SavePlayersConfig();
            return true;
        }
    }
    return false;
}

bool CarnageGame::EnableCheat(std::string_view characterName)
{
    if ((characterName == "6031769") || (characterName == "itstantrum"))
    {
        mCheats.mUnlimitedLives = true;
    }
    else if (characterName == "hate machine")
    {
        mCheats.mMaxMultiplier = true;
    }
    else if (characterName == "itcouldbeyou")
    {
        mCheats.mMaxScore = true;
    }
    else if (characterName == "suckmyrocket")
    {
        mCheats.mAllWeapons = true;
    }
    else
    {
        return false;
    }
    return true;
}

const PlayableCharacterInfo* CarnageGame::GetCurrentPlayableCharacter() const
{
    return GetPlayableCharacter(mCurrentCharacterId);
}

void CarnageGame::SetCurrentPlayableCharacter(std::string_view characterId)
{
    if ((mCurrentCharacterId != characterId) && GetPlayableCharacter(characterId))
    {
        mCurrentCharacterId = characterId;
        SavePlayersConfig();
    }
}
