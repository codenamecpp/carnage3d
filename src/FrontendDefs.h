#pragma once

//////////////////////////////////////////////////////////////////////////

class FrontendUi;

//////////////////////////////////////////////////////////////////////////

enum eFrontendPictureCategory
{
    eFrontendPictureCategory_Common,
    eFrontendPictureCategory_Cutscene,
    eFrontendPictureCategory_GameLogo,
    eFrontendPictureCategory_Portrait,
    eFrontendPictureCategory_COUNT
};

decl_enum_strings(eFrontendPictureCategory);

enum eFrontendMenuPage
{
    eFrontendMenuPage_Main,
    eFrontendMenuPage_Settings,
    eFrontendMenuPage_SelectPlayer,
    eFrontendMenuPage_SelectMission,
    eFrontendMenuPage_Loading,
    eFrontendMenuPage_EndCredits,
    eFrontendMenuPage_COUNT
};

//////////////////////////////////////////////////////////////////////////

struct FrontendPicture
{
public:
    std::string mFilePath;

    TextureRegion mTextureRegion;
    GpuTexture2D* mTexture = nullptr;
};

//////////////////////////////////////////////////////////////////////////

struct FrontendConfig
{
public:
    FrontendConfig() = default;
    inline void Clear()
    {
        mConfigName.clear();
        mRawPictures.clear();
    }
public:
    std::string mConfigName; // json doc name

    struct RawPicture
    {
        std::string mId;
        std::string mFileName;
        Point mDimensions {};
        eFrontendPictureCategory mCategory = eFrontendPictureCategory_Common;
    };
    std::vector<RawPicture> mRawPictures;
};

//////////////////////////////////////////////////////////////////////////