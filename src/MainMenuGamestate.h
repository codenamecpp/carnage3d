#pragma once

//////////////////////////////////////////////////////////////////////////

#include "GenericGamestate.h"
#include "FrontendDefs.h"

//////////////////////////////////////////////////////////////////////////

class MainMenuGamestate: public GenericGamestate
{
public:
    MainMenuGamestate();
    ~MainMenuGamestate();

    // override GenericGamestate
    void OnGameInitialize() override;
    void OnGameDeinit() override;
    void OnGamestateEnter() override;
    void OnGamestateLeave() override;
    void OnGamestateFrame() override;
    void OnGamestateInputEvent(KeyInputEvent& inputEvent) override;
    void OnGamestateInputEvent(MouseButtonInputEvent& inputEvent) override;
    void OnGamestateInputEvent(MouseMovedInputEvent& inputEvent) override;
    void OnGamestateInputEvent(MouseScrollInputEvent& inputEvent) override;
    void OnGamestateInputEvent(KeyCharEvent& inputEvent) override;
    void OnGamestateInputEvent(GamepadInputEvent& inputEvent) override;
    void OnGamestateInputEventLost() override;

public:
    const FrontendConfig& GetFrontendConfig() const { return mFrontendConfig; }

    void OnMissionStartFailed(const std::string& cityId);
    void OnMissionFinished(const MissionResultInfo& resultInfo);

    // frontendui notifications
    void OnPlayerSelectMission(std::string_view cityId, int missionSection);
    void OnPlayerQuittingGame();

private:
    bool LoadFrontendConfig(eGtaGameVersion gameVersion);
    bool LoadFrontendConfig(cxx::json_node_object config);

    bool SendFrontendKey(eKeycode keycode);
    eKeycode GetGamepadNavigationKey() const;
    void UpdateGamepadNavigation();
    void ResetGamepadNavigation();

private:
    FrontendConfig mFrontendConfig;
    std::unique_ptr<FrontendUi> mFrontendUi;
    eKeycode mGamepadNavigationKey = eKeycode_null;
    float mGamepadNavigationRepeatTime = 0.0f;
};
