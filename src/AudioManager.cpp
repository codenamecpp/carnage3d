#include "stdafx.h"
#include "AudioManager.h"
#include "GameMapManager.h"
#include "AudioDevice.h"
#include "CarnageGame.h"
#include "cvars.h"

AudioManager gAudioManager;

//////////////////////////////////////////////////////////////////////////
// cvars

CvarEnum<eGameMusicMode> gCvarGameMusicMode("g_musicMode", eGameMusicMode_Radio, "Game music mode", CvarFlags_Archive);

CvarInt gCvarMusicVolume("g_musicVolume", 6, "Game music volume in range 0-7", CvarFlags_Archive | CvarFlags_RequiresAppRestart);
CvarInt gCvarSoundsVolume("g_soundsVolume", 4, "Audio effects volume in range 0-7", CvarFlags_Archive | CvarFlags_RequiresAppRestart);

//////////////////////////////////////////////////////////////////////////

bool AudioManager::Initialize()
{
    std::fill(std::begin(mMusicTrackPositions), std::end(mMusicTrackPositions), -1);
    ReadMusicConfig();

    UpdateVolume();
    if (!PrepareAudioResources())
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot allocate audio resources");
        return false;
    }
    
    return true;
}

void AudioManager::Deinit()
{
    StopCutsceneSpeech();
    StopMusic();
    StopAllSounds();

    ReleaseActiveEmitters();
    for (SfxEmitter*& emitter: mPositionalEmitters)
    {
        if (emitter)
        {
            DestroyEmitter(emitter);
            emitter = nullptr;
        }
    }

    ReleaseFrontendSound();
    ReleaseLevelSounds();

    ShutdownAudioResources();
    SafeDelete(mSpeechSample);
}

void AudioManager::UpdateFrame()
{
    if (mIsPaused)
        return;

    UpdateActiveEmitters();

    UpdateMusic();
}

bool AudioManager::PreloadFrontendSounds()
{
    ReleaseFrontendSound();

    AudioSampleArchive& frontendAudio = mAudioSampleArchives[eSfxSampleType_Frontend];

    gConsole.LogMessage(eLogMessage_Debug, "Loading frontend sounds...");
    if (!frontendAudio.LoadArchive("AUDIO/LEVEL000"))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot load frontend sounds");
        return false;
    }

    mSamplesByType[eSfxSampleType_Frontend].resize(frontendAudio.GetEntriesCount());

    return true;
}

void AudioManager::ReleaseFrontendSound()
{
    AudioSampleArchive& frontendAudio = mAudioSampleArchives[eSfxSampleType_Frontend];
    if (!frontendAudio.IsLoaded())
    {
        return;
    }

    // stop all frontend sources and detach buffers
    for (AudioSource* source: mSfxAudioSources)
    {
        if (AudioSampleBuffer* sampleBuffer = source->GetSampleBuffer())
        {
            if (CheckAudioBufferSampleType(sampleBuffer, eSfxSampleType_Frontend))
            {
                source->Stop();
                source->SetSampleBuffer(nullptr);
            }
        }
    }

    for (SfxSample* currSample: mSamplesByType[eSfxSampleType_Frontend])
    {
        SafeDelete(currSample);
    }
    mSamplesByType[eSfxSampleType_Frontend].clear();

    frontendAudio.FreeArchive();
}

bool AudioManager::PreloadLevelSounds()
{
    ReleaseLevelSounds();

    AudioSampleArchive& voiceAudio = mAudioSampleArchives[eSfxSampleType_Voice];
    AudioSampleArchive& levelAudio = mAudioSampleArchives[eSfxSampleType_Level];

    gConsole.LogMessage(eLogMessage_Debug, "Loading level sounds...");
    if (!voiceAudio.LoadArchive("AUDIO/VOCALCOM"))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot load Voice sounds");
    }

    std::string audioBankFileName = cxx::va("AUDIO/LEVEL%03d", gGameMap.mAudioFileNumber); 
    if (!levelAudio.LoadArchive(audioBankFileName))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot load Level sounds");
    }

    mSamplesByType[eSfxSampleType_Level].resize(levelAudio.GetEntriesCount());
    mSamplesByType[eSfxSampleType_Voice].resize(voiceAudio.GetEntriesCount());

    return true;
}

void AudioManager::ReleaseLevelSounds()
{
    AudioSampleArchive& voiceAudio = mAudioSampleArchives[eSfxSampleType_Voice];
    AudioSampleArchive& levelAudio = mAudioSampleArchives[eSfxSampleType_Level];
    if (!voiceAudio.IsLoaded() && !levelAudio.IsLoaded())
    {
        return;
    }

    // stop all level/voice sources and detach buffers
    for (AudioSource* source: mSfxAudioSources)
    {
        if (AudioSampleBuffer* sampleBuffer = source->GetSampleBuffer())
        {
            if (CheckAudioBufferSampleType(sampleBuffer, eSfxSampleType_Level) ||
                CheckAudioBufferSampleType(sampleBuffer, eSfxSampleType_Voice))
            {
                source->Stop();
                source->SetSampleBuffer(nullptr);
            }
        }
    }

    for (SfxSample* currSample: mSamplesByType[eSfxSampleType_Level])
    {
        SafeDelete(currSample);
    }
    for (SfxSample* currSample: mSamplesByType[eSfxSampleType_Voice])
    {
        SafeDelete(currSample);
    }
    mSamplesByType[eSfxSampleType_Level].clear();
    mSamplesByType[eSfxSampleType_Voice].clear();

    levelAudio.FreeArchive();
    voiceAudio.FreeArchive();
}

void AudioManager::ShutdownAudioResources()
{
    for (AudioSource* currSource: mSfxAudioSources)
    {
        gAudioDevice.DestroyAudioSource(currSource);
    }
    mSfxAudioSources.clear();
    mAcquiredSfxAudioSources.clear();

    if (mMusicAudioSource)
    {
        gAudioDevice.DestroyAudioSource(mMusicAudioSource);
        mMusicAudioSource = nullptr;
    }

    for (AudioSampleBuffer* currBuffer: mMusicSampleBuffers)
    {
        gAudioDevice.DestroySampleBuffer(currBuffer);
    }
    debug_assert(MaxMusicSampleBuffers == mMusicSampleBuffers.size()); // check for leaks
    mMusicSampleBuffers.clear();
}

AudioSource* AudioManager::AcquireAudioSource()
{
    for (AudioSource* currSource: mSfxAudioSources)
    {
        if (currSource == nullptr || currSource->IsPlaying() || currSource->IsPaused())
            continue;

        if (cxx::contains(mAcquiredSfxAudioSources, currSource))
            continue;

        currSource->SetIgnoreDistance(false);
        mAcquiredSfxAudioSources.push_back(currSource);
        return currSource;
    }

    return nullptr;
}

void AudioManager::ReleaseAudioSource(AudioSource* audioSource)
{
    cxx::erase_elements(mAcquiredSfxAudioSources, audioSource);
}

bool AudioManager::PrepareAudioResources()
{
    for (int icurr = 0; icurr < MaxSfxAudioSources; ++icurr)
    {
        AudioSource* audioSource = gAudioDevice.CreateAudioSource();
        if (audioSource == nullptr)
            break;

        audioSource->SetMaxHearingDistance(Convert::MapUnitsToMeters(SfxMaxHearingDistance));
        mSfxAudioSources.push_back(audioSource);
    }

    // allocate additional music source
    mMusicAudioSource = gAudioDevice.CreateAudioSource();
    debug_assert(mMusicAudioSource);

    if (mMusicAudioSource)
    {
        mMusicAudioSource->SetGain(mMusicGain);
    }

    // allocate music sample buffers
    for (int icurr = 0; icurr < MaxMusicSampleBuffers; ++icurr)
    {
        AudioSampleBuffer* sampleBuffer = gAudioDevice.CreateSampleBuffer();
        if (sampleBuffer == nullptr)
            break;

        mMusicSampleBuffers.push_back(sampleBuffer);
    }

    return true;
}

void AudioManager::StopAllSounds()
{
    for (AudioSource* currSource: mSfxAudioSources)
    {
        if (currSource->IsPlaying() || currSource->IsPaused())
        {
            currSource->Stop();
        }
    }
}

void AudioManager::PauseAllSounds()
{
    mIsPaused = true;
    if (mMusicAudioSource && mMusicAudioSource->IsPlaying())
    {
        mMusicAudioSource->Pause();
    }
    for (AudioSource* currSource: mSfxAudioSources)
    {
        if (currSource->IsPlaying())
        {
            currSource->Pause();
        }
    }
}

void AudioManager::ResumeAllSounds()
{
    mIsPaused = false;
    if (mMusicAudioSource && mMusicAudioSource->IsPaused())
    {
        mMusicAudioSource->Resume();
    }
    for (AudioSource* currSource: mSfxAudioSources)
    {
        if (currSource->IsPaused())
        {
            currSource->Resume();
        }
    }
}

SfxSample* AudioManager::GetSound(eSfxSampleType sfxType, SfxSampleIndex sfxIndex)
{
    cxx_assert(sfxType < eSfxSampleType_COUNT);

    if (!gAudioDevice.IsInitialized())
        return nullptr;

    AudioSampleArchive& sampleArchive = mAudioSampleArchives[sfxType];
    if ((int) sfxIndex >= sampleArchive.GetEntriesCount())
    {
        debug_assert(false);
        return nullptr;
    }

    std::vector<SfxSample*>& samples = mSamplesByType[sfxType];

    if (samples[sfxIndex] == nullptr)
    {
        AudioSampleArchive::SampleEntry archiveEntry;
        if (!sampleArchive.GetEntryData(sfxIndex, archiveEntry))
        {
            debug_assert(false);
            return nullptr;
        }
        // upload audio data
        AudioSampleBuffer* audioBuffer = gAudioDevice.CreateSampleBuffer(
            archiveEntry.mSampleRate,
            archiveEntry.mBitsPerSample,
            archiveEntry.mChannelsCount,
            archiveEntry.mDataLength,
            archiveEntry.mData);
        debug_assert(audioBuffer && !audioBuffer->IsBufferError());

        // free source data
        sampleArchive.FreeEntryData(sfxIndex);

        if (audioBuffer)
        {
            samples[sfxIndex] = new SfxSample(sfxType, sfxIndex, audioBuffer);
        }
    }
    return samples[sfxIndex];
}

SfxSample* AudioManager::CreateSpeechSound(int textLength)
{
    const int SpeechSampleRate = 16000;
    const int SpeechRandomSounds = 15;

    // speech is many level sounds in one block, played too fast
    const int firstSound = SfxLevel_SpeechStart + gCarnageGame.mGameRand.generate_int() % SpeechRandomSounds;
    const int endSound = SfxLevel_SpeechEnd + gCarnageGame.mGameRand.generate_int() % SpeechRandomSounds;
    std::vector<unsigned char> speechData;
    if (!mAudioSampleArchives[eSfxSampleType_Level].ReadEntriesData(firstSound, endSound, speechData))
        return nullptr;

    size_t speechLength = speechData.size();
    if (textLength < 40)
    {
        speechLength /= 3;
    }
    else if (textLength < 90)
    {
        speechLength = speechLength / 3 * 2;
    }
    speechData.resize(speechLength);
    return SetupSpeechSample(SpeechSampleRate, speechData);
}

SfxSample* AudioManager::CreateRadioSpeechSound(const std::vector<SfxSampleIndex>& levelSounds)
{
    const int RadioSpeechSampleRate = 6000;

    std::vector<unsigned char> speechData;
    for (SfxSampleIndex levelSound: levelSounds)
    {
        std::vector<unsigned char> soundData;
        if (!mAudioSampleArchives[eSfxSampleType_Level].ReadEntriesData(levelSound, levelSound + 1, soundData))
            return nullptr;

        speechData.insert(speechData.end(), soundData.begin(), soundData.end());
    }
    return SetupSpeechSample(RadioSpeechSampleRate, speechData);
}

SfxSample* AudioManager::SetupSpeechSample(int sampleRate, const std::vector<unsigned char>& speechData)
{
    if (mSpeechSample == nullptr)
    {
        AudioSampleBuffer* speechBuffer = gAudioDevice.CreateSampleBuffer();
        if (speechBuffer == nullptr)
            return nullptr;

        mSpeechSample = new SfxSample(eSfxSampleType_Level, SfxLevel_SpeechStart, speechBuffer);
    }

    // data of buffer in use cannot change
    AudioSampleBuffer* speechBuffer = mSpeechSample->GetSampleBufer();
    for (AudioSource* source: mSfxAudioSources)
    {
        if (source->GetSampleBuffer() == speechBuffer)
        {
            source->SetSampleBuffer(nullptr);
        }
    }
    if (!speechBuffer->SetupBufferData(sampleRate, 8, 1, (int) speechData.size(), speechData.data()))
        return nullptr; // macOS can lock the buffer for a short time after speech stops

    return mSpeechSample;
}

SfxEmitter* AudioManager::CreateEmitter(GameObject* gameObject, const glm::vec3& emitterPosition, SfxEmitterFlags emitterFlags)
{
    SfxEmitter* emitter = mEmittersPool.create(gameObject, emitterFlags);
    debug_assert(emitter);
    emitter->UpdateEmitterParams(emitterPosition);
    return emitter;
}

void AudioManager::DestroyEmitter(SfxEmitter* sfxEmitter)
{
    if (sfxEmitter == nullptr)
    {
        debug_assert(false);
        return;
    }

    mEmittersPool.destroy(sfxEmitter);
    cxx::erase_elements(mActiveEmitters, sfxEmitter);
}

void AudioManager::ReleaseActiveEmitters()
{
    if (mActiveEmitters.empty())
        return;

    std::vector<SfxEmitter*> activeEmitters;
    std::vector<SfxEmitter*> deleteEmitters;
    activeEmitters.swap(mActiveEmitters);

    for (SfxEmitter* currEmitter: activeEmitters)
    {
        currEmitter->StopAllSounds();
        if (currEmitter->IsAutoreleaseEmitter())
        {
            deleteEmitters.push_back(currEmitter);
        }
    }
    // destroy autorelease emitters
    for (SfxEmitter* currEmitter: deleteEmitters)
    {
        mEmittersPool.destroy(currEmitter);
    }
}

void AudioManager::UpdateActiveEmitters()
{
    cxx::erase_elements_if(mActiveEmitters, [this](SfxEmitter* currEmitter)
    {
        if (currEmitter->mGameObject) // sync audio params
        {
            glm::vec3 gameObjectPosition = currEmitter->mGameObject->mTransform.mPosition;
            currEmitter->UpdateEmitterParams(gameObjectPosition);
        }

        currEmitter->UpdateSounds();
        if (currEmitter->IsActiveEmitter())
            return false;

        if (currEmitter->IsAutoreleaseEmitter())
        {
            mEmittersPool.destroy(currEmitter);
        }
        return true;
    });
}

bool AudioManager::StartSound(eSfxSampleType sfxType, SfxSampleIndex sfxIndex, SfxFlags sfxFlags, const glm::vec3& emitterPosition)
{
    SfxSample* audioSample = GetSound(sfxType, sfxIndex);
    if (audioSample == nullptr)
        return false;

    SfxEmitter* autoreleaseEmitter = CreateEmitter(nullptr, emitterPosition, SfxEmitterFlags_Autorelease);
    debug_assert(autoreleaseEmitter);
    if (autoreleaseEmitter)
    {
        if (autoreleaseEmitter->StartSound(0, audioSample, sfxFlags))
            return true;

        DestroyEmitter(autoreleaseEmitter);
    }
    return false;
}

bool AudioManager::StartPositionalSound(eSfxSampleType sfxType, SfxSampleIndex sfxIndex, SfxFlags sfxFlags, const glm::vec3& emitterPosition)
{
    SfxSample* audioSample = GetSound(sfxType, sfxIndex);
    if (audioSample == nullptr)
        return false;

    glm::vec3 listenerPosition = gAudioDevice.GetNearestListenerPosition(emitterPosition);
    float distance = std::fabs(emitterPosition.x - listenerPosition.x) + std::fabs(emitterPosition.z - listenerPosition.z);
    if (distance >= Convert::MapUnitsToMeters(SfxMaxHearingDistance))
        return false;

    // free channel, or farthest channel when new sound is not farther
    int ichannel = 0;
    bool isFree = false;
    for (int icurr = 0; icurr < MaxPositionalSounds; ++icurr)
    {
        SfxEmitter* currEmitter = mPositionalEmitters[icurr];
        if ((currEmitter == nullptr) || !currEmitter->IsPlaying(0))
        {
            ichannel = icurr;
            isFree = true;
            break;
        }
        if (mPositionalDistances[icurr] > mPositionalDistances[ichannel])
        {
            ichannel = icurr;
        }
    }

    if (!isFree && (distance > mPositionalDistances[ichannel]))
        return false;

    SfxEmitter*& emitter = mPositionalEmitters[ichannel];
    if (emitter == nullptr)
    {
        emitter = CreateEmitter(nullptr, emitterPosition);
    }
    else
    {
        emitter->UpdateEmitterParams(emitterPosition);
    }
    mPositionalDistances[ichannel] = distance;
    return emitter->StartSound(0, audioSample, sfxFlags);
}

float AudioManager::NextRandomPitch(int sampleRate)
{
    const int RandomPitchDivisor = 8; // sample rate changes up to one eighth

    int maxOffset = sampleRate / RandomPitchDivisor;
    if (maxOffset < 1)
        return 1.0f;

    int offset = gCarnageGame.mGameRand.generate_int() % maxOffset;
    if (!mRandomPitchUp)
    {
        offset = -offset;
    }
    mRandomPitchUp = !mRandomPitchUp;
    return (1.0f * (sampleRate + offset)) / sampleRate;
}

void AudioManager::RegisterActiveEmitter(SfxEmitter* emitter)
{
    if (emitter == nullptr)
    {
        debug_assert(false);
        return;
    }

    if (!cxx::contains(mActiveEmitters, emitter))
    {
        mActiveEmitters.push_back(emitter);
    }
}

void AudioManager::ReadMusicConfig()
{
    cxx::json_document configDocument;
    if (!gFiles.ReadConfig("entities/music.json", configDocument))
        return;

    cxx::json_node_object rootNode = configDocument.get_root_node();
    cxx::json_get_attribute(rootNode, "menu", mMusicFiles[eMusicTrack_Menu]);
    cxx::json_get_attribute(rootNode, "city", mMusicFiles[eMusicTrack_City]);

    cxx::json_node_object stationsNode = rootNode["stations"];
    for (int itrack = eMusicTrack_NCT; itrack <= eMusicTrack_Emergency; ++itrack)
    {
        cxx::json_get_attribute(stationsNode, cxx::enum_to_string((eMusicTrack) itrack), mMusicFiles[itrack]);
    }

    cxx::json_node_object presetsNode = rootNode["presets"];
    for (int ipreset = 0; ipreset < eRadioPreset_COUNT; ++ipreset)
    {
        cxx::json_node_array presetNode = presetsNode[cxx::enum_to_string((eRadioPreset) ipreset)];
        for (cxx::json_node_string nameNode = presetNode.first_child(); nameNode; nameNode = nameNode.next_sibling())
        {
            eMusicTrack track;
            if (cxx::parse_enum(nameNode.get_value().c_str(), track))
            {
                mRadioPresets[ipreset].push_back(track);
            }
            else
            {
                gConsole.LogMessage(eLogMessage_Warning, "Unknown radio station '%s'", nameNode.get_value().c_str());
            }
        }
    }
}

void AudioManager::SetRadioPreset(int preset)
{
    const bool hasStations = (preset >= 0) && (preset < eRadioPreset_COUNT) && !mRadioPresets[preset].empty();
    mRadioPreset = hasStations ? preset : -1;
}

bool AudioManager::NextRadioTrack()
{
    if (gCvarGameMusicMode.mValue == eGameMusicMode_Constant)
    {
        // step of 2 plays all tracks because their count is odd, menu track does not play
        mConstantTrack = mConstantTrack % (eMusicTrack_City - 1) + eMusicTrack_NCT;
        return false;
    }

    if ((gCvarGameMusicMode.mValue == eGameMusicMode_Disabled) || (mRadioPreset == -1) || (mRadioPresets[mRadioPreset].size() < 2))
        return false;

    mRadioPresetStations[mRadioPreset] = (mRadioPresetStations[mRadioPreset] + 1) % (int) mRadioPresets[mRadioPreset].size();
    return true;
}

bool AudioManager::IsRadioPlaying() const
{
    return (gCvarGameMusicMode.mValue == eGameMusicMode_Radio) && mMusicDataStream && (mMusicTrack != eMusicTrack_City) && (mRadioPreset != -1);
}

void AudioManager::SetMusicTrackVolume(float volume)
{
    if (mMusicAudioSource)
    {
        mMusicAudioSource->SetGain(mMusicGain * volume);
    }
}

bool AudioManager::StartCutsceneSpeech(const std::string& fileName)
{
    StopCutsceneSpeech();

    std::unique_ptr<AudioDataStream> dataStream (OpenAudioFileStream(fileName.c_str()));
    if (dataStream == nullptr)
        return false;

    const int bytesPerSample = dataStream->GetChannelsCount() * (dataStream->GetSampleBits() / 8);
    std::vector<unsigned char> samplesData (dataStream->GetSamplesCount() * bytesPerSample);
    const int samplesCount = dataStream->ReadPCMSamples(dataStream->GetSamplesCount(), samplesData.data());
    if (samplesCount < 1)
        return false;

    StopMusic();
    mMusicTrack = eMusicTrack_None; // music starts again after speech
    mCutsceneSpeechSource = gAudioDevice.CreateAudioSource();
    mCutsceneSpeechBuffer = gAudioDevice.CreateSampleBuffer(dataStream->GetSampleRate(), dataStream->GetSampleBits(),
        dataStream->GetChannelsCount(), samplesCount * bytesPerSample, samplesData.data());
    if (mCutsceneSpeechSource && mCutsceneSpeechSource->SetSampleBuffer(mCutsceneSpeechBuffer) &&
        mCutsceneSpeechSource->SetGain(mMusicGain) && mCutsceneSpeechSource->Start())
        return true;

    StopCutsceneSpeech();
    return false;
}

void AudioManager::StopCutsceneSpeech()
{
    gAudioDevice.DestroyAudioSource(mCutsceneSpeechSource);
    mCutsceneSpeechSource = nullptr;
    gAudioDevice.DestroySampleBuffer(mCutsceneSpeechBuffer);
    mCutsceneSpeechBuffer = nullptr;
}

bool AudioManager::IsCutsceneSpeechPlaying() const
{
    return mCutsceneSpeechSource && mCutsceneSpeechSource->IsPlaying();
}

float AudioManager::GetCutsceneSpeechTime() const
{
    return mCutsceneSpeechSource ? mCutsceneSpeechSource->GetPlayTime() : 0.0f;
}

void AudioManager::UpdateMusic()
{
    if (IsCutsceneSpeechPlaying())
        return;

    StopCutsceneSpeech();

    eMusicTrack track = eMusicTrack_None;
    if (gCvarGameMusicMode.mValue != eGameMusicMode_Disabled)
    {
        track = eMusicTrack_City;
        if (gCarnageGame.mHumanPlayers[0] == nullptr)
        {
            track = eMusicTrack_Menu;
        }
        else if (gCvarGameMusicMode.mValue == eGameMusicMode_Constant)
        {
            track = (eMusicTrack) mConstantTrack;
        }
        else if (mRadioPreset != -1)
        {
            track = mRadioPresets[mRadioPreset][mRadioPresetStations[mRadioPreset]];
        }
    }

    if (track != mMusicTrack)
    {
        StartMusic(track, (gCvarGameMusicMode.mValue == eGameMusicMode_Radio) && (mRadioPreset != -1));
        if (mMusicDataStream == nullptr)
        {
            // file is missing
            NextRadioTrack();
        }
    }

    if (mMusicDataStream == nullptr)
        return;

    // process buffers
    std::vector<AudioSampleBuffer*> sampleBuffers;
    if (!mMusicAudioSource->ProcessBuffersQueue(sampleBuffers))
    {
        StopMusic();
        return;
    }
    mMusicSampleBuffers.insert(mMusicSampleBuffers.end(), sampleBuffers.begin(), sampleBuffers.end());

    if (!QueueMusicSampleBuffers() && (mMusicSampleBuffers.size() == MaxMusicSampleBuffers))
    {
        // track is over
        if (gCvarGameMusicMode.mValue == eGameMusicMode_Constant)
        {
            NextRadioTrack();
        }
        StartMusic(mMusicTrack, false);
        return;
    }

    if (!mMusicAudioSource->IsPlaying() && !mMusicAudioSource->Start())
    {
        StopMusic();
    }
}

bool AudioManager::StartMusic(eMusicTrack track, bool resumeTrack)
{
    StopMusic();

    mMusicTrack = track; // missing file is not opened again
    SetMusicTrackVolume(1.0f);
    if ((mMusicAudioSource == nullptr) || (track == eMusicTrack_None))
        return false;

    if (mMusicDirectory.empty())
    {
        FindMusicFiles();
    }

    mMusicDataStream = OpenAudioFileStream(cxx::va("%s/%s", mMusicDirectory.c_str(), mMusicFiles[track].c_str()));
    if (mMusicDataStream && (mMusicDataStream->GetSampleBits() > 16))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Music file '%s' must have 16 bits per sample", mMusicFiles[track].c_str());
        SafeDelete(mMusicDataStream);
    }
    if (mMusicDataStream == nullptr)
        return false;

    int& position = mMusicTrackPositions[track];
    if (!resumeTrack)
    {
        position = 0;
    }
    else if (position == -1)
    {
        position = gCarnageGame.mGameRand.generate_int(0, mMusicDataStream->GetSamplesCount() - 1);
    }

    if (!mMusicDataStream->SeekPCMFromBeg(position) || !QueueMusicSampleBuffers() || !mMusicAudioSource->Start())
    {
        StopMusic();
        return false;
    }
    return true;
}

// Returns name of the track file present in the directory, or empty if missing
static std::string FindMusicFileName(const std::string& directory, int trackNumber)
{
    static const char* candidateFormats[] =
    {
        "Track%d.wav", "Track%02d.wav", "Track%d.ogg", "Track%02d.ogg"
    };

    for (const char* candidateFormat: candidateFormats)
    {
        std::string fileName = cxx::va(candidateFormat, trackNumber);
        if (gFiles.IsFileExists(cxx::va("%s/%s", directory.c_str(), fileName.c_str())))
            return fileName;
    }
    return {};
}

void AudioManager::FindMusicFiles()
{
    static const char* musicDirectories[] =
    {
        "../Music", "MUSIC",
        "../Music/GTA", "MUSIC/GTA"
    };
    static const int MusicFilesCount = 10;
    static const int PoliceRadioLength = 61; // seconds

    // first track of CD is data, so numbers of files that are copied from CD are higher by one
    mMusicDirectory = musicDirectories[0];
    int firstFileNumber = 1;
    for (const char* currDirectory: musicDirectories)
    {
        if (!FindMusicFileName(currDirectory, MusicFilesCount + 1).empty())
        {
            mMusicDirectory = currDirectory;
            firstFileNumber = 2;
            break;
        }
        if (!FindMusicFileName(currDirectory, 1).empty())
        {
            mMusicDirectory = currDirectory;
            break;
        }
    }

    int fileNumbers[MusicFilesCount + 1];
    for (int inumber = 0; inumber <= MusicFilesCount; ++inumber)
    {
        fileNumbers[inumber] = inumber - 1 + firstFileNumber;
    }

    // last three files can have other order, then police radio is first of them
    std::string probeFileName = FindMusicFileName(mMusicDirectory, fileNumbers[8]);
    AudioDataStream* dataStream = OpenAudioFileStream(cxx::va("%s/%s", mMusicDirectory.c_str(), probeFileName.c_str()));
    if (dataStream && (dataStream->GetSamplesCount() / dataStream->GetSampleRate() == PoliceRadioLength))
    {
        std::rotate(fileNumbers + 8, fileNumbers + 10, fileNumbers + 11);
    }
    SafeDelete(dataStream);

    for (std::string& fileName: mMusicFiles)
    {
        for (int inumber = 1; inumber <= MusicFilesCount; ++inumber)
        {
            if (fileName == cxx::va("Track%d.wav", inumber))
            {
                fileName = FindMusicFileName(mMusicDirectory, fileNumbers[inumber]);
                break;
            }
        }
    }
}

void AudioManager::StopMusic()
{
    if (mMusicDataStream)
    {
        // samples in queue are not played yet
        int queuedBuffers = MaxMusicSampleBuffers - (int) mMusicSampleBuffers.size();
        int& position = mMusicTrackPositions[mMusicTrack];
        position = std::max(position - queuedBuffers * GetMusicSamplesPerBuffer(), 0);
    }

    if (mMusicAudioSource)
    {
        std::vector<AudioSampleBuffer*> sampleBuffers;
        mMusicAudioSource->Stop();
        mMusicAudioSource->ProcessBuffersQueue(sampleBuffers);
        if (!sampleBuffers.empty())
        {
            mMusicSampleBuffers.insert(mMusicSampleBuffers.end(), sampleBuffers.begin(), sampleBuffers.end());
        }
    }

    SafeDelete(mMusicDataStream);
}

int AudioManager::GetMusicSamplesPerBuffer() const
{
    int bytesPerSample = mMusicDataStream->GetChannelsCount() * (mMusicDataStream->GetSampleBits() / 8);
    return MusicSampleBufferSize / bytesPerSample;
}

bool AudioManager::QueueMusicSampleBuffers()
{
    debug_assert(mMusicDataStream);
    debug_assert(mMusicAudioSource);

    int samplesPerBuffer = GetMusicSamplesPerBuffer();
    int bytesPerSample = MusicSampleBufferSize / samplesPerBuffer;
    // fill sample buffers
    int totalSamplesProcessed = 0;
    for (;;)
    {
        if (mMusicSampleBuffers.empty())
            break;

        int numSamplesRead = mMusicDataStream->ReadPCMSamples(samplesPerBuffer, mMusicSampleData);
        if (numSamplesRead == 0)
            break;

        int dataLength = numSamplesRead * bytesPerSample;
        totalSamplesProcessed += numSamplesRead;
        mMusicTrackPositions[mMusicTrack] += numSamplesRead;

        AudioSampleBuffer* sampleBuffer = mMusicSampleBuffers.front();
        if (!sampleBuffer->SetupBufferData(mMusicDataStream->GetSampleRate(), 
            mMusicDataStream->GetSampleBits(), 
            mMusicDataStream->GetChannelsCount(), dataLength, mMusicSampleData))
        {
            debug_assert(false);
            break;
        }
        if (!mMusicAudioSource->QueueSampleBuffer(sampleBuffer))
        {
            debug_assert(false);
            break;
        }

        mMusicSampleBuffers.pop_front();
    }

    return totalSamplesProcessed > 0;
}

void AudioManager::UpdateVolume()
{
    int musicVolume = glm::clamp(gCvarMusicVolume.mValue, AudioMinVolume, AudioMaxVolume);
    if (gCvarMusicVolume.mValue != musicVolume)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Music volume is '%d', must be in range [%d-%d]", gCvarMusicVolume.mValue, AudioMinVolume, AudioMaxVolume);
        gCvarMusicVolume.mValue = musicVolume;
        gCvarMusicVolume.ClearModified();
    }
    
    int soundsVolume = glm::clamp(gCvarSoundsVolume.mValue, AudioMinVolume, AudioMaxVolume);
    if (gCvarSoundsVolume.mValue != soundsVolume)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Sounds volume is '%d', must be in range [%d-%d]", gCvarSoundsVolume.mValue, AudioMinVolume, AudioMaxVolume);
        gCvarSoundsVolume.mValue = soundsVolume;
        gCvarSoundsVolume.ClearModified();
    }

    mMusicGain = (1.0f * musicVolume) / (1.0f * AudioMaxVolume);
    mSoundsGain = (1.0f * soundsVolume) / (1.0f * AudioMaxVolume);
    if (mMusicAudioSource)
    {
        mMusicAudioSource->SetGain(mMusicGain);
    }
}

bool AudioManager::CheckAudioBufferSampleType(AudioSampleBuffer* audioBuffer, eSfxSampleType sampleType) const
{
    cxx_assert(sampleType < eSfxSampleType_COUNT);

    if (audioBuffer == nullptr)
        return false;

    for (SfxSample* currSample: mSamplesByType[sampleType])
    {
        if (currSample && (audioBuffer == currSample->GetSampleBufer()))
            return true;
    }
    return false;
}
