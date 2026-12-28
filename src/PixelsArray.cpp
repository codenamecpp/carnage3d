#include "stdafx.h"
#include "PixelsArray.h"

//////////////////////////////////////////////////////////////////////////

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

//////////////////////////////////////////////////////////////////////////

PixelsArray::~PixelsArray()
{
    Cleanup();
}

bool PixelsArray::Create(eTextureFormat format, int sizex, int sizey)
{
    if (format == eTextureFormat_Null || sizex < 1 || sizey < 1)
    {
        debug_assert(false);
        return false;
    }

    int bytesPerPixel = NumBytesPerPixel(format);
    if (bytesPerPixel == 0)
    {
        assert(bytesPerPixel > 0);
        return false;
    }

    const int dataLength = sizex * sizey * bytesPerPixel;
    if (dataLength > mCapacity)
    {
        Cleanup();

        mData = static_cast<unsigned char*>(malloc(dataLength));
        debug_assert(mData);

        if (mData == nullptr)
            return false;

        mCapacity = dataLength;
    }

    mSizex = sizex;
    mSizey = sizey;
    mFormat = format;

    return true;
}

bool PixelsArray::SaveToFile(const std::string& fileName)
{
    return SaveToFile(fileName, mFormat, mSizex, mSizey, mData);
}

bool PixelsArray::SaveToFile(const std::string& fileName, eTextureFormat format, int sizex, int sizey, unsigned char* pixels)
{
    if (format == eTextureFormat_Null)
        return false;

    int comp = NumBytesPerPixel(format);
    return stbi_write_png(fileName.c_str(), sizex, sizey, comp, pixels, sizex * comp) > 0;
}

bool PixelsArray::FillWithCheckerBoard()
{
    if (mFormat == eTextureFormat_Null)
        return false;

    if (mFormat == eTextureFormat_RGB8)
    {
        for (int iy = 0; iy < mSizey; ++iy)
        for (int ix = 0; ix < mSizex; ++ix)
        {
            unsigned char color = 0xFF;
            if ((iy / 8) % 2 == (ix / 8) % 2)
            {
                color = 0x00;
            }
            int offset = (iy * mSizex * 3) + (ix * 3);
            mData[offset + 0] = color;
            mData[offset + 1] = 0x00;
            mData[offset + 2] = color;
        }
    }
    if (mFormat == eTextureFormat_RGBA8)
    {
        for (int iy = 0; iy < mSizey; ++iy)
        for (int ix = 0; ix < mSizex; ++ix)
        {
            unsigned char color = 0xFF;
            if ((iy / 8) % 2 == (ix / 8) % 2)
            {
                color = 0x00;
            }
            int offset = (iy * mSizex * 4) + (ix * 4);
            mData[offset + 0] = color;
            mData[offset + 1] = 0x00;
            mData[offset + 2] = color;
            mData[offset + 3] = 0xFF;
        }
    }
    return true;
}

bool PixelsArray::FillWithColor(Color32 color)
{
    if (mFormat == eTextureFormat_Null)
        return false;

    int bpp = NumBytesPerPixel(mFormat);
    debug_assert(bpp == 3 || bpp == 4 || bpp == 1);

    for (int iy = 0; iy < mSizey; ++iy)
    for (int ix = 0; ix < mSizex; ++ix)
    {
        int offset = (iy * mSizex * bpp) + (ix * bpp);
        if (bpp == 1)
        {
            mData[offset + 0] = color.mR;
        }
        else
        {
            mData[offset + 0] = color.mR;
            mData[offset + 1] = color.mG;
            mData[offset + 2] = color.mB;
            if (bpp == 4)
            {
                mData[offset + 3] = color.mA;
            }
        }
    }
    return true;
}

void PixelsArray::Cleanup()
{
    if (mFormat == eTextureFormat_Null)
        return;

    debug_assert(mData);
    if (mData)
    {
        free(mData);
        mData = nullptr;
    }

    mFormat = eTextureFormat_Null;
    mSizex = 0;
    mSizey = 0;
    mCapacity = 0;
}

bool PixelsArray::HasContent() const
{
    return mFormat != eTextureFormat_Null;
}
