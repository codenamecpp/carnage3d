#pragma once

#include "AudioSampleArchive.h"
#include "SfxDefs.h"
#include "SfxEmitter.h"
#include "AudioDataStream.h"

// This class manages in game music and sounds
class AudioManager final: public cxx::noncopyable
{
    friend class SfxEmitter;

public:
    bool Initialize();
    void Deinit();

    void UpdateFrame();

    bool PreloadFrontendSounds();
    void ReleaseFrontendSound();

    // Preload sound archives for current level
    bool PreloadLevelSounds();
    void ReleaseLevelSounds();

    // Set radio preset of player car, -1 if there is no radio
    void SetRadioPreset(int preset);
    // Change to next station of current radio preset
    // @returns false if there is no other station
    bool NextRadioTrack();
    // Check whether radio station plays now, city noise is not radio station
    bool IsRadioPlaying() const;
    // Set volume of current music track, 1 is volume from settings
    void SetMusicTrackVolume(float volume);

    // Simple play one shot sound within world
    // @param sfxType, sfxIndex: Sound identifier
    // @param emitterPosition: Sound position
    bool StartSound(eSfxSampleType sfxType, SfxSampleIndex sfxIndex, SfxFlags sfxFlags, const glm::vec3& emitterPosition);

    // Play one shot sound within world on shared channels, nearer sound takes channel of farthest sound
    // @param sfxType, sfxIndex: Sound identifier
    // @param emitterPosition: Sound position
    bool StartPositionalSound(eSfxSampleType sfxType, SfxSampleIndex sfxIndex, SfxFlags sfxFlags, const glm::vec3& emitterPosition);

    // Get game sound by its identifier, will load audio data if it is not loaded yet
    // @param sfxType: Sound type
    // @param sfxIndex: Sound index
    SfxSample* GetSound(eSfxSampleType sfxType, SfxSampleIndex sfxIndex);

    // Make new random speech, it stops the current one
    // @param textLength: Short text gives short speech
    SfxSample* CreateSpeechSound(int textLength);
    // Join level sounds into one radio speech, it stops the current speech
    SfxSample* CreateRadioSpeechSound(const std::vector<SfxSampleIndex>& levelSounds);

    // Play speech of cutscene, music stops until it ends
    bool StartCutsceneSpeech(const std::string& fileName);
    void StopCutsceneSpeech();
    bool IsCutsceneSpeechPlaying() const;
    float GetCutsceneSpeechTime() const; // seconds

    // Allocate new sound emitter instance
    // @param gameObject: Game object which emitting sounds, optional
    SfxEmitter* CreateEmitter(GameObject* gameObject, const glm::vec3& emitterPosition, SfxEmitterFlags emitterFlags = SfxEmitterFlags_None);

    // Free emitter instance and stop all its active sounds
    void DestroyEmitter(SfxEmitter* sfxEmitter);

    // Apply volume of sounds and music from settings
    void UpdateVolume();

    void StopAllSounds();
    // Pause sounds and music, sounds that start later still play
    void PauseAllSounds();
    void ResumeAllSounds();

private:
    // Get free hardware source, it stays in use until released
    AudioSource* AcquireAudioSource();
    void ReleaseAudioSource(AudioSource* audioSource);

    SfxSample* SetupSpeechSample(int sampleRate, const std::vector<unsigned char>& speechData);
    bool CheckAudioBufferSampleType(AudioSampleBuffer* audioBuffer, eSfxSampleType sampleType) const;

    bool PrepareAudioResources();
    void ShutdownAudioResources();

    void UpdateActiveEmitters();
    void ReleaseActiveEmitters();
    void RegisterActiveEmitter(SfxEmitter* emitter);

    // Generate random pitch value, it goes up and down in turn
    // @param sampleRate: Sample rate of sound
    float NextRandomPitch(int sampleRate);

    // music
    // @param resumeTrack: Track goes on from place where it was stopped
    bool StartMusic(eMusicTrack track, bool resumeTrack);
    void StopMusic();
    void ReadMusicConfig();
    // Find music files, some copies of the game have other file numbers
    void FindMusicFiles();
    int GetMusicSamplesPerBuffer() const;
    void UpdateMusic();
    bool QueueMusicSampleBuffers();

private:
    // constants
    static const int MusicSampleBufferSize = 32768;
    static const int MaxSfxAudioSources = 32;
    static constexpr float SfxMaxHearingDistance = 16.0f; // sounds fade out linearly up to this distance, map units
    static const int MaxMusicSampleBuffers = 4;
    static const int MaxPositionalSounds = 3;

    // audio resources
    std::vector<AudioSource*> mSfxAudioSources; // available hardware audio sources
    std::vector<AudioSource*> mAcquiredSfxAudioSources; // sources in use by emitter channels
    std::vector<SfxSample*> mSamplesByType[eSfxSampleType_COUNT];
    SfxSample* mSpeechSample = nullptr;
    std::vector<SfxEmitter*> mActiveEmitters;
    AudioSource* mMusicAudioSource = nullptr;
    std::deque<AudioSampleBuffer*> mMusicSampleBuffers;
    AudioSource* mCutsceneSpeechSource = nullptr;
    AudioSampleBuffer* mCutsceneSpeechBuffer = nullptr;

    AudioSampleArchive mAudioSampleArchives[eSfxSampleType_COUNT];
    bool mIsPaused = false;
    bool mRandomPitchUp = true; // next random pitch goes up

    // music data
    eMusicTrack mMusicTrack = eMusicTrack_None;
    std::string mMusicDirectory;
    std::string mMusicFiles[eMusicTrack_COUNT]; // file name of each music track
    int mConstantTrack = eMusicTrack_NCT; // track that plays in constant music mode
    int mMusicTrackPositions[eMusicTrack_COUNT]; // next sample of each track, -1 if track was not started
    std::vector<eMusicTrack> mRadioPresets[eRadioPreset_COUNT];
    int mRadioPreset = -1; // preset of player car, -1 if there is no radio
    int mRadioPresetStations[eRadioPreset_COUNT] = {}; // selected station of each preset
    AudioDataStream* mMusicDataStream = nullptr; // active music stream

    unsigned char mMusicSampleData[MusicSampleBufferSize];

    float mMusicGain = 1.0f;
    float mSoundsGain = 1.0f;

    SfxEmitter* mPositionalEmitters[MaxPositionalSounds] = {};
    float mPositionalDistances[MaxPositionalSounds] = {}; // x + z distance to listener when sound starts, meters

    // object pools
    cxx::object_pool<SfxEmitter> mEmittersPool;
};

extern AudioManager gAudioManager;