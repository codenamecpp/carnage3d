#include "stdafx.h"
#include "GraphicsDevice.h"
#include "OpenGLDefs.h"
#include "GpuProgram.h"
#include "GpuBuffer.h"
#include "GpuTexture2D.h"
#include "GpuTextureArray2D.h"
#include "cvars.h"
#include "CarnageGame.h"

#ifdef __APPLE__
// CoreGraphics function, the SDK header conflicts with the game Point and Rect types
extern "C" int CGCursorIsVisible(void);
#endif

GraphicsDevice gGraphicsDevice;

//////////////////////////////////////////////////////////////////////////

// glfw to native input mapping
static eKeycode GlfwKeycodeToNative(int keycode)
{
    switch (keycode)
    {
        case GLFW_KEY_ESCAPE: return eKeycode_ESCAPE;
        case GLFW_KEY_SPACE: return eKeycode_SPACE;
        case GLFW_KEY_PAGE_UP: return eKeycode_PAGE_UP;
        case GLFW_KEY_PAGE_DOWN: return eKeycode_PAGE_DOWN;
        case GLFW_KEY_HOME: return eKeycode_HOME;
        case GLFW_KEY_END: return eKeycode_END;
        case GLFW_KEY_INSERT: return eKeycode_INSERT;
        case GLFW_KEY_DELETE: return eKeycode_DELETE;
        case GLFW_KEY_RIGHT_CONTROL: return eKeycode_RIGHT_CTRL;
        case GLFW_KEY_LEFT_CONTROL: return eKeycode_LEFT_CTRL;
        case GLFW_KEY_BACKSPACE: return eKeycode_BACKSPACE;
        case GLFW_KEY_ENTER: return eKeycode_ENTER;
        case GLFW_KEY_TAB: return eKeycode_TAB;
        case GLFW_KEY_GRAVE_ACCENT: return eKeycode_TILDE;
        case GLFW_KEY_LEFT_SHIFT: return eKeycode_SHIFT;
        case GLFW_KEY_RIGHT_SHIFT: return eKeycode_SHIFT;
        case GLFW_KEY_F1: return eKeycode_F1;
        case GLFW_KEY_F2: return eKeycode_F2;
        case GLFW_KEY_F3: return eKeycode_F3;
        case GLFW_KEY_F4: return eKeycode_F4;
        case GLFW_KEY_F5: return eKeycode_F5;
        case GLFW_KEY_F6: return eKeycode_F6;
        case GLFW_KEY_F7: return eKeycode_F7;
        case GLFW_KEY_F8: return eKeycode_F8;
        case GLFW_KEY_F9: return eKeycode_F9;
        case GLFW_KEY_F10: return eKeycode_F10;
        case GLFW_KEY_F11: return eKeycode_F11;
        case GLFW_KEY_F12: return eKeycode_F12;

        case GLFW_KEY_A: return eKeycode_A;
        case GLFW_KEY_B: return eKeycode_B;
        case GLFW_KEY_C: return eKeycode_C;
        case GLFW_KEY_D: return eKeycode_D;
        case GLFW_KEY_E: return eKeycode_E;
        case GLFW_KEY_F: return eKeycode_F;
        case GLFW_KEY_G: return eKeycode_G;
        case GLFW_KEY_H: return eKeycode_H;
        case GLFW_KEY_I: return eKeycode_I;
        case GLFW_KEY_J: return eKeycode_J;
        case GLFW_KEY_K: return eKeycode_K;
        case GLFW_KEY_L: return eKeycode_L;
        case GLFW_KEY_M: return eKeycode_M;
        case GLFW_KEY_N: return eKeycode_N;
        case GLFW_KEY_O: return eKeycode_O;
        case GLFW_KEY_P: return eKeycode_P;
        case GLFW_KEY_Q: return eKeycode_Q;
        case GLFW_KEY_R: return eKeycode_R;
        case GLFW_KEY_S: return eKeycode_S;
        case GLFW_KEY_T: return eKeycode_T;
        case GLFW_KEY_U: return eKeycode_U;
        case GLFW_KEY_V: return eKeycode_V;
        case GLFW_KEY_W: return eKeycode_W;
        case GLFW_KEY_X: return eKeycode_X;
        case GLFW_KEY_Y: return eKeycode_Y;
        case GLFW_KEY_Z: return eKeycode_Z;

        case GLFW_KEY_0: return eKeycode_0;
        case GLFW_KEY_1: return eKeycode_1;
        case GLFW_KEY_2: return eKeycode_2;
        case GLFW_KEY_3: return eKeycode_3;
        case GLFW_KEY_4: return eKeycode_4;
        case GLFW_KEY_5: return eKeycode_5;
        case GLFW_KEY_6: return eKeycode_6;
        case GLFW_KEY_7: return eKeycode_7;
        case GLFW_KEY_8: return eKeycode_8;
        case GLFW_KEY_9: return eKeycode_9;
        case GLFW_KEY_LEFT: return eKeycode_LEFT;
        case GLFW_KEY_RIGHT: return eKeycode_RIGHT;
        case GLFW_KEY_UP: return eKeycode_UP;
        case GLFW_KEY_DOWN: return eKeycode_DOWN;
    }
    return eKeycode_null;
}

static eMButton GlfwMouseButtonToNative(int mbutton)
{
    switch (mbutton)
    {
        case GLFW_MOUSE_BUTTON_LEFT: return eMButton_LEFT;
        case GLFW_MOUSE_BUTTON_RIGHT: return eMButton_RIGHT;
        case GLFW_MOUSE_BUTTON_MIDDLE: return eMButton_MIDDLE;
    }
    return eMButton_null;
}

#ifndef __EMSCRIPTEN__
static eGamepadButton GlfwGamepadButtonToNative(int gpbutton)
{
    switch(gpbutton)
    {
        case GLFW_GAMEPAD_BUTTON_A: return eGamepadButton_A;
        case GLFW_GAMEPAD_BUTTON_B: return eGamepadButton_B;
        case GLFW_GAMEPAD_BUTTON_X: return eGamepadButton_X;
        case GLFW_GAMEPAD_BUTTON_Y: return eGamepadButton_Y;
        case GLFW_GAMEPAD_BUTTON_LEFT_BUMPER: return eGamepadButton_LeftBumper;
        case GLFW_GAMEPAD_BUTTON_RIGHT_BUMPER: return eGamepadButton_RightBumper;
        case GLFW_GAMEPAD_BUTTON_BACK: return eGamepadButton_Back;
        case GLFW_GAMEPAD_BUTTON_START: return eGamepadButton_Start;
        case GLFW_GAMEPAD_BUTTON_GUIDE: return eGamepadButton_Guide;
        case GLFW_GAMEPAD_BUTTON_LEFT_THUMB: return eGamepadButton_LeftThumb;
        case GLFW_GAMEPAD_BUTTON_RIGHT_THUMB: return eGamepadButton_RightThumb;
        case GLFW_GAMEPAD_BUTTON_DPAD_UP: return eGamepadButton_DPAD_Up;
        case GLFW_GAMEPAD_BUTTON_DPAD_RIGHT: return eGamepadButton_DPAD_Right;
        case GLFW_GAMEPAD_BUTTON_DPAD_DOWN: return eGamepadButton_DPAD_Down;
        case GLFW_GAMEPAD_BUTTON_DPAD_LEFT: return eGamepadButton_DPAD_Left;
    };
    return eGamepadButton_null;
}

//////////////////////////////////////////////////////////////////////////

// glfwGetJoystickName returns NULL after the joystick is disconnected, so keep the last known name per slot
static std::string gJoystickNames[GLFW_JOYSTICK_LAST + 1];
#endif

// monitor whose area contains the window centre, otherwise the primary one
static GLFWmonitor* GetMonitorAtWindow(GLFWwindow* window)
{
    if (window == nullptr)
        return ::glfwGetPrimaryMonitor();

    int windowPosX = 0;
    int windowPosY = 0;
    int windowWidth = 0;
    int windowHeight = 0;
    ::glfwGetWindowPos(window, &windowPosX, &windowPosY);
    ::glfwGetWindowSize(window, &windowWidth, &windowHeight);

    const int centerX = windowPosX + windowWidth / 2;
    const int centerY = windowPosY + windowHeight / 2;

    int monitorsCount = 0;
    GLFWmonitor** monitors = ::glfwGetMonitors(&monitorsCount);
    for (int imonitor = 0; imonitor < monitorsCount; ++imonitor)
    {
        const GLFWvidmode* mode = ::glfwGetVideoMode(monitors[imonitor]);
        if (mode == nullptr)
            continue;

        int monitorPosX = 0;
        int monitorPosY = 0;
        ::glfwGetMonitorPos(monitors[imonitor], &monitorPosX, &monitorPosY);
        if (centerX >= monitorPosX && centerX < (monitorPosX + mode->width) &&
            centerY >= monitorPosY && centerY < (monitorPosY + mode->height))
        {
            return monitors[imonitor];
        }
    }
    return ::glfwGetPrimaryMonitor();
}

// 0 0 means "not set": run at the monitor's current video mode
static bool IsFullscreenModeSpecified(const Point& dims)
{
    return dims.x > 0 && dims.y > 0;
}

// Resolves the fullscreen window size and refresh rate, an explicit mode wins over the monitor one
static bool ResolveFullscreenMode(GLFWmonitor* monitor, const Point& requestedDims, Point& modeDims, int* refreshRate)
{
    if (monitor == nullptr)
        return false;

    const GLFWvidmode* videoMode = ::glfwGetVideoMode(monitor);
    if (videoMode == nullptr)
        return false;

    if (IsFullscreenModeSpecified(requestedDims))
    {
        modeDims = requestedDims;
        if (refreshRate)
        {
            *refreshRate = GLFW_DONT_CARE; // pick the highest refresh rate available for that size
        }
    }
    else
    {
        modeDims = Point(videoMode->width, videoMode->height);
        if (refreshRate)
        {
            *refreshRate = videoMode->refreshRate;
        }
    }
    return true;
}

// The size the window actually got, the driver and the window manager can pick something else
static bool QueryWindowSize(GLFWwindow* window, Point& windowDims)
{
    int width = 0;
    int height = 0;
    if (window != nullptr)
    {
        ::glfwGetWindowSize(window, &width, &height);
    }
    if (width <= 0 || height <= 0)
        return false;

    windowDims = Point(width, height);
    return true;
}

// Warns when an explicit fullscreen mode was granted with a different size
static void LogGrantedFullscreenMode(const Point& requestedDims, const Point& grantedDims)
{
    if (IsFullscreenModeSpecified(requestedDims) && requestedDims != grantedDims)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Requested fullscreen mode %dx%d, got %dx%d",
            requestedDims.x, requestedDims.y, grantedDims.x, grantedDims.y);
    }
}

// Window position that centres a window of the given size on the monitor's work area
static Point GetCenteredWindowPos(GLFWmonitor* monitor, const Point& windowDims)
{
    if (monitor != nullptr)
    {
        int areaPosX = 0;
        int areaPosY = 0;
        int areaWidth = 0;
        int areaHeight = 0;
        ::glfwGetMonitorWorkarea(monitor, &areaPosX, &areaPosY, &areaWidth, &areaHeight);
        if (areaWidth > 0 && areaHeight > 0)
        {
            return Point(areaPosX + (areaWidth - windowDims.x) / 2,
                areaPosY + (areaHeight - windowDims.y) / 2);
        }
    }
    return Point(60, 60); // the window position used before the window mode was switched at runtime
}

GraphicsDevice::GraphicsDevice()
    : mCurrentStates()
    , mViewportRect()
    , mFramebufferScale(1.0f, 1.0f)
    , mCursorScale(1.0f, 1.0f)
    , mGraphicsWindow()
    , mWindowedScreenResolution()
{
}

GraphicsDevice::~GraphicsDevice()
{
    debug_assert(!IsDeviceInited());
}

bool GraphicsDevice::Initialize()
{
    if (IsDeviceInited())
    {
        Deinit();
    }

    ::glfwSetErrorCallback([](int errorCode, const char * errorString)
        {
            gConsole.LogMessage(eLogMessage_Error, "GLFW error occurred: %s", errorString);
        });

    bool enableVSync = gCvarGraphicsVSync.mValue;
    bool enableFullscreen = gCvarGraphicsFullscreen.mValue;

    if (::glfwInit() == GL_FALSE)
    {
        gConsole.LogMessage(eLogMessage_Warning, "GLFW initialization failed");
        return false;
    }

    // dump some information
    gConsole.LogMessage(eLogMessage_Info, "GLFW version string: %s", ::glfwGetVersionString());
    gConsole.LogMessage(eLogMessage_Info, "OpenGL %d.%d %s",
        OPENGL_CONTEXT_MAJOR_VERSION, 
        OPENGL_CONTEXT_MINOR_VERSION,
#ifdef OPENGL_CORE_PROFILE
        "(Core profile)"
#else 
        ""
#endif   
    );

#ifndef __EMSCRIPTEN__
    // extended gamepad mappings (SDL_GameControllerDB format), so more controllers are recognized as gamepads
    {
        std::string gamepadMappings;
        if (gFiles.ReadTextFile("config/gamecontrollerdb.txt", gamepadMappings))
        {
            if (::glfwUpdateGamepadMappings(gamepadMappings.c_str()) == GLFW_TRUE)
            {
                gConsole.LogMessage(eLogMessage_Info, "Applied extended gamepad mappings");
            }
            else
            {
                gConsole.LogMessage(eLogMessage_Warning, "Cannot parse config/gamecontrollerdb.txt");
            }
        }
    }
#endif

    GLFWmonitor* graphicsMonitor = nullptr;
    GLFWmonitor* primaryMonitor = ::glfwGetPrimaryMonitor();

    // windowed mode uses r_windowDims, an invalid value falls back to the default
    Point windowDims = gCvarGraphicsWindowDims.mValue;
    if (windowDims.x <= 0 || windowDims.y <= 0)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Invalid r_windowDims value, using default");
        windowDims = gCvarGraphicsWindowDims.mDefaultValue;
    }
    mWindowedScreenResolution = windowDims;
    mScreenResolution = mWindowedScreenResolution;

    const Point requestedDims = gCvarGraphicsFullscreenDims.mValue;

    if (enableFullscreen)
    {
        Point modeDims;
        if (ResolveFullscreenMode(primaryMonitor, requestedDims, modeDims, nullptr))
        {
            graphicsMonitor = primaryMonitor;
            mScreenResolution = modeDims;
        }
        else
        {
            gConsole.LogMessage(eLogMessage_Warning, "Cannot query primary monitor, starting windowed");
            enableFullscreen = false;

            // keep the archived cvar in line with the mode the window actually got
            gCvarGraphicsFullscreen.mValue = false;
        }
    }

    // opengl params
#ifdef OPENGL_CORE_PROFILE
    ::glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    ::glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#endif

    ::glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, OPENGL_CONTEXT_MAJOR_VERSION);
    ::glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, OPENGL_CONTEXT_MINOR_VERSION);
    // setup window params
    ::glfwWindowHint(GLFW_RESIZABLE, GL_FALSE);
    ::glfwWindowHint(GLFW_RED_BITS, 8);
    ::glfwWindowHint(GLFW_GREEN_BITS, 8);
    ::glfwWindowHint(GLFW_BLUE_BITS, 8);
    ::glfwWindowHint(GLFW_ALPHA_BITS, 8);
    ::glfwWindowHint(GLFW_DEPTH_BITS, 24);
    ::glfwWindowHint(GLFW_DOUBLEBUFFER, 1);

    // create window and set current context
    GLFWwindow* graphicsWindow = ::glfwCreateWindow(mScreenResolution.x, mScreenResolution.y, GAME_TITLE, graphicsMonitor, nullptr);
    debug_assert(graphicsWindow);
    if (!graphicsWindow)
    {
        gConsole.LogMessage(eLogMessage_Warning, "glfwCreateWindow failed");
        ::glfwTerminate();
        return false;
    }
    // setup current opengl context and register callback handlers
    ::glfwMakeContextCurrent(graphicsWindow);
    ::glfwSetMouseButtonCallback(graphicsWindow, [](GLFWwindow*, int button, int action, int mods)
        {
            if (action == GLFW_REPEAT)
                return;

            eMButton mbuttonNative = GlfwMouseButtonToNative(button);
            if (mbuttonNative != eMButton_null)
            {
                MouseButtonInputEvent ev { mbuttonNative, mods, action == GLFW_PRESS };
                gInputs.InputEvent(ev);
            }
        });
    ::glfwSetKeyCallback(graphicsWindow, [](GLFWwindow*, int keycode, int scancode, int action, int mods)
        {
        if (action == GLFW_REPEAT)
            return;

            eKeycode keycodeNative = GlfwKeycodeToNative(keycode);
            if (keycodeNative != eKeycode_null)
            {
                KeyInputEvent ev { keycodeNative, scancode, mods, action == GLFW_PRESS };
                gInputs.InputEvent(ev);
            }
        });
    ::glfwSetCharCallback(graphicsWindow, [](GLFWwindow*, unsigned int unicodechar)
        {
            KeyCharEvent ev ( unicodechar );
            gInputs.InputEvent(ev);
        });
    ::glfwSetScrollCallback(graphicsWindow, [](GLFWwindow*, double xscroll, double yscroll)
        {
            MouseScrollInputEvent ev 
            { 
                static_cast<int>(xscroll), 
                static_cast<int>(yscroll) 
            };
            gInputs.InputEvent(ev);
        });
    ::glfwSetCursorPosCallback(graphicsWindow, [](GLFWwindow*, double xposition, double yposition)
        {
            MouseMovedInputEvent ev 
            { 
                static_cast<int>(xposition * gGraphicsDevice.mCursorScale.x),
                static_cast<int>(yposition * gGraphicsDevice.mCursorScale.y),
            };
            gInputs.InputEvent(ev);
        });
    ::glfwSetFramebufferSizeCallback(graphicsWindow, [](GLFWwindow*, int, int)
        {
            // framebuffer size changes when window moves to a monitor with different scale
            // or when fullscreen mode changes
            gGraphicsDevice.UpdateFramebufferScale();
            gGraphicsDevice.ApplyViewportRect();
            gGraphicsDevice.ApplyScissorRect();
        });
#ifndef __EMSCRIPTEN__
    ::glfwSetJoystickCallback([](int gamepad, int gamepadStatus)
        {
            bool isConnected = (gamepadStatus == GLFW_CONNECTED);
            bool isGamepad = isConnected && (::glfwJoystickIsGamepad(gamepad) == GLFW_TRUE);
            if (isConnected)
            {
                const char* joystickName = ::glfwGetJoystickName(gamepad);
                const char* joystickGuid = ::glfwGetJoystickGUID(gamepad);
                gJoystickNames[gamepad] = joystickName ? joystickName : "";
                gConsole.LogMessage(eLogMessage_Info, "Joystick %d: '%s' guid '%s' gamepad: %s connected",
                    gamepad,
                    gJoystickNames[gamepad].c_str(),
                    joystickGuid ? joystickGuid : "",
                    isGamepad ? "yes" : "no");
            }
            else
            {
                gConsole.LogMessage(eLogMessage_Info, "Joystick %d '%s' disconnected",
                    gamepad,
                    gJoystickNames[gamepad].c_str());
            }

            if (gamepad < eGamepadID_COUNT)
            {
                gInputs.SetGamepadPresent(gamepad, isGamepad);
            }
        });
#endif

    // setup opengl extensions
    if (!InitializeOGLExtensions())
    {
        ::glfwDestroyWindow(graphicsWindow);
        ::glfwTerminate();
        return false;
    }

    // clear opengl errors
    glClearError();

    mGraphicsWindow = graphicsWindow;

    // the driver may have picked the closest video mode, follow what the window actually got
    if (IsFullscreen())
    {
        Point grantedDims;
        if (QueryWindowSize(mGraphicsWindow, grantedDims))
        {
            mScreenResolution = grantedDims;
            LogGrantedFullscreenMode(requestedDims, grantedDims);
        }
    }

    gConsole.LogMessage(eLogMessage_Info, "GraphicsDevice Initialization (%dx%d, Vsync: %s, Fullscreen: %s)",
        mScreenResolution.x, mScreenResolution.y,
        enableVSync ? "enabled" : "disabled",
        enableFullscreen ? "yes" : "no");

    QueryGraphicsDeviceCaps();

    // create global vertex array object
    ::glGenVertexArrays(1, &mGraphicsContext.mVaoHandle);
    glCheckError();

    ::glBindVertexArray(mGraphicsContext.mVaoHandle);
    glCheckError();

    // scissor test always enabled
    ::glEnable(GL_SCISSOR_TEST);
    glCheckError();

    UpdateFramebufferScale();
    // setup viewport
    mViewportRect.Set(0, 0, mScreenResolution.x, mScreenResolution.y);
    ApplyViewportRect();

    // default value for scissor is whole viewport
    mScissorBox = mViewportRect;
    ApplyScissorRect();

    ::glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glCheckError();

    ::glEnable(GL_PROGRAM_POINT_SIZE);
    glCheckError();

    // force clear screen at stratup
    ::glfwSwapBuffers(mGraphicsWindow);
    glCheckError();

    // setup default render state
    RenderStates defaultRenderStates;
    InternalSetRenderStates(defaultRenderStates, true);

    EnableVSync(enableVSync);

    // init gamepads
#ifndef __EMSCRIPTEN__
    for (int jid = 0; jid < GLFW_JOYSTICK_LAST + 1; ++jid)
    {
        if (::glfwJoystickPresent(jid) == GLFW_FALSE)
        {
            continue;
        }

        bool isGamepad = ::glfwJoystickIsGamepad(jid) == GLFW_TRUE;
        const char* joystickName = ::glfwGetJoystickName(jid);
        const char* joystickGuid = ::glfwGetJoystickGUID(jid);
        gJoystickNames[jid] = joystickName ? joystickName : "";
        gConsole.LogMessage(eLogMessage_Info, "Joystick %d: '%s' guid '%s' gamepad: %s",
            jid, 
            gJoystickNames[jid].c_str(),
            joystickGuid ? joystickGuid : "",
            isGamepad ? "yes" : "no");

        if (jid < eGamepadID_COUNT)
        {
            gInputs.SetGamepadPresent(jid, isGamepad);
        }
    }
#endif // __EMSCRIPTEN__

    // reset modified cvars
    gCvarGraphicsFullscreen.ClearModified();
    gCvarGraphicsWindowDims.ClearModified();
    gCvarGraphicsFullscreenDims.ClearModified();
    gCvarGraphicsVSync.ClearModified();
    return true;
}

void GraphicsDevice::Deinit()
{
    if (!IsDeviceInited())
        return;

    mScreenResolution.x = 0;
    mScreenResolution.y = 0;
    mFramebufferScale = glm::vec2(1.0f, 1.0f);
    mCursorScale = glm::vec2(1.0f, 1.0f);

    // destroy vertex array object
    ::glBindVertexArray(0);
    glCheckError();

    ::glDeleteVertexArrays(1, &mGraphicsContext.mVaoHandle);
    glCheckError();

    if (mGraphicsWindow) // shutdown glfw system
    {
        ::glfwDestroyWindow(mGraphicsWindow);
        ::glfwTerminate();

        mGraphicsWindow = nullptr;
    }
}

void GraphicsDevice::EnableVSync(bool vsyncEnabled)
{
    if (!IsDeviceInited())
        return;

    ::glfwSwapInterval(vsyncEnabled ? 1 : 0);
}

void GraphicsDevice::SetCursorVisible(bool isVisible)
{
    if (mGraphicsWindow == nullptr)
        return;

    const int currentMode = ::glfwGetInputMode(mGraphicsWindow, GLFW_CURSOR);
    if (currentMode == GLFW_CURSOR_DISABLED)
        return;

    const int cursorMode = isVisible ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_HIDDEN;
    if (currentMode != cursorMode)
    {
        ::glfwSetInputMode(mGraphicsWindow, GLFW_CURSOR, cursorMode);
    }

#ifdef __APPLE__
    // macOS can show the cursor at the Dock edge without GLFW knowing, so hide it again
    if (!isVisible && IsCursorHidden() && CGCursorIsVisible())
    {
        ::glfwSetInputMode(mGraphicsWindow, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        ::glfwSetInputMode(mGraphicsWindow, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);
    }
#endif
}

bool GraphicsDevice::IsCursorHidden() const
{
    if (mGraphicsWindow == nullptr)
        return false;

    return ::glfwGetInputMode(mGraphicsWindow, GLFW_CURSOR) != GLFW_CURSOR_NORMAL
        && ::glfwGetWindowAttrib(mGraphicsWindow, GLFW_FOCUSED)
        && ::glfwGetWindowAttrib(mGraphicsWindow, GLFW_HOVERED);
}

bool GraphicsDevice::IsFullscreen() const
{
    // ask GLFW instead of mirroring the state, a monitor disconnect switches the window to windowed
    return mGraphicsWindow != nullptr && ::glfwGetWindowMonitor(mGraphicsWindow) != nullptr;
}

void GraphicsDevice::EnableFullscreen(bool fullscreenEnabled)
{
#ifdef __EMSCRIPTEN__
    return; // fullscreen mode is not available
#endif

    if (!IsDeviceInited())
        return;

    if (fullscreenEnabled == IsFullscreen())
        return;

    const Point prevScreenResolution = mScreenResolution;

    if (fullscreenEnabled)
    {
        GLFWmonitor* monitor = GetMonitorAtWindow(mGraphicsWindow);
        const Point requestedDims = gCvarGraphicsFullscreenDims.mValue;
        Point modeDims;
        int refreshRate = 0;
        if (!ResolveFullscreenMode(monitor, requestedDims, modeDims, &refreshRate))
        {
            gConsole.LogMessage(eLogMessage_Warning, "Cannot query monitor video mode");
            gCvarGraphicsFullscreen.mValue = IsFullscreen();
            return;
        }

        mWindowedScreenResolution = mScreenResolution;
        mScreenResolution = modeDims;
        ::glfwSetWindowMonitor(mGraphicsWindow, monitor, 0, 0, modeDims.x, modeDims.y, refreshRate);
        if (!IsFullscreen())
        {
            gConsole.LogMessage(eLogMessage_Warning, "Failed to switch to fullscreen");
            mScreenResolution = mWindowedScreenResolution;
            gCvarGraphicsFullscreen.mValue = IsFullscreen();
            return;
        }

        // the driver may have picked the closest video mode, follow what the window actually got
        Point grantedDims;
        if (QueryWindowSize(mGraphicsWindow, grantedDims))
        {
            mScreenResolution = grantedDims;
            LogGrantedFullscreenMode(requestedDims, grantedDims);
        }
    }
    else
    {
        GLFWmonitor* restoreMonitor = GetMonitorAtWindow(mGraphicsWindow);
        mScreenResolution = mWindowedScreenResolution;

        // restore the window centred on the monitor it was fullscreen on
        const Point windowPos = GetCenteredWindowPos(restoreMonitor, mScreenResolution);
        ::glfwSetWindowMonitor(mGraphicsWindow, nullptr, windowPos.x, windowPos.y,
            mScreenResolution.x, mScreenResolution.y, 0);

        // the window manager can clamp the window to the work area
        Point grantedDims;
        if (QueryWindowSize(mGraphicsWindow, grantedDims))
        {
            mScreenResolution = grantedDims;
        }
    }

    // keep the archived cvar in line with the window, the switch can fail
    gCvarGraphicsFullscreen.mValue = IsFullscreen();

    if (prevScreenResolution != mScreenResolution)
    {
        ScreenResolutionChanged(prevScreenResolution);
    }
}

void GraphicsDevice::ScreenResolutionChanged(const Point& prevResolution)
{
    UpdateFramebufferScale();

    mViewportRect.Set(0, 0, mScreenResolution.x, mScreenResolution.y);
    ApplyViewportRect();

    mScissorBox = mViewportRect;
    ApplyScissorRect();

    // notify
    gCarnageGame.ScreenResolutionChanged();
}

GpuTexture2D* GraphicsDevice::CreateTexture2D()
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return nullptr;
    }

    GpuTexture2D* texture = new GpuTexture2D(mGraphicsContext);
    return texture;
}

GpuTexture2D* GraphicsDevice::CreateTexture2D(eTextureFormat textureFormat, int sizex, int sizey, const void* sourceData)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return nullptr;
    }

    GpuTexture2D* texture = new GpuTexture2D(mGraphicsContext);
    if (!texture->Setup(textureFormat, sizex, sizey, sourceData))
    {
        DestroyTexture(texture);
        return nullptr;
    }
    return texture;
}

GpuTextureArray2D* GraphicsDevice::CreateTextureArray2D()
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return nullptr;
    }

    GpuTextureArray2D* texture = new GpuTextureArray2D(mGraphicsContext);
    return texture;   
}

GpuTextureArray2D* GraphicsDevice::CreateTextureArray2D(eTextureFormat textureFormat, int sizex, int sizey, int layersCount, const void* sourceData)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return nullptr;
    }

    GpuTextureArray2D* texture = new GpuTextureArray2D(mGraphicsContext);
    if (!texture->Setup(textureFormat, sizex, sizey, layersCount, sourceData))
    {
        DestroyTexture(texture);
        return nullptr;
    }
    return texture;
}

GpuProgram* GraphicsDevice::CreateRenderProgram()
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return nullptr;
    }

    GpuProgram* program = new GpuProgram(mGraphicsContext);
    return program;
}

GpuProgram* GraphicsDevice::CreateRenderProgram(const char* shaderSource)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return nullptr;
    }

    GpuProgram* program = new GpuProgram(mGraphicsContext);
    if (!program->CompileSourceCode(shaderSource))
    {
        DestroyProgram(program);
        return nullptr;
    }
    return program;
}

GpuBuffer* GraphicsDevice::CreateBuffer(eBufferContent bufferContent)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return nullptr;
    }
    debug_assert(bufferContent < eBufferContent_COUNT);
    GpuBuffer* bufferObject = new GpuBuffer(mGraphicsContext, bufferContent);
    return bufferObject;
}

GpuBuffer* GraphicsDevice::CreateBuffer(eBufferContent bufferContent, eBufferUsage bufferUsage, unsigned int bufferLength, const void* dataBuffer)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return nullptr;
    }
    debug_assert(bufferContent < eBufferContent_COUNT);
    GpuBuffer* bufferObject = new GpuBuffer(mGraphicsContext, bufferContent);
    if (!bufferObject->Setup(bufferUsage, bufferLength, dataBuffer))
    {
        DestroyBuffer(bufferObject);
        return nullptr;
    }
    return bufferObject;
}

void GraphicsDevice::BindVertexBuffer(GpuBuffer* sourceBuffer, const VertexFormat& streamDefinition)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return;
    }
    debug_assert(mGraphicsContext.mCurrentProgram);
    if (sourceBuffer)
    {
        debug_assert(sourceBuffer->mContent == eBufferContent_Vertices);
    }

    if (mGraphicsContext.mCurrentBuffers[eBufferContent_Vertices] != sourceBuffer)
    {
        GLenum bufferTargetGL = EnumToGL(eBufferContent_Vertices);
        mGraphicsContext.mCurrentBuffers[eBufferContent_Vertices] = sourceBuffer;
        ::glBindBuffer(bufferTargetGL, sourceBuffer ? sourceBuffer->mResourceHandle : 0);
        glCheckError();
    }

    if (sourceBuffer)
    {
        SetupVertexAttributes(streamDefinition);
    }
}

void GraphicsDevice::BindIndexBuffer(GpuBuffer* sourceBuffer)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return;
    }

    if (sourceBuffer)
    {
        debug_assert(sourceBuffer->mContent == eBufferContent_Indices);
    }
    
    if (mGraphicsContext.mCurrentBuffers[eBufferContent_Indices] == sourceBuffer)
        return;

    mGraphicsContext.mCurrentBuffers[eBufferContent_Indices] = sourceBuffer;
    GLenum bufferTargetGL = EnumToGL(eBufferContent_Indices);
    ::glBindBuffer(bufferTargetGL, sourceBuffer ? sourceBuffer->mResourceHandle : 0);
    glCheckError();
}

void GraphicsDevice::BindTexture(eTextureUnit textureUnit, GpuTexture2D* texture)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return;
    }

    debug_assert(textureUnit < eTextureUnit_COUNT);
    if (mGraphicsContext.mCurrentTextures[textureUnit].mTexture2D == texture)
        return;

    ActivateTextureUnit(textureUnit);

    mGraphicsContext.mCurrentTextures[textureUnit].mTexture2D = texture;
    ::glBindTexture(GL_TEXTURE_2D, texture ? texture->mResourceHandle : 0);
    glCheckError();
}

void GraphicsDevice::BindTexture(eTextureUnit textureUnit, GpuTextureArray2D* texture)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return;
    }

    debug_assert(textureUnit < eTextureUnit_COUNT);
    if (mGraphicsContext.mCurrentTextures[textureUnit].mTextureArray2D == texture)
        return;

    ActivateTextureUnit(textureUnit);

    mGraphicsContext.mCurrentTextures[textureUnit].mTextureArray2D = texture;
    ::glBindTexture(GL_TEXTURE_2D_ARRAY, texture ? texture->mResourceHandle : 0);
    glCheckError();
}

void GraphicsDevice::BindRenderProgram(GpuProgram* program)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return;
    }

    if (mGraphicsContext.mCurrentProgram == program)
        return;

    ::glUseProgram(program ? program->mResourceHandle : 0);
    glCheckError();
    if (program)
    {
        bool programAttributes[eVertexAttribute_MAX] = {};
        for (int streamIndex = 0; streamIndex < eVertexAttribute_MAX; ++streamIndex)
        {
            if (program->mAttributes[streamIndex] == GpuVariableNULL)
                continue;

            programAttributes[program->mAttributes[streamIndex]] = true;
        }

        // setup attribute streams
        for (int ivattribute = 0; ivattribute < eVertexAttribute_COUNT; ++ivattribute)
        {
            if (programAttributes[ivattribute])
            {
                ::glEnableVertexAttribArray(ivattribute);
                glCheckError();
            }
            else
            {
                ::glDisableVertexAttribArray(ivattribute);
                glCheckError();
            }
        }
    }
    else
    {
        for (int ivattribute = 0; ivattribute < eVertexAttribute_MAX; ++ivattribute)
        {
            ::glDisableVertexAttribArray(ivattribute);
            glCheckError();
        }
    }
    mGraphicsContext.mCurrentProgram = program;
}

void GraphicsDevice::DestroyTexture(GpuTexture2D* textureResource)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return;
    }

    SafeDelete(textureResource);
}

void GraphicsDevice::DestroyTexture(GpuTextureArray2D* textureResource)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return;
    }

    SafeDelete(textureResource); 
}

void GraphicsDevice::DestroyProgram(GpuProgram* programResource)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return;
    }

    SafeDelete(programResource);
}

void GraphicsDevice::DestroyBuffer(GpuBuffer* bufferResource)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return;
    }

    SafeDelete(bufferResource);
}

void GraphicsDevice::RenderIndexedPrimitives(ePrimitiveType primitive, eIndicesType indices, unsigned int offset, unsigned int numIndices)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return;
    }

    GpuBuffer* indexBuffer = mGraphicsContext.mCurrentBuffers[eBufferContent_Indices];
    GpuBuffer* vertexBuffer = mGraphicsContext.mCurrentBuffers[eBufferContent_Vertices];
    debug_assert(indexBuffer && vertexBuffer && mGraphicsContext.mCurrentProgram);

    GLenum primitives = EnumToGL(primitive);
    GLenum indicesTypeGL = EnumToGL(indices);
    ::glDrawElements(primitives, numIndices, indicesTypeGL, BUFFER_OFFSET(offset));
    glCheckError();
}

void GraphicsDevice::RenderIndexedPrimitives(ePrimitiveType primitive, eIndicesType indices, unsigned int offset, unsigned int numIndices, unsigned int baseVertex)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return;
    }

    GpuBuffer* indexBuffer = mGraphicsContext.mCurrentBuffers[eBufferContent_Indices];
    GpuBuffer* vertexBuffer = mGraphicsContext.mCurrentBuffers[eBufferContent_Vertices];
    debug_assert(indexBuffer && vertexBuffer && mGraphicsContext.mCurrentProgram);

    GLenum primitives = EnumToGL(primitive);
    GLenum indicesTypeGL = EnumToGL(indices);
    ::glDrawElementsBaseVertex(primitives, numIndices, indicesTypeGL, BUFFER_OFFSET(offset), baseVertex);
    glCheckError();
}

void GraphicsDevice::RenderPrimitives(ePrimitiveType primitiveType, unsigned int firstIndex, unsigned int numElements)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return;
    }

    GpuBuffer* vertexBuffer = mGraphicsContext.mCurrentBuffers[eBufferContent_Vertices];
    debug_assert(vertexBuffer && mGraphicsContext.mCurrentProgram);

    GLenum primitives = EnumToGL(primitiveType);
    ::glDrawArrays(primitives, firstIndex, numElements);
    glCheckError();
}

void GraphicsDevice::Present()
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return;
    }

    ::glfwSwapBuffers(mGraphicsWindow);
    // process window messages
    ::glfwPollEvents();
    if (::glfwWindowShouldClose(mGraphicsWindow) == GL_TRUE)
    {
        gSystem.QuitRequest();
        return;
    }
    ProcessGamepadsInputs();
}

void GraphicsDevice::ProcessGamepadsInputs()
{
#ifndef __EMSCRIPTEN__
    GLFWgamepadstate gamepadstate;

    for (int icurr = 0; icurr < eGamepadID_COUNT; ++icurr)
    {
        GamepadState& currGamepad = gInputs.mGamepadsState[icurr];
        if (!currGamepad.mPresent)
            continue;

        if (::glfwGetGamepadState(icurr, &gamepadstate) != GLFW_TRUE)
            continue;

        for (int ibutton = 0; ibutton < GLFW_GAMEPAD_BUTTON_LAST + 1; ++ibutton)
        {
            eGamepadButton buttonNative = GlfwGamepadButtonToNative(ibutton);
            if (buttonNative == eGamepadButton_null)
                continue;

            bool newPressed = gamepadstate.buttons[ibutton] == GLFW_PRESS;
            if (currGamepad.mButtons[buttonNative] == newPressed)
                continue;

            GamepadInputEvent inputEvent { icurr, buttonNative, newPressed };
            gInputs.InputEvent(inputEvent);
        }
        
        // triggers
        bool leftTriggerPressed = gamepadstate.axes[GLFW_GAMEPAD_AXIS_LEFT_TRIGGER] > 0.5f;
        if (leftTriggerPressed != currGamepad.mButtons[eGamepadButton_LeftTrigger])
        {
            GamepadInputEvent inputEvent { icurr, eGamepadButton_LeftTrigger, leftTriggerPressed };
            gInputs.InputEvent(inputEvent);
        }

        bool rightTriggerPressed = gamepadstate.axes[GLFW_GAMEPAD_AXIS_RIGHT_TRIGGER] > 0.5f;
        if (rightTriggerPressed != currGamepad.mButtons[eGamepadButton_RightTrigger])
        {
            GamepadInputEvent inputEvent { icurr, eGamepadButton_RightTrigger, rightTriggerPressed };
            gInputs.InputEvent(inputEvent);
        }
    }
#endif // __EMSCRIPTEN__
}

void GraphicsDevice::SetViewportRect(const Rect& sourceRectangle)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return;
    }

    if (mViewportRect == sourceRectangle)
        return;

    mViewportRect = sourceRectangle;
    ApplyViewportRect();
}

void GraphicsDevice::SetScissorRect(const Rect& sourceRectangle)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return;
    }

    if (mScissorBox == sourceRectangle)
        return;

    mScissorBox = sourceRectangle;
    ApplyScissorRect();
}

void GraphicsDevice::UpdateFramebufferScale()
{
    if (mGraphicsWindow == nullptr || mScreenResolution.x <= 0 || mScreenResolution.y <= 0)
        return;

    int windowSizex = 0;
    int windowSizey = 0;
    ::glfwGetWindowSize(mGraphicsWindow, &windowSizex, &windowSizey);

    int framebufferSizex = 0;
    int framebufferSizey = 0;
    ::glfwGetFramebufferSize(mGraphicsWindow, &framebufferSizex, &framebufferSizey);

    // sizes are zero when window is minimized, keep previous values
    if (windowSizex <= 0 || windowSizey <= 0 || framebufferSizex <= 0 || framebufferSizey <= 0)
        return;

    mFramebufferScale.x = (framebufferSizex * 1.0f) / mScreenResolution.x;
    mFramebufferScale.y = (framebufferSizey * 1.0f) / mScreenResolution.y;
    mCursorScale.x = (mScreenResolution.x * 1.0f) / windowSizex;
    mCursorScale.y = (mScreenResolution.y * 1.0f) / windowSizey;

    gConsole.LogMessage(eLogMessage_Info, "Window size: %dx%d, framebuffer size: %dx%d, framebuffer scale: %.2fx%.2f",
        windowSizex, windowSizey,
        framebufferSizex, framebufferSizey,
        mFramebufferScale.x, mFramebufferScale.y);
}

Rect GraphicsDevice::ToFramebufferRect(const Rect& sourceRectangle) const
{
    const int x0 = static_cast<int>(std::lround(sourceRectangle.x * mFramebufferScale.x));
    const int y0 = static_cast<int>(std::lround(sourceRectangle.y * mFramebufferScale.y));
    const int x1 = static_cast<int>(std::lround((sourceRectangle.x + sourceRectangle.w) * mFramebufferScale.x));
    const int y1 = static_cast<int>(std::lround((sourceRectangle.y + sourceRectangle.h) * mFramebufferScale.y));
    return Rect(x0, y0, x1 - x0, y1 - y0);
}

void GraphicsDevice::ApplyViewportRect()
{
    if (!IsDeviceInited())
        return;

    Rect viewportRect = mViewportRect;
    viewportRect.y = mScreenResolution.y - (mViewportRect.y + mViewportRect.h);
    viewportRect = ToFramebufferRect(viewportRect);

    ::glViewport(viewportRect.x, viewportRect.y, viewportRect.w, viewportRect.h);
    glCheckError();
}

void GraphicsDevice::ApplyScissorRect()
{
    if (!IsDeviceInited())
        return;

    Rect scissorRect = ToFramebufferRect(mScissorBox);

    ::glScissor(scissorRect.x, scissorRect.y, scissorRect.w, scissorRect.h);
    glCheckError();
}

void GraphicsDevice::SetClearColor(Color32 clearColor)
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return;
    }

    const float inv = 1.0f / 255.0f;
    ::glClearColor(clearColor.mR * inv, clearColor.mG * inv, clearColor.mB * inv, clearColor.mA * inv);
    glCheckError();
}

void GraphicsDevice::ClearScreen()
{
    if (!IsDeviceInited())
    {
        debug_assert(false);
        return;
    }

    ::glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glCheckError();
}

bool GraphicsDevice::IsDeviceInited() const
{
    return mGraphicsWindow != nullptr;
}

bool GraphicsDevice::InitializeOGLExtensions()
{
    // initialize opengl extensions
    ::glewExperimental = GL_TRUE;

    // initialize glew
    GLenum resultCode = ::glewInit();
    if (resultCode != GLEW_OK)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Could not initialize OpenGL extensions (%s)", ::glewGetErrorString(resultCode));
        return false;
    }

    if (!GLEW_VERSION_3_2)
    {
        gConsole.LogMessage(eLogMessage_Warning, "OpenGL 3.2 API is not available");
    }

    // dump opengl information
    gConsole.LogMessage(eLogMessage_Info, "OpenGL Vendor: %s", ::glGetString(GL_VENDOR));
    gConsole.LogMessage(eLogMessage_Info, "OpenGL Renderer: %s", ::glGetString(GL_RENDERER));
    gConsole.LogMessage(eLogMessage_Info, "OpenGL Version: %s", ::glGetString(GL_VERSION));
    gConsole.LogMessage(eLogMessage_Info, "GLSL Version: %s", ::glGetString(GL_SHADING_LANGUAGE_VERSION));
#if 0
    // query extensions
    GLint glNumExtensions = 0;

    ::glGetIntegerv(GL_NUM_EXTENSIONS, &glNumExtensions);
    if (glNumExtensions > 0)
    {
        gConsole.LogMessage(eLogMessage_Info, "Supported OpenGL Extensions:");
        // enum all extensions
        for (GLint iextension = 0; iextension < glNumExtensions; ++iextension)
        {
            gConsole.LogMessage(eLogMessage_Info, "%s", ::glGetStringi(GL_EXTENSIONS, iextension));
        }
    } // if extensions
#endif

    return true;
}

void GraphicsDevice::SetupVertexAttributes(const VertexFormat& streamDefinition)
{
    GpuProgram* currentProgram = mGraphicsContext.mCurrentProgram;
    for (int iattribute = 0; iattribute < eVertexAttribute_COUNT; ++iattribute)
    {
        if (currentProgram->mAttributes[iattribute] == GpuVariableNULL)
        {
            // current vertex attribute is unused in shader
            continue;
        }

        const auto& attribute = streamDefinition.mAttributes[iattribute];
        if (attribute.mFormat == eVertexAttributeFormat_Unknown)
        {
            debug_assert(false);
            continue;
        }

        unsigned int numComponents = GetAttributeComponentCount(attribute.mFormat);
        if (numComponents == 0)
        {
            debug_assert(numComponents > 0);
            continue;
        }

        GLenum dataType = GetAttributeDataTypeGL(attribute.mFormat);

        if (dataType == GL_FLOAT || attribute.mNormalized)
        {
            // set attribute location
            ::glVertexAttribPointer(currentProgram->mAttributes[iattribute], numComponents, dataType, 
                attribute.mNormalized ? GL_TRUE : GL_FALSE, 
                streamDefinition.mDataStride, BUFFER_OFFSET(attribute.mDataOffset + streamDefinition.mBaseOffset));
        }
        else
        {
            ::glVertexAttribIPointer(currentProgram->mAttributes[iattribute], numComponents, dataType, 
                streamDefinition.mDataStride, BUFFER_OFFSET(attribute.mDataOffset + streamDefinition.mBaseOffset));
        }
        glCheckError();
    }
}

void GraphicsDevice::InternalSetRenderStates(const RenderStates& renderStates, bool forceState)
{
    if (mCurrentStates == renderStates && !forceState)
        return;

#ifndef __EMSCRIPTEN__
    // polygon mode
    if (forceState || (mCurrentStates.mFillMode != renderStates.mFillMode))
    {
        GLenum mode = GL_FILL;
        switch (renderStates.mFillMode)
        {
            case eFillMode_WireFrame: mode = GL_LINE; break;
            case eFillMode_Solid: mode = GL_FILL; break;
            default:
                debug_assert(false);
            break;
        }
        ::glPolygonMode(GL_FRONT_AND_BACK, mode);
        glCheckError();
    }
#endif // __EMSCRIPTEN__

    // depth testing
    if (forceState || !mCurrentStates.MatchFlags(renderStates, RenderStateFlags_DepthTest))
    {
        if (renderStates.IsEnabled(RenderStateFlags_DepthTest))
        {
            ::glEnable(GL_DEPTH_TEST);
        }
        else
        {
            ::glDisable(GL_DEPTH_TEST);
        }
        glCheckError();
    }

    // depth function
    if (forceState || (mCurrentStates.mDepthFunc != renderStates.mDepthFunc))
    {
        GLenum mode = GL_LEQUAL;
        switch (renderStates.mDepthFunc)
        {
            case eDepthTestFunc_NotEqual: mode = GL_NOTEQUAL; break;
            case eDepthTestFunc_Always: mode = GL_ALWAYS; break;
            case eDepthTestFunc_Equal: mode = GL_EQUAL; break;
            case eDepthTestFunc_Less: mode = GL_LESS; break;
            case eDepthTestFunc_Greater: mode = GL_GREATER; break;
            case eDepthTestFunc_LessEqual: mode = GL_LEQUAL; break;
            case eDepthTestFunc_GreaterEqual: mode = GL_GEQUAL; break;
            default:
                debug_assert(false);
            break;
        }
        ::glDepthFunc(mode);
        glCheckError();
    }

    if (forceState || !mCurrentStates.MatchFlags(renderStates, RenderStateFlags_DepthWrite))
    {
        ::glDepthMask(renderStates.IsEnabled(RenderStateFlags_DepthWrite) ? GL_TRUE : GL_FALSE);
        glCheckError();
    }

    if (forceState || !mCurrentStates.MatchFlags(renderStates, RenderStateFlags_ColorWrite))
    {
        const GLboolean isEnabled = renderStates.IsEnabled(RenderStateFlags_ColorWrite) ? GL_TRUE : GL_FALSE;
        ::glColorMask(isEnabled, isEnabled, isEnabled, isEnabled);
        glCheckError();
    }

    // blending
    if (forceState || !mCurrentStates.MatchFlags(renderStates, RenderStateFlags_AlphaBlend))
    {
        if (renderStates.IsEnabled(RenderStateFlags_AlphaBlend))
        {
            ::glEnable(GL_BLEND);
        }
        else
        {
            ::glDisable(GL_BLEND);
        }
        glCheckError();
    }

    if (forceState || (mCurrentStates.mBlendMode != renderStates.mBlendMode))
    {
        GLenum srcFactor = GL_ZERO;
        GLenum dstFactor = GL_ZERO;

        switch (renderStates.mBlendMode)
        {
            case eBlendMode_Alpha:
                srcFactor = GL_SRC_ALPHA;
                dstFactor = GL_ONE_MINUS_SRC_ALPHA;
            break;
            case eBlendMode_Additive:
                srcFactor = GL_SRC_ALPHA;
                dstFactor = GL_ONE;
            break;
            case eBlendMode_Multiply:
                srcFactor = GL_DST_COLOR;
                dstFactor = GL_ZERO;
            break;
            case eBlendMode_Premultiplied:
                srcFactor = GL_ONE;
                dstFactor = GL_ONE_MINUS_SRC_ALPHA;
            break;
            case eBlendMode_Screen:
                srcFactor = GL_ONE_MINUS_DST_COLOR;
                dstFactor = GL_ONE;
            break;
            default:
                debug_assert(false);
            break;
        }

        ::glBlendFunc(srcFactor, dstFactor);
        glCheckError();
    }

    // culling
    if (forceState || !mCurrentStates.MatchFlags(renderStates, RenderStateFlags_FaceCulling))
    {
        if (renderStates.IsEnabled(RenderStateFlags_FaceCulling))
        {
            ::glEnable(GL_CULL_FACE);
        }
        else
        {
            ::glDisable(GL_CULL_FACE);
        }
        glCheckError();
    }

    if (forceState || (mCurrentStates.mCullMode != renderStates.mCullMode))
    {
        GLenum mode = GL_BACK;
        switch (renderStates.mCullMode)
        {
            case eCullMode_Back: mode = GL_BACK; break;
            case eCullMode_Front: mode = GL_FRONT; break;
            case  eCullMode_FrontAndBack: mode = GL_FRONT_AND_BACK; break;
            default:
                debug_assert(false);
            break;
        }
        ::glCullFace(mode);
        glCheckError();
    }

    mCurrentStates = renderStates;
}

void GraphicsDevice::QueryGraphicsDeviceCaps()
{
    mCaps.mFeatures[eGraphicsFeature_NPOT_Textures] = (GLEW_ARB_texture_non_power_of_two == GL_TRUE);
    mCaps.mFeatures[eGraphicsFeature_ABGR] = (GLEW_EXT_abgr == GL_TRUE);

    ::glGetIntegerv(GL_MAX_TEXTURE_BUFFER_SIZE, &mCaps.mMaxTextureBufferSize);
    glCheckError();

    ::glGetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS, &mCaps.mMaxArrayTextureLayers);
    glCheckError();

    gConsole.LogMessage(eLogMessage_Info, "Graphics Device caps:");
    gConsole.LogMessage(eLogMessage_Info, " - max array texture layers: %d", mCaps.mMaxArrayTextureLayers);
    gConsole.LogMessage(eLogMessage_Info, " - max texture buffer size: %d bytes", mCaps.mMaxTextureBufferSize);
}

void GraphicsDevice::ActivateTextureUnit(eTextureUnit textureUnit)
{
    if (mGraphicsContext.mCurrentTextureUnit == textureUnit)
        return;

    mGraphicsContext.mCurrentTextureUnit = textureUnit;

    ::glActiveTexture(GL_TEXTURE0 + textureUnit);
    glCheckError();
}

