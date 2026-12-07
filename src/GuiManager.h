#pragma once

//////////////////////////////////////////////////////////////////////////

#include "GameCamera.h"
#include "GuiScreen.h"
#include "GuiDrawContext.h"

//////////////////////////////////////////////////////////////////////////

// manages all graphical user interface operation
class GuiManager final: public InputEventsHandler
{
public:
    // setup/free internal resources
    bool Initialize();
    void Deinit();

    void RenderFrame();
    void UpdateFrame();

    // manage gui screens
    void AttachScreen(GuiScreen* screen);
    void DetachScreen(GuiScreen* screen);

    // notify the attached screens that the screen resolution changed
    void OnScreenResolutionChanged();

    // override InputEventsHandler
    void InputEvent(MouseMovedInputEvent& inputEvent) override;
    void InputEvent(MouseScrollInputEvent& inputEvent) override;
    void InputEvent(MouseButtonInputEvent& inputEvent) override;
    void InputEvent(KeyInputEvent& inputEvent) override;
    void InputEvent(KeyCharEvent& inputEvent) override;
    void InputEvent(GamepadInputEvent& inputEvent) override;

private:
    GameCamera2D mCamera2D;
    std::vector<GuiScreen*> mScreensList;
    GuiDrawContext mDrawContext;
};

//////////////////////////////////////////////////////////////////////////

extern GuiManager gGuiManager;