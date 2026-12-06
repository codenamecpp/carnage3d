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

private:
    bool LoadFrontendConfig(eGtaGameVersion gameVersion);
    bool LoadFrontendConfig(const std::string& configName);

private:
    FrontendConfig mFrontendConfig;
    std::unique_ptr<FrontendUi> mFrontendUi;
};
