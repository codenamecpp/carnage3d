#include "stdafx.h"
#include "MainMenuGamestate.h"
#include "cvars.h"
#include "FrontendUi.h"
#include "TimeManager.h"
#include "CarnageGame.h"

MainMenuGamestate::MainMenuGamestate()
{
    // leave ctor
}

MainMenuGamestate::~MainMenuGamestate()
{
    cxx_assert(mFrontendUi == nullptr);
}

void MainMenuGamestate::OnGameInitialize()
{
    cxx_assert(mFrontendUi == nullptr);

    if (!LoadFrontendConfig(gCvarGameVersion.mValue))
    {
        cxx_assert(false);
        gConsole.LogMessage(eLogMessage_Warning, "Cannot load frontend config");
    }

    mFrontendUi = std::make_unique<FrontendUi>(*this);
}

void MainMenuGamestate::OnGameDeinit()
{
    mFrontendUi.reset();
    mFrontendConfig.Clear();
}

void MainMenuGamestate::OnGamestateEnter()
{
    mFrontendUi->StartFrontend();
}

void MainMenuGamestate::OnGamestateLeave()
{
    mFrontendUi->StopFrontend();
}

void MainMenuGamestate::OnGamestateFrame()
{
}

void MainMenuGamestate::OnGamestateInputEvent(KeyInputEvent& inputEvent)
{
    mFrontendUi->HandleInputEvent(inputEvent);
}

void MainMenuGamestate::OnGamestateInputEvent(MouseButtonInputEvent& inputEvent)
{
}

void MainMenuGamestate::OnGamestateInputEvent(MouseMovedInputEvent& inputEvent)
{
}

void MainMenuGamestate::OnGamestateInputEvent(MouseScrollInputEvent& inputEvent)
{
}

void MainMenuGamestate::OnGamestateInputEvent(KeyCharEvent& inputEvent)
{
    mFrontendUi->HandleInputEvent(inputEvent);
}

void MainMenuGamestate::OnGamestateInputEvent(GamepadInputEvent& inputEvent)
{
}

void MainMenuGamestate::OnGamestateInputEventLost()
{
}

void MainMenuGamestate::OnMissionStartFailed(const std::string& cityId)
{
    const GameCityInfo* city = gCarnageGame.GetCity(cityId);
    mFrontendUi->ShowLoadError(city ? city->mMapName : cityId);
}

void MainMenuGamestate::OnMissionFinished(const MissionResultInfo& resultInfo)
{
    mFrontendUi->ShowMissionResult(resultInfo);
}

void MainMenuGamestate::OnPlayerSelectMission(std::string_view cityId, int missionSection)
{
    if (gCarnageGame.RequestMissionStart(cityId, missionSection))
    {
        mFrontendUi->ChangeMenuPage(eFrontendMenuPage_Loading);
    }
    else
    {
        cxx_assert(false);
    }
}

void MainMenuGamestate::OnPlayerQuittingGame()
{
    gSystem.QuitRequest();
}

bool MainMenuGamestate::LoadFrontendConfig(cxx::json_node_object config)
{
    mFrontendConfig.Clear();

    // read raw pictures
    cxx::json_node_array rawPicturesNode = config["raw_pictures"];
    cxx_assert(rawPicturesNode);
    for (cxx::json_document_node rollerNode = rawPicturesNode.first_child(); 
        rollerNode; 
        rollerNode = rollerNode.next_sibling())
    {
        mFrontendConfig.mRawPictures.emplace_back();

        auto& pictureEntry = mFrontendConfig.mRawPictures.back();
        if (!cxx::json_get_attribute(rollerNode, "id", pictureEntry.mId))
        {
            cxx_assert(false);
            continue;
        }
        if (!cxx::json_get_attribute(rollerNode, "filename", pictureEntry.mFileName))
        {
            cxx_assert(false);
            continue;
        }
        if (!cxx::json_get_attribute(rollerNode, "dims", pictureEntry.mDimensions))
        {
            cxx_assert(false);
            continue;
        }
        if (!cxx::json_get_attribute(rollerNode, "category", pictureEntry.mCategory))
        {
            // skip
        }
    }

    cxx_assert(!mFrontendConfig.mRawPictures.empty());
    return true;
}

bool MainMenuGamestate::LoadFrontendConfig(eGtaGameVersion gameVersion)
{
    cxx_assert(gameVersion < eGtaGameVersion_COUNT);

    const std::string configName = "entities/frontend.json";

    cxx::json_document doc;
    if (!gFiles.ReadConfig(configName, doc))
        return false;

    cxx::json_document_node rootNode = doc.get_root_node();
    cxx_assert(rootNode);

    cxx::json_node_object configNode = rootNode[cxx::enum_to_string(gameVersion)];
    return LoadFrontendConfig(configNode);
}
