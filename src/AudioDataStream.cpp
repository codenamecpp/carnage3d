#include "stdafx.h"
#include "AudioDataStream.h"
#include "wave_utils.h"
#include "FileSystem.h"

#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"

//////////////////////////////////////////////////////////////////////////

const char* AudioFileExtWAVE = ".wav";
const char* AudioFileExtOGG = ".ogg";

//////////////////////////////////////////////////////////////////////////

// wave file stream implementation

class WaveFileStream: public AudioDataStream
{
public:
    WaveFileStream()
        : mWaveReader(mFileStream)
    {
    }
    bool OpenFileStream(const std::string& fileName)
    {
        if (!gFiles.OpenBinaryFile(fileName, mFileStream))
            return false;

        return mWaveReader.parse_audio();
    }

    int GetChannelsCount() const override { return mWaveReader.mChannelsCount; }
    int GetSampleRate() const override { return mWaveReader.mSampleRate; }
    int GetSampleBits() const override { return mWaveReader.mSampleBits; }
    int GetSamplesCount() const override { return mWaveReader.mSamplesCount; }

    int ReadPCMSamples(int samples, void* buffer) override
    {
        return mWaveReader.read_pcm_samples(samples, buffer);
    }
    bool SeekPCMFromBeg(int samples) override
    {
        return mWaveReader.seek_pcm_beg(samples);
    }
    bool SeekPCMFromEnd(int samples) override
    {
        return mWaveReader.seek_pcm_end(samples);
    }
    bool SeekPCMFromCur(int samples) override
    {
        return mWaveReader.seek_pcm_cur(samples);
    }
    bool EndOfStream() const override
    {
        return mWaveReader.end_of_stream();
    }

private:
    std::ifstream mFileStream;
    cxx::wave_reader mWaveReader;
};

//////////////////////////////////////////////////////////////////////////

// ogg vorbis file stream implementation, stb_vorbis decodes from a memory buffer

class OggFileStream final: public AudioDataStream
{
public:
    OggFileStream() = default;
    ~OggFileStream() override
    {
        Close();
    }

    bool OpenFileStream(const std::string& fileName)
    {
        Close();

        if (!gFiles.ReadBinaryFile(fileName, mFileData) || mFileData.empty())
            return false;

        int errorCode = 0;
        mDecoder = ::stb_vorbis_open_memory(mFileData.data(), (int) mFileData.size(), &errorCode, nullptr);
        if (mDecoder == nullptr)
        {
            Close();
            return false;
        }

        stb_vorbis_info info = ::stb_vorbis_get_info(mDecoder);
        mChannelsCount = info.channels;
        mSampleRate = info.sample_rate;
        mSamplesCount = (int) ::stb_vorbis_stream_length_in_samples(mDecoder);
        mSamplePosition = 0;

        if ((mChannelsCount <= 0) || (mSampleRate <= 0) || (mSamplesCount <= 0))
        {
            Close();
            return false;
        }
        return true;
    }

    int GetChannelsCount() const override { return mChannelsCount; }
    int GetSampleRate() const override { return mSampleRate; }
    int GetSampleBits() const override { return 16; }
    int GetSamplesCount() const override { return mSamplesCount; }

    int ReadPCMSamples(int samples, void* buffer) override
    {
        if ((mDecoder == nullptr) || (samples <= 0))
            return 0;

        samples = std::min(samples, mSamplesCount - mSamplePosition);
        if (samples <= 0)
            return 0;

        int samplesRead = ::stb_vorbis_get_samples_short_interleaved(mDecoder, mChannelsCount, (short*) buffer, samples * mChannelsCount);
        mSamplePosition += samplesRead;
        return samplesRead;
    }

    bool SeekPCMFromBeg(int samples) override
    {
        return SeekToSample(samples);
    }
    bool SeekPCMFromEnd(int samples) override
    {
        return SeekToSample(mSamplesCount - samples);
    }
    bool SeekPCMFromCur(int samples) override
    {
        return SeekToSample(mSamplePosition + samples);
    }
    bool EndOfStream() const override
    {
        return mSamplePosition >= mSamplesCount;
    }

private:
    bool SeekToSample(int samplePosition)
    {
        if (mDecoder == nullptr)
            return false;

        samplePosition = std::clamp(samplePosition, 0, mSamplesCount);
        if (samplePosition >= mSamplesCount)
        {
            mSamplePosition = mSamplesCount;
            return true;
        }

        if (!::stb_vorbis_seek(mDecoder, (unsigned int) samplePosition))
            return false;

        mSamplePosition = samplePosition;
        return true;
    }

    void Close()
    {
        if (mDecoder != nullptr)
        {
            ::stb_vorbis_close(mDecoder);
            mDecoder = nullptr;
        }
        mFileData.clear();
        mChannelsCount = 0;
        mSampleRate = 0;
        mSamplesCount = 0;
        mSamplePosition = 0;
    }

private:
    std::vector<unsigned char> mFileData;
    stb_vorbis* mDecoder = nullptr;
    int mChannelsCount = 0;
    int mSampleRate = 0;
    int mSamplesCount = 0; // in sample frames
    int mSamplePosition = 0;
};

//////////////////////////////////////////////////////////////////////////

extern AudioDataStream* OpenAudioFileStream(const char* fileName)
{
    std::string fileNameWithExt;
    std::string fileExt = cxx::get_file_extension(fileName);
    // detect file extension
    if (fileExt.empty())
    {
        static const char* knownAudioExtensions[] =
        {
            AudioFileExtWAVE,
            AudioFileExtOGG
        };

        for (const char* currExt: knownAudioExtensions)
        {
            std::string currFileName = cxx::va("%s%s", fileName, currExt);
            if (gFiles.IsFileExists(currFileName))
            {
                fileExt = currExt;
                fileNameWithExt = currFileName;
                break;
            }
        }

        if (fileExt.empty())
            return nullptr;
    }
    else
    {
        fileNameWithExt = fileName;

        std::transform(fileExt.begin(), fileExt.end(), fileExt.begin(), ::tolower);
    }

    AudioDataStream* audioDataStream = nullptr;

    if (fileExt == AudioFileExtWAVE)
    {
        WaveFileStream* waveFileStream = new WaveFileStream;
        if (!waveFileStream->OpenFileStream(fileNameWithExt))
        {
            SafeDelete(waveFileStream);
        }
        audioDataStream = waveFileStream;
    }
    else if (fileExt == AudioFileExtOGG)
    {
        OggFileStream* oggFileStream = new OggFileStream;
        if (!oggFileStream->OpenFileStream(fileNameWithExt))
        {
            SafeDelete(oggFileStream);
        }
        audioDataStream = oggFileStream;
    }
    return audioDataStream;
}

