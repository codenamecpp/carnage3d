#pragma once

class GuiDrawContext;

//////////////////////////////////////////////////////////////////////////

class GuiScreen: public cxx::noncopyable
{
public:
    Rect mScreenArea;

public:
    GuiScreen() = default;
    virtual ~GuiScreen()
    {
    }
    virtual bool GetScreenCustomScaleFactor(float& scaleFactor) { return false; }
    // called when the screen resolution changed
    virtual void OnScreenResolutionChanged()
    {
    }
    // update frame
    virtual void UpdateScreen()
    {
    }
    // render frame
    virtual void DrawScreen(GuiDrawContext& context)
    {
    }
};

//////////////////////////////////////////////////////////////////////////