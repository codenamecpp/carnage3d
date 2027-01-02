#include "stdafx.h"
#include "MainMenuGamestate.h"
#include "cvars.h"
#include "FrontendUi.h"
#include "TimeManager.h"
#include "CarnageGame.h"

static const float StickPressLimit = 0.5f;
static const float StickReleaseLimit = 0.35f; // lower than press limit, so unsteady stick does not press again
static const float NavigationRepeatDelay = 0.4f; // seconds
static const float NavigationRepeatTime = 0.12f; // seconds

struct NavigationDirection
{
    eKeycode mKeycode;
    eGamepadButton mButton;
    int mLeftStickAxis;
    int mRightStickAxis;
    float mAxisSign;
};

static const NavigationDirection NavigationDirections[] =
{
    {eKeycode_UP,    eGamepadButton_DPAD_Up,    GLFW_GAMEPAD_AXIS_LEFT_Y, GLFW_GAMEPAD_AXIS_RIGHT_Y, -1.0f},
    {eKeycode_DOWN,  eGamepadButton_DPAD_Down,  GLFW_GAMEPAD_AXIS_LEFT_Y, GLFW_GAMEPAD_AXIS_RIGHT_Y,  1.0f},
    {eKeycode_LEFT,  eGamepadButton_DPAD_Left,  GLFW_GAMEPAD_AXIS_LEFT_X, GLFW_GAMEPAD_AXIS_RIGHT_X, -1.0f},
    {eKeycode_RIGHT, eGamepadButton_DPAD_Right, GLFW_GAMEPAD_AXIS_LEFT_X, GLFW_GAMEPAD_AXIS_RIGHT_X,  1.0f},
};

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
    UpdateNavigation();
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
    const eKeycode keycode = inputEvent.GetMenuKeycode();
    if (keycode == eKeycode_null)
        return;

    KeyInputEvent keyEvent (keycode, 0, 0, true);
    OnGamestateInputEvent(keyEvent);
    inputEvent.SetConsumed(keyEvent.mConsumed);
}

void MainMenuGamestate::OnGamestateInputEventLost()
{
}

eKeycode MainMenuGamestate::GetNavigationKeycode() const
{
    eKeycode keycode = eKeycode_null;
    float maxValue = StickPressLimit;
    for (const NavigationDirection& direction: NavigationDirections)
    {
        float value = 0.0f;
        for (const GamepadState& gamepad: gInputs.mGamepadsState)
        {
            const float leftStick = gamepad.mAxes[direction.mLeftStickAxis] * direction.mAxisSign;
            const float rightStick = gamepad.mAxes[direction.mRightStickAxis] * direction.mAxisSign;
            value = std::max({value, leftStick, rightStick, gamepad.mButtons[direction.mButton] ? 1.0f : 0.0f});
        }

        // held direction does not change until it is released
        if ((direction.mKeycode == mNavigationKeycode) && (value > StickReleaseLimit))
            return mNavigationKeycode;

        if (value > maxValue)
        {
            maxValue = value;
            keycode = direction.mKeycode;
        }
    }
    return keycode;
}

void MainMenuGamestate::UpdateNavigation()
{
    const eKeycode keycode = GetNavigationKeycode();
    const bool isNewKey = (keycode != mNavigationKeycode);
    mNavigationKeycode = keycode;
    mNavigationWaitTime -= gTimeManager.mGameFrameDelta;
    if ((keycode == eKeycode_null) || (!isNewKey && (mNavigationWaitTime > 0.0f)))
        return;

    mNavigationWaitTime = isNewKey ? NavigationRepeatDelay : NavigationRepeatTime;
    KeyInputEvent keyEvent (keycode, 0, 0, true);
    OnGamestateInputEvent(keyEvent);
}

void MainMenuGamestate::OnMissionStartFailed(const std::string& cityId)
{
    const GameCityInfo* city = gCarnageGame.GetCity(cityId);
    mFrontendUi->ShowLoadError(city ? gCarnageGame.GetMapName(*city) : cityId);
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

    // read cutscenes
    cxx::json_node_array cutscenesNode = config["cutscenes"];
    for (cxx::json_document_node rollerNode = cutscenesNode.first_child(); rollerNode; rollerNode = rollerNode.next_sibling())
    {
        FrontendConfig::Cutscene& cutscene = mFrontendConfig.mCutscenes.emplace_back();
        cxx::json_get_attribute(rollerNode, "missionSection", cutscene.mMissionSection);
        cxx::json_get_attribute(rollerNode, "picture", cutscene.mPicture);
        cxx::json_get_attribute(rollerNode, "speech", cutscene.mSpeech);
        cxx::json_get_attribute(rollerNode, "subtitle", cutscene.mSubtitle);

        cxx::json_node_array timesNode = cxx::json_node_object(rollerNode)["subtitleTimes"];
        for (cxx::json_node_numeric timeNode = timesNode.first_child(); timeNode; timeNode = timeNode.next_sibling())
        {
            cutscene.mSubtitleTimes.push_back(timeNode.get_value_float());
        }

        cxx::json_node_array partsNode = cxx::json_node_object(rollerNode)["parts"];
        for (cxx::json_document_node partNode = partsNode.first_child(); partNode; partNode = partNode.next_sibling())
        {
            FrontendConfig::CutscenePart& part = cutscene.mParts.emplace_back();
            cxx::json_get_attribute(partNode, "font", part.mFont);
            cxx::json_get_attribute(partNode, "position", part.mPosition);

            // one string per second
            cxx::json_node_array framesNode = cxx::json_node_object(partNode)["frames"];
            for (cxx::json_node_string secondNode = framesNode.first_child(); secondNode; secondNode = secondNode.next_sibling())
            {
                part.mFrames += secondNode.get_value();
            }
            cxx_assert(!part.mFrames.empty());
        }
    }

    // read credits
    cxx::json_node_array creditsNode = config["credits"];
    for (cxx::json_node_string lineNode = creditsNode.first_child(); lineNode; lineNode = lineNode.next_sibling())
    {
        mFrontendConfig.mCredits.emplace_back(lineNode.get_value());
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
