#pragma once

class TimeManager: public cxx::noncopyable
{
public:
    // readonly
    float mSystemFrameDelta = 0.0f;

    float mGameTime = 0.0f;
    float mGameFrameDelta = 0.0f;
    float mGameTimeScale = 1.0f;

    float mMinFramerate = 24.0f; // gta1 game speed
    float mMaxFramerate = 120.0f;

public:
    // Setup manager internal resources
    bool Initialize();
    void Deinit();

    void UpdateFrame();

    // Set fps limitations
    void SetMinFramerate(float framesPerSecond);
    void SetMaxFramerate(float framesPerSecond);

    // Scale game time, timeScale to 1.0 means no scale applied
    void SetGameTimeScale(float timeScale);

private:
    double mMaxFrameDelta = 0.0f;
    double mMinFrameDelta = 0.0f;
    double mLastFrameTimestamp = 0.0f;
};

extern TimeManager gTimeManager;