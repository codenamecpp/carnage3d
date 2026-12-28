#pragma once

//////////////////////////////////////////////////////////////////////////

#include "GameCamera.h"
#include "GuiScreen.h"
#include "GuiDrawContext.h"

//////////////////////////////////////////////////////////////////////////

// manages all graphical user interface operation
class GuiManager final: public cxx::noncopyable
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

private:
    GameCamera2D mCamera2D;
    std::vector<GuiScreen*> mScreensList;
    GuiDrawContext mDrawContext;
};

//////////////////////////////////////////////////////////////////////////

extern GuiManager gGuiManager;