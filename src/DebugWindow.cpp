#include "stdafx.h"
#include "DebugWindow.h"
#include "ImGuiManager.h"

DebugWindow::DebugWindow(const char* windowName)
    : mDebugWindowsListNode(this)
    , mWindowName(windowName)
    , mWindowShown()
{
    // check name
#ifndef NDEBUG
    for (DebugWindow* currWindow: GetDebugWindowsList())
    {
        debug_assert(strcmp(currWindow->mWindowName, mWindowName) != 0);
    }
#endif
    GetDebugWindowsList().insert(&mDebugWindowsListNode);
}

DebugWindow::~DebugWindow()
{
    GetDebugWindowsList().remove(&mDebugWindowsListNode);
}