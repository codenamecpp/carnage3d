#pragma once

// forwards
class AudioListener;

// Audio source status
enum eAudioSourceStatus
{
    eAudioSourceStatus_Stopped,
    eAudioSourceStatus_Playing,
    eAudioSourceStatus_Paused,
};

// Contains sample data buffer and media properties
class AudioSampleBuffer final: public cxx::noncopyable
{
    friend class AudioSource;
    friend class AudioDevice;

public:
    AudioSampleBuffer();
    ~AudioSampleBuffer();

    // Setup audio format and sample data
    bool SetupBufferData(int sampleRate, int bitsPerSample, int channelsCount, int dataLength, const void* bufferData);
    bool IsBufferError() const;

    int GetSampleRate() const;

private:
    unsigned int mBufferID = 0; // openal buffer handle
    int mSampleRate = 0;
    int mBitsPerSample = 0;
    int mChannelsCount = 0;
    int mDataLength = 0;
};

// Represents audio channel instance which can play sounds
class AudioSource final: public cxx::noncopyable
{
    friend class AudioDevice;

public:
    AudioSource();
    ~AudioSource();

    // Attach sample buffer, will stop playing current sound, set source to static type
    // @param audioBuffer: New audio buffer or nullptr 
    bool SetSampleBuffer(AudioSampleBuffer* audioBuffer);
    AudioSampleBuffer* GetSampleBuffer() const;

    // Queue sample buffer, set source to streaming type
    bool QueueSampleBuffer(AudioSampleBuffer* audioBuffer);
    // Unqueue sample buffers which was already processed, works for streaming type only
    // @param audioBuffers: Output processed sample buffers
    bool ProcessBuffersQueue(std::vector<AudioSampleBuffer*>& audioBuffers);

    // Control audio state
    bool Start(bool enableLoop = false);
    bool Stop();
    bool Pause();
    bool Resume();
    // Set audio params
    bool SetGain(float value);
    bool SetPitch(float value);
    bool SetPosition3D(float positionx, float positiony, float positionz);
    // Gain fades out linearly from full at listener position to silent at max distance, 0 disables fade
    void SetMaxHearingDistance(float maxDistance);
    // Covered source is half as loud, it works only with distance fade
    void SetCovered(bool isCovered);
    // Source keeps full gain at any distance, but it still pans and gets covered
    void SetIgnoreDistance(bool ignoreDistance);
    // Get play position in seconds
    float GetPlayTime() const;
    // Get source current status
    eAudioSourceStatus GetSourceStatus() const;
    // Status shortcuts
    bool IsPlaying() const
    {
        return GetSourceStatus() == eAudioSourceStatus_Playing;
    }
    bool IsStopped() const
    {
        return GetSourceStatus() == eAudioSourceStatus_Stopped;
    }
    bool IsPaused() const
    {
        return GetSourceStatus() == eAudioSourceStatus_Paused;
    }

private:
    unsigned int mSourceID = 0; // openal source handle

    glm::vec3 mSourceLocation { 0.0f, 0.0f, 0.0f };

    float mGain = 1.0f;
    float mDistanceGain = 1.0f;
    float mMaxHearingDistance = 0.0f;
    bool mCovered = false;
    bool mIgnoreDistance = false;
};