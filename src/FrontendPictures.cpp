#include "stdafx.h"
#include "FrontendPictures.h"

//////////////////////////////////////////////////////////////////////////

FrontendPictures gFrontendPictures;

//////////////////////////////////////////////////////////////////////////

bool FrontendPictures::Initialize()
{
    return true;
}

void FrontendPictures::Deinit()
{
    for (const auto& roller: mPictures)
    {
        if (GpuTexture2D* textureptr = roller.second.mTexture)
        {
            gGraphicsDevice.DestroyTexture(textureptr);
        }
    }
    mPictures.clear();
    mCutscenes.clear();
    mPortraits.clear();
    mLogoFrames.clear();
}

const FrontendPicture* FrontendPictures::GetPicture(const std::string& pictureName) const
{
    const FrontendPicture* picture = nullptr;

    auto cache_it = mPictures.find(pictureName);
    if (cache_it != mPictures.end())
    {
        picture = &cache_it->second;
    }
    return picture;
}

void FrontendPictures::PreloadPictures(const FrontendConfig& config)
{
    for (const auto& roller: config.mRawPictures)
    {
        if (HasPicture(roller.mId))
            continue;

        FrontendPicture* picture = LoadPicture(roller.mId, roller.mFileName, roller.mDimensions, roller.mCategory);
        cxx_assert(picture);

        if (picture == nullptr)
            continue;

        if (roller.mCategory == eFrontendPictureCategory_Cutscene)
        {
            mCutscenes.push_back(picture);
            continue;
        }

        if (roller.mCategory == eFrontendPictureCategory_GameLogo)
        {
            mLogoFrames.push_back(picture);
            continue;
        }

        if (roller.mCategory == eFrontendPictureCategory_Portrait)
        {
            mPortraits.push_back(picture);
            continue;
        }
    }
}

FrontendPicture* FrontendPictures::LoadPicture(const std::string& id, const std::string& filename, const Point& dims, eFrontendPictureCategory category)
{
    cxx_assert((dims.x > 0) && (dims.y > 0));
    cxx_assert(category < eFrontendPictureCategory_COUNT);
    cxx_assert(!id.empty() && !filename.empty());

    if ((dims.x < 1) || (dims.y < 1) || id.empty() || filename.empty())
    {
        gConsole.LogMessage(eLogMessage_Warning, "Invalid raw picture '%s'", id.c_str());
        return nullptr;
    }

    if (HasPicture(id))
    {
        cxx_assert(false);
        return nullptr;
    }

    std::string filePath;

    if (!gFiles.GetFullPathToFile(filename, filePath))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot find raw picture '%s'", id.c_str());
        return nullptr;
    }

    std::vector<unsigned char> dataBuffer;
    if (!gFiles.ReadBinaryFile(filePath, dataBuffer))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot load raw picture '%s'", id.c_str());
        return nullptr;
    }

    const size_t ExpectDataLength = (dims.x * dims.y * 3);
    if (dataBuffer.size() != ExpectDataLength)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Invalid raw picture file size '%s'", id.c_str());
        return nullptr;
    }

    Point textureDims = dims;

    // enforce pot texture dims
    bool enforcePotDims = !gGraphicsDevice.mCaps.mFeatures[eGraphicsFeature_NPOT_Textures];
    if (enforcePotDims)
    {
        const Point potSize {
            cxx::get_next_pot(dims.x),
            cxx::get_next_pot(dims.y)
        };

        if (dims != potSize)
        {
            std::vector<unsigned char> resizeBuffer;
            resizeBuffer.resize(potSize.x * potSize.y * 3, 0);

            unsigned char* srcBuffer = dataBuffer.data();
            unsigned char* dstBuffer = resizeBuffer.data();

            const int SrcLineSizeBytes = dims.x * 3;
            const int DstLineSizeBytes = potSize.x * 3;
            for (int y = 0; y < dims.y; ++y)
            {
                ::memcpy(dstBuffer, srcBuffer, SrcLineSizeBytes);
                srcBuffer += SrcLineSizeBytes;
                dstBuffer += DstLineSizeBytes;
            }
            dataBuffer.swap(resizeBuffer);
            textureDims = potSize;
        }
    }

    GpuTexture2D* texture = gGraphicsDevice.CreateTexture2D(eTextureFormat_RGB8, textureDims.x, textureDims.y, dataBuffer.data());
    cxx_assert(texture);

    if (texture == nullptr)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot load raw picture '%s'", id.c_str());
        return nullptr;
    }
    // success
    FrontendPicture& picEntry = mPictures[id];
    picEntry.mFilePath = std::move(filePath);
    picEntry.mTexture = texture;
    picEntry.mTextureRegion.SetRegion({0, 0, dims.x, dims.y}, textureDims);
    return &picEntry;
}

bool FrontendPictures::HasPicture(const std::string& pictureName) const
{
    return mPictures.find(pictureName) != mPictures.end();
}

const FrontendPicture* FrontendPictures::GetCutscene(int index) const
{
    const FrontendPicture* picture = nullptr;
    if (index < GetCutsceneCount())
    {
        picture = mCutscenes[index];
    }
    cxx_assert(picture);
    return picture;
}

const FrontendPicture* FrontendPictures::GetPortrait(int index) const
{
    const FrontendPicture* picture = nullptr;
    if (index < GetPortraitCount())
    {
        picture = mPortraits[index];
    }
    cxx_assert(picture);
    return picture;
}

const FrontendPicture* FrontendPictures::GetLogoFrame(int index) const
{
    const FrontendPicture* picture = nullptr;
    if (index < GetLogoFrameCount())
    {
        picture = mLogoFrames[index];
    }
    cxx_assert(picture);
    return picture;
}

int FrontendPictures::GetPortraitCount() const
{
    return static_cast<int>(mPortraits.size());
}

int FrontendPictures::GetLogoFrameCount() const
{
    return static_cast<int>(mLogoFrames.size());
}

int FrontendPictures::GetCutsceneCount() const
{
    return static_cast<int>(mCutscenes.size());
}
