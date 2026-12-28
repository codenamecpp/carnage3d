#include "stdafx.h"
#include "MainMenuGamestate.h"
#include "cvars.h"
#include "FrontendUi.h"
#include "TimeManager.h"
#include "CarnageGame.h"

static const float GamepadNavigationDeadzone = 0.5f;
static const float GamepadNavigationRepeatDelay = 0.4f;
static const float GamepadNavigationRepeatRate = 0.12f;

static eKeycode GetGamepadStickDirection(const GamepadState& gamepadState)
{
    eKeycode direction = eKeycode_null;
    float strongest = GamepadNavigationDeadzone;

    const auto considerStick = [&direction, &strongest](float x, float y)
    {
        const float absX = ::fabs(x);
        const float absY = ::fabs(y);
        if (absX >= absY)
        {
            if (absX >= strongest)
            {
                strongest = absX;
                direction = (x < 0.0f) ? eKeycode_LEFT : eKeycode_RIGHT;
            }
        }
        else if (absY >= strongest)
        {
            strongest = absY;
            direction = (y < 0.0f) ? eKeycode_UP : eKeycode_DOWN;
        }
    };

    considerStick(gamepadState.mAxes[GLFW_GAMEPAD_AXIS_LEFT_X], gamepadState.mAxes[GLFW_GAMEPAD_AXIS_LEFT_Y]);
    considerStick(gamepadState.mAxes[GLFW_GAMEPAD_AXIS_RIGHT_X], gamepadState.mAxes[GLFW_GAMEPAD_AXIS_RIGHT_Y]);
    return direction;
}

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
    ResetGamepadNavigation();
    mFrontendUi->StartFrontend();
}

void MainMenuGamestate::OnGamestateLeave()
{
    mFrontendUi->StopFrontend();
    ResetGamepadNavigation();
}

void MainMenuGamestate::OnGamestateFrame()
{
    UpdateGamepadNavigation();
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
    if (!inputEvent.mPressed || !mFrontendUi)
        return;

    eKeycode keycode = eKeycode_null;
    switch (inputEvent.mButton)
    {
        case eGamepadButton_A: keycode = eKeycode_ENTER; break;
        case eGamepadButton_B: keycode = eKeycode_ESCAPE; break;
        default: break;
    }
    if ((keycode != eKeycode_null) && SendFrontendKey(keycode))
    {
        inputEvent.SetConsumed();
    }
}

void MainMenuGamestate::OnGamestateInputEventLost()
{
    ResetGamepadNavigation();
}

bool MainMenuGamestate::SendFrontendKey(eKeycode keycode)
{
    if (!mFrontendUi)
        return false;

    KeyInputEvent inputEvent(keycode, 0, 0, true);
    mFrontendUi->HandleInputEvent(inputEvent);
    return inputEvent.mConsumed;
}

eKeycode MainMenuGamestate::GetGamepadNavigationKey() const
{
    for (int igamepad = 0; igamepad < eGamepadID_COUNT; ++igamepad)
    {
        const eGamepadID gamepadID = static_cast<eGamepadID>(igamepad);
        const GamepadState& gamepadState = gInputs.GetGamepadState(gamepadID);
        if (!gamepadState.mPresent)
            continue;

        if (gInputs.GetGamepadButtonState(gamepadID, eGamepadButton_DPAD_Up))
            return eKeycode_UP;
        if (gInputs.GetGamepadButtonState(gamepadID, eGamepadButton_DPAD_Down))
            return eKeycode_DOWN;
        if (gInputs.GetGamepadButtonState(gamepadID, eGamepadButton_DPAD_Left))
            return eKeycode_LEFT;
        if (gInputs.GetGamepadButtonState(gamepadID, eGamepadButton_DPAD_Right))
            return eKeycode_RIGHT;

        const eKeycode stickDirection = GetGamepadStickDirection(gamepadState);
        if (stickDirection != eKeycode_null)
            return stickDirection;
    }
    return eKeycode_null;
}

void MainMenuGamestate::UpdateGamepadNavigation()
{
    if (!mFrontendUi)
        return;

    const eKeycode directionKey = GetGamepadNavigationKey();
    if (directionKey != mGamepadNavigationKey)
    {
        mGamepadNavigationKey = directionKey;
        if (directionKey != eKeycode_null)
        {
            SendFrontendKey(directionKey);
            mGamepadNavigationRepeatTime = GamepadNavigationRepeatDelay;
        }
    }
    else if (directionKey != eKeycode_null)
    {
        const float deltaTime = gTimeManager.mGameFrameDelta;
        if (deltaTime > 0.0f)
        {
            mGamepadNavigationRepeatTime -= deltaTime;
            if (mGamepadNavigationRepeatTime <= 0.0f)
            {
                SendFrontendKey(directionKey);
                mGamepadNavigationRepeatTime = GamepadNavigationRepeatRate;
            }
        }
    }
}

void MainMenuGamestate::ResetGamepadNavigation()
{
    mGamepadNavigationKey = eKeycode_null;
    mGamepadNavigationRepeatTime = 0.0f;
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
