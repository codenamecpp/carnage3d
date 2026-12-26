#include "stdafx.h"
#include "GuiManager.h"
#include "RenderingManager.h"
#include "GpuProgram.h"
#include "SpriteManager.h"
#include "GuiDrawContext.h"
#include "CarnageGame.h"
#include "ImGuiManager.h"
#include "FontManager.h"
#include "ConsoleVar.h"

//////////////////////////////////////////////////////////////////////////
// cvars
//////////////////////////////////////////////////////////////////////////

CvarFloat gCvarUiScale("g_uiScale", 1.0f, "Ui elements scale factor", CvarFlags_Archive);

//////////////////////////////////////////////////////////////////////////

GuiManager gGuiManager;

//////////////////////////////////////////////////////////////////////////

bool GuiManager::Initialize()
{
    if (!mDrawContext.Initialize())
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot initialize gui draw context");
        return false;
    }

    gFontManager.Initialize();

    mCamera2D.SetIdentity();
    return true;
}

void GuiManager::Deinit()
{
    mDrawContext.Deinit();
    gFontManager.Deinit();
    // drop screens
    mScreensList.clear();
}

void GuiManager::RenderFrame()
{
    Rect prevScreenRect = gGraphicsDevice.mViewportRect;

    // draw renderviews
    {
        const ScopedScissorRect scissorScope(gGraphicsDevice);

        RenderStates guiRenderStates = RenderStates()
            .Disable(RenderStateFlags_FaceCulling)
            .Disable(RenderStateFlags_DepthTest)
            .SetAlphaBlend(eBlendMode_Alpha);
        gGraphicsDevice.SetRenderStates(guiRenderStates);

        const float defaultUiScale = glm::max(gCvarUiScale.mValue, 0.1f);

        for (GuiScreen* currScreen: mScreensList)
        {
            mCamera2D.SetIdentity();
            mCamera2D.mViewportRect = currScreen->mScreenArea;

            float screenScale;
            if (!currScreen->GetScreenCustomScaleFactor(screenScale))
            {
                screenScale = defaultUiScale;
            }

            const Rect virtualScreenRect 
            {
                mCamera2D.mViewportRect.x,
                mCamera2D.mViewportRect.y,
                static_cast<int>(std::lround(mCamera2D.mViewportRect.w / screenScale)),
                static_cast<int>(std::lround(mCamera2D.mViewportRect.h / screenScale))
            };

            mCamera2D.SetProjection(0.0f, virtualScreenRect.w * 1.0f, virtualScreenRect.h * 1.0f, 0.0f);

            mDrawContext.ConfigureDefaultSpritesPalettesTable(gSpriteManager.mPalettesTable);
            mDrawContext.SetDefaultSpritesPalettesTable();
            mDrawContext.BeginFrame(virtualScreenRect, &mCamera2D);

            Rect clipRect { 0, 0, virtualScreenRect.w, virtualScreenRect.h };
            if (mDrawContext.EnterChildClipArea(clipRect))
            {
                currScreen->DrawScreen(mDrawContext);
                mDrawContext.LeaveChildClipArea();
            }
            mDrawContext.EndFrame();
        }
    }

    { // draw imgui

        mCamera2D.SetIdentity();
        mCamera2D.mViewportRect = prevScreenRect;
        mCamera2D.SetProjection(0.0f, mCamera2D.mViewportRect.w * 1.0f, mCamera2D.mViewportRect.h * 1.0f, 0.0f);

        gRenderManager.mGuiTexColorProgram.Activate();
        gRenderManager.mGuiTexColorProgram.UploadCameraTransformMatrices(mCamera2D);
    
        RenderStates guiRenderStates = RenderStates()
            .Disable(RenderStateFlags_FaceCulling)
            .Disable(RenderStateFlags_DepthTest)
            .SetAlphaBlend(eBlendMode_Alpha);
        gGraphicsDevice.SetRenderStates(guiRenderStates);
        gGraphicsDevice.SetViewportRect(prevScreenRect);

        gImGuiManager.RenderFrame();

        gRenderManager.mGuiTexColorProgram.Deactivate();
    }
}

void GuiManager::UpdateFrame()
{
    for (GuiScreen* currScreen: mScreensList)
    {
        currScreen->UpdateScreen();
    }
}

void GuiManager::InputEvent(MouseMovedInputEvent& inputEvent)
{
    // do nothing
}

void GuiManager::InputEvent(MouseScrollInputEvent& inputEvent)
{
    // do nothing
}

void GuiManager::InputEvent(MouseButtonInputEvent& inputEvent)
{
    // do nothing
}

void GuiManager::InputEvent(KeyInputEvent& inputEvent)
{
    // do nothing
}

void GuiManager::InputEvent(KeyCharEvent& inputEvent)
{
    // do nothing
}

void GuiManager::InputEvent(GamepadInputEvent& inputEvent)
{
    // do nothing
}

void GuiManager::AttachScreen(GuiScreen* screen)
{
    debug_assert(screen);
    if (cxx::contains(mScreensList, screen))
        return;

    mScreensList.push_back(screen);
}

void GuiManager::DetachScreen(GuiScreen* screen)
{
    debug_assert(screen);
    cxx::erase_elements(mScreensList, screen);
}

void GuiManager::OnScreenResolutionChanged()
{
    for (GuiScreen* currScreen: mScreensList)
    {
        currScreen->OnScreenResolutionChanged();
    }
}
