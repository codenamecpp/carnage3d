#include "stdafx.h"
#include "AudioManager.h"
#include "GameMapManager.h"
#include "AudioDevice.h"
#include "CarnageGame.h"
#include "cvars.h"

AudioManager gAudioManager;

// music tracks that do not belong to one radio station
static const int MusicTrack_Menu = 1;
static const int MusicTrack_City = 10;

// music tracks of each radio station
static const int RadioTracksPerStation = 3;
static const int RadioTracks[][RadioTracksPerStation] =
{
    {8, 5, 4},
    {6, 2, 3},
    {3, 5, 4},
    {2, 3, 6},
    {5, 8, 6},
    {4, 2, 8},
    {7, 7, 7}, // country
    {9, 9, 9}, // police
    {10, 10, 10}, // car has no radio
};

//////////////////////////////////////////////////////////////////////////
// cvars

CvarEnum<eGameMusicMode> gCvarGameMusicMode("g_musicMode", eGameMusicMode_Radio, "Game music mode", CvarFlags_Archive);

CvarInt gCvarMusicVolume("g_musicVolume", 3, "Game music volume in range 0-7", CvarFlags_Archive | CvarFlags_RequiresAppRestart);
CvarInt gCvarSoundsVolume("g_soundsVolume", 3, "Audio effects volume in range 0-7", CvarFlags_Archive | CvarFlags_RequiresAppRestart);

//////////////////////////////////////////////////////////////////////////

bool AudioManager::Initialize()
{
    static_assert(CountOf(RadioTracks) == RadioStationsCount, "Radio stations count mismatch");

    std::fill(std::begin(mMusicTrackPositions), std::end(mMusicTrackPositions), -1);

    InitSoundsAndMusicGainValue();
    if (!PrepareAudioResources())
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot allocate audio resources");
        return false;
    }
    
    return true;
}

void AudioManager::Deinit()
{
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

    if (mSpeechSample == nullptr)
    {
        AudioSampleBuffer* speechBuffer = gAudioDevice.CreateSampleBuffer();
        if (speechBuffer == nullptr)
            return nullptr;

        mSpeechSample = new SfxSample(eSfxSampleType_Level, firstSound, speechBuffer);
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
    speechBuffer->SetupBufferData(SpeechSampleRate, 8, 1, (int) speechLength, speechData.data());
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
    if (mActiveEmitters.empty())
        return;

    std::vector<SfxEmitter*> inactiveEmitters;
    for (SfxEmitter* currEmitter: mActiveEmitters)
    {
        if (currEmitter->mGameObject) // sync audio params
        {
            glm::vec3 gameObjectPosition = currEmitter->mGameObject->mTransform.mPosition;
            currEmitter->UpdateEmitterParams(gameObjectPosition);
        }

        currEmitter->UpdateSounds();
        if (!currEmitter->IsActiveEmitter())
        {
            inactiveEmitters.push_back(currEmitter);
        }
    }

    for (SfxEmitter* currEmitter: inactiveEmitters)
    {
        cxx::erase_elements(mActiveEmitters, currEmitter);
        if (currEmitter->IsAutoreleaseEmitter())
        {
            mEmittersPool.destroy(currEmitter);
        }
    }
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

int AudioManager::GetRadioStation() const
{
    const HumanPlayer* player = gCarnageGame.mHumanPlayers[0];
    if (player && player->mCharacter && player->mCharacter->IsCarPassenger())
    {
        const Vehicle* car = player->mCharacter->mCurrentCar;
        if (!car->IsRailCar() && (car->mCarInfo->mRadio < RadioStationsCount))
            return car->mCarInfo->mRadio;
    }
    return -1;
}

bool AudioManager::NextRadioTrack()
{
    if (gCvarGameMusicMode.mValue == eGameMusicMode_Constant)
    {
        // step of 2 plays all tracks because their count is odd, menu track does not play
        mConstantTrack = mConstantTrack % (MusicTracksCount - 1) + 2;
        return false;
    }

    int station = GetRadioStation();
    if ((gCvarGameMusicMode.mValue == eGameMusicMode_Disabled) || (station == -1) || (RadioTracks[station][0] == RadioTracks[station][1]))
        return false;

    mRadioStationTracks[station] = (mRadioStationTracks[station] + 1) % RadioTracksPerStation;
    return true;
}

bool AudioManager::IsRadioPlaying() const
{
    return (gCvarGameMusicMode.mValue == eGameMusicMode_Radio) && mMusicDataStream && (mMusicTrack != MusicTrack_City) && (GetRadioStation() != -1);
}

void AudioManager::SetMusicTrackVolume(float volume)
{
    if (mMusicAudioSource)
    {
        mMusicAudioSource->SetGain(mMusicGain * volume);
    }
}

void AudioManager::UpdateMusic()
{
    int track = 0;
    int station = GetRadioStation();
    if (gCvarGameMusicMode.mValue != eGameMusicMode_Disabled)
    {
        track = MusicTrack_City;
        if (gCarnageGame.mHumanPlayers[0] == nullptr)
        {
            track = MusicTrack_Menu;
        }
        else if (gCvarGameMusicMode.mValue == eGameMusicMode_Constant)
        {
            track = mConstantTrack;
        }
        else if (station != -1)
        {
            track = RadioTracks[station][mRadioStationTracks[station]];
        }
    }

    if (track != mMusicTrack)
    {
        StartMusic(track, (gCvarGameMusicMode.mValue == eGameMusicMode_Radio) && (station != -1));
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

bool AudioManager::StartMusic(int track, bool resumeTrack)
{
    StopMusic();

    mMusicTrack = track; // missing file is not opened again
    SetMusicTrackVolume(1.0f);
    if ((mMusicAudioSource == nullptr) || (track == 0))
        return false;

    if (mMusicFiles[track].empty())
    {
        FindMusicFiles();
    }

    mMusicDataStream = OpenAudioFileStream(mMusicFiles[track].c_str());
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

void AudioManager::FindMusicFiles()
{
    static const char* musicDirectories[] = {"../Music", "MUSIC"};
    static const int PoliceRadioLength = 61; // seconds

    // first track of CD is data, so numbers of files that are copied from CD are higher by one
    const char* musicDirectory = musicDirectories[0];
    int firstFileNumber = 1;
    for (const char* currDirectory: musicDirectories)
    {
        if (gFiles.IsFileExists(cxx::va("%s/Track%d.wav", currDirectory, MusicTracksCount + 1)))
        {
            musicDirectory = currDirectory;
            firstFileNumber = 2;
            break;
        }
    }

    for (int itrack = 1; itrack <= MusicTracksCount; ++itrack)
    {
        mMusicFiles[itrack] = cxx::va("%s/Track%d", musicDirectory, itrack - 1 + firstFileNumber);
    }

    // last three files can have other order, then police radio is first of them
    AudioDataStream* dataStream = OpenAudioFileStream(mMusicFiles[8].c_str());
    if (dataStream && (dataStream->GetSamplesCount() / dataStream->GetSampleRate() == PoliceRadioLength))
    {
        std::rotate(mMusicFiles + 8, mMusicFiles + 10, mMusicFiles + 11);
    }
    SafeDelete(dataStream);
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

void AudioManager::InitSoundsAndMusicGainValue()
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
