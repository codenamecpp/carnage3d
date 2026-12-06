#pragma once

#include "GameDefs.h"
#include "BroadcastEventsManager.h"

// Gamestate controller base class
class GenericGamestate
{
public:
    GenericGamestate() = default;
    virtual ~GenericGamestate();

    // one time init/deinit
    virtual void OnGameInitialize();
    virtual void OnGameDeinit();

    // enter or exit gamestate
    virtual void OnGamestateEnter();
    virtual void OnGamestateLeave();

    // process gamestate frame logic
    virtual void OnGamestateFrame();

    // process gamestate input events
    virtual void OnGamestateInputEvent(KeyInputEvent& inputEvent);
    virtual void OnGamestateInputEvent(MouseButtonInputEvent& inputEvent);
    virtual void OnGamestateInputEvent(MouseMovedInputEvent& inputEvent);
    virtual void OnGamestateInputEvent(MouseScrollInputEvent& inputEvent);
    virtual void OnGamestateInputEvent(KeyCharEvent& inputEvent);
    virtual void OnGamestateInputEvent(GamepadInputEvent& inputEvent);
    virtual void OnGamestateInputEventLost();

    // process game event
    virtual void OnGamestateBroadcastEvent(const BroadcastEvent& broadcastEvent);
};