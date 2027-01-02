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
    eFrontendMenuPage_Cutscene,
    eFrontendMenuPage_MissionResult,
    eFrontendMenuPage_EndCredits,
    eFrontendMenuPage_COUNT
};

//////////////////////////////////////////////////////////////////////////

struct FrontendPicture
{
public:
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
        mRawPictures.clear();
        mCutscenes.clear();
        mCredits.clear();
    }
public:

    struct RawPicture
    {
        std::string mId;
        std::string mFileName;
        Point mDimensions {};
        eFrontendPictureCategory mCategory = eFrontendPictureCategory_Common;
    };
    std::vector<RawPicture> mRawPictures;

    // Moving part of picture, each font character is one image of it
    struct CutscenePart
    {
        std::string mFont;
        Point mPosition {};
        std::string mFrames; // one character per frame: digit is image, dot is no image, last one stays
    };

    // Shown after mission is passed
    struct Cutscene
    {
        int mMissionSection = 0;
        std::string mPicture;
        std::string mSpeech;
        std::string mSubtitle; // start of text ids
        std::vector<float> mSubtitleTimes; // start of each text in seconds
        std::vector<CutscenePart> mParts;
    };
    std::vector<Cutscene> mCutscenes;
    std::vector<std::string> mCredits; // lines of text, name starts with @
};

//////////////////////////////////////////////////////////////////////////