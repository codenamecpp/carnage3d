#include "stdafx.h"
#include "FrontendUi.h"
#include "TimeManager.h"
#include "GuiDrawContext.h"
#include "FontManager.h"
#include "Font.h"
#include "GameTextsManager.h"
#include "CarnageGame.h"
#include "MainMenuGamestate.h"
#include "AudioManager.h"

//////////////////////////////////////////////////////////////////////////

void FrontendUi::AnimationState::Setup(float fps, int framesCount)
{
    cxx_assert(fps > 0.0f);
    cxx_assert(framesCount > 0);

    mFramesCount = framesCount;
    mFrame = 0;
    mTimeSinceLastFrame = 0.0f;
    mFrameDuration = 1.0f / fps;
    mTotalDuration = mFrameDuration * mFramesCount;
}

void FrontendUi::AnimationState::Update(float deltaTime, bool enableLoop)
{
    if (mFramesCount < 1)
        return;

    if (!enableLoop && Finished())
        return;

    mTimeSinceLastFrame += deltaTime;
    if (mTimeSinceLastFrame < mFrameDuration)
        return;

    const int numFrames = static_cast<int>(mTimeSinceLastFrame / mFrameDuration);
    mTimeSinceLastFrame -= (numFrames * mFrameDuration);
    mFrame += numFrames;
    if (mFrame >= mFramesCount)
    {
        if (enableLoop)
        {
            mFrame %= mFramesCount;
        }
        else
        {
            mFrame = mFramesCount - 1;
            mTimeSinceLastFrame = mFrameDuration;
        }
    }
}

void FrontendUi::AnimationState::Restart()
{
    mTimeSinceLastFrame = 0.0f;
    mFrame = 0;
}

void FrontendUi::AnimationState::Clear()
{
    mTimeSinceLastFrame = 0.0f;
    mFrameDuration = 0.0f;
    mTotalDuration = 0.0f;
    mFramesCount = 0;
    mFrame = 0;
}

bool FrontendUi::AnimationState::Finished() const
{
    return (mFramesCount < 1) || ((mFrame == (mFramesCount - 1)) && (mTimeSinceLastFrame >= mFrameDuration));
}

//////////////////////////////////////////////////////////////////////////

void FrontendUi::MenuPage::StartMenuPage(FrontendUi& frontend)
{
    mPicBgUpper = frontend.mFrontendPictures.GetPicture("UPPER");
    cxx_assert(mPicBgUpper);

    mPicBgLower = frontend.mFrontendPictures.GetPicture("LOWER0");
    cxx_assert(mPicBgLower);

    mFontMenuHead = gFontManager.GetFont("F_MHEAD.FON");
    cxx_assert(mFontMenuHead);

    mFontMenuText = gFontManager.GetFont("F_MTEXT.FON");
    cxx_assert(mFontMenuText);

    mFontMenuMiss = gFontManager.GetFont("F_MMISS.FON");
    cxx_assert(mFontMenuMiss);
}

void FrontendUi::MenuPage::EnterMenuPage(FrontendUi& frontend)
{
    ClearKeyPrompts();
}

void FrontendUi::MenuPage::DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context)
{
    DrawBackground(frontend, context);
    DrawKeyPrompts(frontend, context);

    frontend.DrawLogo(context);
}

void FrontendUi::MenuPage::HandleMenuPageInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent)
{

}

void FrontendUi::MenuPage::DrawBackground(FrontendUi& frontend, GuiDrawContext& context)
{
    frontend.DrawFrontendPicture(mPicBgUpper, context, {});

    Point lowerPartOffset {};
    if (mPicBgUpper)
    {
        lowerPartOffset.y = mPicBgUpper->mTextureRegion.mRectangle.h;
    }
    frontend.DrawFrontendPicture(mPicBgLower, context, lowerPartOffset);
}

void FrontendUi::MenuPage::DrawKeyPrompts(FrontendUi& frontend, GuiDrawContext& context)
{
    if (mFontMenuText == nullptr)
        return;

    static const int marginOffset = 2;
    for (const KeyPrompt& roller: mKeyPrompts)
    {
        if (roller.mText.empty())
            continue;

        Point textDims;
        mFontMenuText->MeasureString(roller.mText, textDims);

        Point textPosition { 0, frontend.mReferenceResolution.y - textDims.y};

        switch (roller.mAlign)
        {
            case eKeyPromptAlign_Left:
                textPosition.x = marginOffset;
            break;

            case eKeyPromptAlign_Center:
                textPosition.x = (frontend.mReferenceResolution.x - textDims.x) >> 1;
            break;

            case eKeyPromptAlign_Right:
                textPosition.x = (frontend.mReferenceResolution.x - textDims.x) - marginOffset;
            break;
        }

        mFontMenuText->DrawString(context, roller.mText, textPosition);
    }
}

void FrontendUi::MenuPage::PlayFrontendSfx(SfxSampleIndex sampleId) const
{
    if (!gAudioManager.StartSound(eSfxSampleType_Frontend, sampleId, SfxFlags_None, {}))
    {
        cxx_assert(false);
    }
}

void FrontendUi::MenuPage::SetKeyPrompt(eKeyPromptAlign align, std::string_view keyTextId, std::string_view descTextId)
{
    cxx::erase_elements_if(mKeyPrompts, [align](const KeyPrompt& keyPrompt)
        {
            return align == keyPrompt.mAlign;
        });

    KeyPrompt& keyPrompt = mKeyPrompts.emplace_back();
    keyPrompt.mAlign = align;
    gGameTexts.GetTextF("sscolon", 
        keyPrompt.mText, 
        gGameTexts.GetText(keyTextId).c_str(), 
        gGameTexts.GetText(descTextId).c_str());

    cxx_assert(!keyPrompt.mText.empty());
}

void FrontendUi::MenuPage::ClearKeyPrompts()
{
    mKeyPrompts.clear();
}

//////////////////////////////////////////////////////////////////////////

void FrontendUi::MenuPage_Main::StartMenuPage(FrontendUi& frontend)
{
    MenuPage::StartMenuPage(frontend);

    mCurrentItemIndex = 0;

    mItems.clear();
    mItems.push_back(gGameTexts.GetText("Play"));
    mItems.push_back(gGameTexts.GetText("Options"));
}

void FrontendUi::MenuPage_Main::EnterMenuPage(FrontendUi& frontend)
{
    MenuPage::EnterMenuPage(frontend);

    SetKeyPrompt(eKeyPromptAlign_Center, "esc-key", "Quit");
}

void FrontendUi::MenuPage_Main::DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context)
{
    MenuPage::DrawMenuPage(frontend, context);

    if (mItems.empty())
        return;

    if (mFontMenuHead)
    {
        for (int itemIndex = 0; itemIndex < eMenuItem_COUNT; ++itemIndex)
        {
            mFontMenuHead->DrawString(context, mItems[itemIndex], GetMenuItemPosition(itemIndex));
        }
    }

    // key
    const Point keyPosition = GetMenuItemPosition(mCurrentItemIndex) + Point{-8, GetMenuItemHeight() >> 1};
    frontend.DrawKey(context, keyPosition);
}

void FrontendUi::MenuPage_Main::HandleMenuPageInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent)
{
    if (inputEvent.HasPressed(eKeycode_ESCAPE))
    {
        inputEvent.SetConsumed();
        frontend.mFrontendController.OnPlayerQuittingGame();
    }

    if (inputEvent.HasPressed(eKeycode_UP))
    {
        inputEvent.SetConsumed();
        mCurrentItemIndex = (GetMenuItemsCount() + (mCurrentItemIndex - 1)) % GetMenuItemsCount();
        PlayFrontendSfx(SfxFrontend_Up);
    }

    if (inputEvent.HasPressed(eKeycode_DOWN))
    {
        inputEvent.SetConsumed();
        mCurrentItemIndex = (GetMenuItemsCount() + (mCurrentItemIndex + 1)) % GetMenuItemsCount();
        PlayFrontendSfx(SfxFrontend_Down);
    }

    if (inputEvent.HasPressed(eKeycode_ENTER))
    {
        inputEvent.SetConsumed();
        switch (mCurrentItemIndex)
        {
            case eMenuItem_Start:
            {
                PlayFrontendSfx(SfxFrontend_Enter);
                frontend.ChangeMenuPage(eFrontendMenuPage_SelectMission);
            }
            break;
            case eMenuItem_Options:
            {
                // todo
            }
            break;
            default:
                cxx_assert(false);
            break;
        }
    }
}

int FrontendUi::MenuPage_Main::GetMenuItemHeight() const
{
    return mFontMenuHead ? mFontMenuHead->GetLineHeight() : 1;
}

int FrontendUi::MenuPage_Main::GetMenuItemsCount() const
{
    return static_cast<int>(mItems.size());
}

Point FrontendUi::MenuPage_Main::GetMenuItemsPosition() const
{
    return Point {196, 220}; // hardcoded
}

Point FrontendUi::MenuPage_Main::GetMenuItemPosition(int itemIndex) const
{
    const Point itemsOffset = GetMenuItemsPosition();
    return itemsOffset + Point{0, itemIndex * GetMenuItemHeight()};
}

//////////////////////////////////////////////////////////////////////////

void FrontendUi::MenuPage_SelectMission::StartMenuPage(FrontendUi& frontend)
{
    MenuPage::StartMenuPage(frontend);

    mCitiesOnMap.clear();
    mCurrentCityIndex = 0;
    mCurrentMissionIndex = 0;

    mPicBgLower = frontend.mFrontendPictures.GetPicture("LOWER1");
    cxx_assert(mPicBgLower);

    for (const GameCityInfo& cityInfo: gCarnageGame.GetAllCities())
    {
        CityOnMap& cityOnMap = mCitiesOnMap.emplace_back();
        cityOnMap.mId = cityInfo.mId;
        cityOnMap.mDisplayName = gGameTexts.GetText(cityInfo.mTitleTextId);

        cityOnMap.mMissions.reserve(cityInfo.mMissions.size());
        for (const GameMissionInfo& missionInfo: cityInfo.mMissions)
        {
            cityOnMap.mMissions.emplace_back();
            gGameTexts.GetTextF("dscolon", 
                cityOnMap.mMissions.back(), 
                cityOnMap.mMissions.size(), gGameTexts.GetText(missionInfo.mTitleTextId).c_str());
        }

        // todo: move to config

        if (cityInfo.mId == "liberty_city")
        {
            cityOnMap.mAnimPosition = Point{470, 242}; // hardcoded 
            cityOnMap.mNamePosition = Point{470, 306}; // hardcoded 
            cityOnMap.mMissionsPosition = Point{490, 336}; // hardcoded 
            if (Font* animFont = gFontManager.GetFont("F_CITY4.FON"))
            {
                cityOnMap.mFontAnim = animFont;
                cityOnMap.mAnimState.Setup(20.0f, animFont->GetNumCharacters());
            }
            cxx_assert(cityOnMap.mFontAnim);
            continue;
        }

        if (cityInfo.mId == "san_andreas")
        {
            cityOnMap.mAnimPosition = Point{80, 230}; // hardcoded
            cityOnMap.mNamePosition = Point{80, 302}; // hardcoded
            cityOnMap.mMissionsPosition = Point{88, 332}; // hardcoded
            if (Font* animFont = gFontManager.GetFont("F_CITY1.FON"))
            {
                cityOnMap.mFontAnim = animFont;
                cityOnMap.mAnimState.Setup(20.0f, animFont->GetNumCharacters());
            }
            cxx_assert(cityOnMap.mFontAnim);
            continue;
        }

        if (cityInfo.mId == "vice_city")
        {
            cityOnMap.mAnimPosition = Point{368, 338}; // hardcoded 
            cityOnMap.mNamePosition = Point{368, 410}; // hardcoded 
            cityOnMap.mMissionsPosition = Point{368, 440}; // hardcoded 
            if (Font* animFont = gFontManager.GetFont("F_CITY3.FON"))
            {
                cityOnMap.mFontAnim = animFont;
                cityOnMap.mAnimState.Setup(20.0f, animFont->GetNumCharacters());
            }
            cxx_assert(cityOnMap.mFontAnim);
            continue;
        }

        cxx_assert(false); 
    }
}

void FrontendUi::MenuPage_SelectMission::EnterMenuPage(FrontendUi& frontend)
{
    MenuPage::EnterMenuPage(frontend);

    SetKeyPrompt(eKeyPromptAlign_Left, "esc-key", "Cancel");
    SetKeyPrompt(eKeyPromptAlign_Right, "rtn-key", "Play");
}

void FrontendUi::MenuPage_SelectMission::UpdateMenuPage(FrontendUi& frontend, float deltaTime)
{
    MenuPage::UpdateMenuPage(frontend, deltaTime);

    // update city anims
    for (int icity = 0; icity < GetCitiesOnMapCount(); ++icity)
    {
        const bool isCurrentCity = (icity == mCurrentCityIndex);

        AnimationState& animState = mCitiesOnMap[icity].mAnimState;
        if (isCurrentCity || (animState.mFrame > 0))
        {
            animState.Update(deltaTime, isCurrentCity);
        }

        if (animState.Finished())
        {
            animState.Restart();
        }
    }
}

void FrontendUi::MenuPage_SelectMission::DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context)
{
    MenuPage::DrawMenuPage(frontend, context);

    if (mCitiesOnMap.empty())
        return;

    for (int icity = 0; icity < GetCitiesOnMapCount(); ++icity)
    {
        const CityOnMap& cityOnMap = mCitiesOnMap[icity];
        if (Font* fontAnim = cityOnMap.mFontAnim)
        {
            char animCharacter[] = { static_cast<char>(fontAnim->GetFontBaseCharCode() + cityOnMap.mAnimState.mFrame), 0 };
            fontAnim->DrawString(context, animCharacter, cityOnMap.mAnimPosition);
        }
        if (mFontMenuText)
        {
            mFontMenuText->DrawString(context, cityOnMap.mDisplayName, cityOnMap.mNamePosition);
        }

        Point missionsPosition = cityOnMap.mMissionsPosition;
        if (mFontMenuMiss)
        {
            for (const std::string& roller: cityOnMap.mMissions)
            {
                mFontMenuMiss->DrawString(context, roller, missionsPosition);
                missionsPosition.y += mFontMenuMiss->GetLineHeight();
            }
        }
    }

    // key
    Point keyPosition = mCitiesOnMap[mCurrentCityIndex].mMissionsPosition;
    if (mFontMenuMiss)
    {
        keyPosition.y += mFontMenuMiss->GetLineHeight() * mCurrentMissionIndex;
        keyPosition.y += (mFontMenuMiss->GetLineHeight() >> 1);
    }
    frontend.DrawKey(context, keyPosition);
}

void FrontendUi::MenuPage_SelectMission::HandleMenuPageInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent)
{
    if (inputEvent.HasPressed(eKeycode_ESCAPE))
    {
        inputEvent.SetConsumed();
        frontend.ChangeMenuPage(eFrontendMenuPage_Main);
        PlayFrontendSfx(SfxFrontend_Back);
    }

    if (inputEvent.HasPressed(eKeycode_UP))
    {
        inputEvent.SetConsumed();
        SelectNextMission(-1);
        PlayFrontendSfx(SfxFrontend_Up);
    }

    if (inputEvent.HasPressed(eKeycode_DOWN))
    {
        inputEvent.SetConsumed();
        SelectNextMission(1);
        PlayFrontendSfx(SfxFrontend_Down);
    }

    if (inputEvent.HasPressed(eKeycode_LEFT))
    {
        inputEvent.SetConsumed();
        SelectNextCity(-1);
        PlayFrontendSfx(SfxFrontend_Left);
    }

    if (inputEvent.HasPressed(eKeycode_RIGHT))
    {
        inputEvent.SetConsumed();
        SelectNextCity(1);
        PlayFrontendSfx(SfxFrontend_Right);
    }

    if (inputEvent.HasPressed(eKeycode_ENTER))
    {
        inputEvent.SetConsumed();
        if (!mCitiesOnMap.empty())
        {
            frontend.mFrontendController.OnPlayerSelectMission(mCitiesOnMap[mCurrentCityIndex].mId, ""); // todo: missions
            PlayFrontendSfx(SfxFrontend_Enter);
        }
    }
}

void FrontendUi::MenuPage_SelectMission::SelectNextCity(int delta)
{
    if (delta)
    {
        mCurrentCityIndex = (GetCitiesOnMapCount() + (mCurrentCityIndex + delta)) % GetCitiesOnMapCount();
        mCurrentMissionIndex = 0;
    }
}

void FrontendUi::MenuPage_SelectMission::SelectNextMission(int delta)
{
    if (delta)
    {
        mCurrentMissionIndex = (GetMissionsCount() + (mCurrentMissionIndex + delta)) % GetMissionsCount();
    }
}

int FrontendUi::MenuPage_SelectMission::GetCitiesOnMapCount() const
{
    return static_cast<int>(mCitiesOnMap.size());
}

int FrontendUi::MenuPage_SelectMission::GetMissionsCount() const
{
    return mCitiesOnMap.empty() ? 0 : static_cast<int>(mCitiesOnMap[mCurrentCityIndex].mMissions.size());
}

//////////////////////////////////////////////////////////////////////////

void FrontendUi::MenuPage_Loading::DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context)
{
    MenuPage::DrawMenuPage(frontend, context);

    if (mFontMenuHead)
    {
        const std::string& loadingText = gGameTexts.GetText("Loading");

        Point textDims;
        mFontMenuHead->MeasureString(loadingText, textDims);
        mFontMenuHead->DrawString(context, loadingText, Point {(frontend.mReferenceResolution.x - textDims.x) >> 1, 410});
    }
}

//////////////////////////////////////////////////////////////////////////

FrontendUi::FrontendUi(MainMenuGamestate& frontendController)
    : mFrontendController(frontendController)
    , mReferenceResolution(640, 480)
{
    mMenuPages[eFrontendMenuPage_Main] = &mMenuPage_Main;
    mMenuPages[eFrontendMenuPage_Settings] = &mMenuPage_Settings;
    mMenuPages[eFrontendMenuPage_SelectPlayer] = &mMenuPage_SelectPlayer;
    mMenuPages[eFrontendMenuPage_SelectMission] = &mMenuPage_SelectMission;
    mMenuPages[eFrontendMenuPage_Loading] = &mMenuPage_Loading;
    mMenuPages[eFrontendMenuPage_EndCredits] = &mMenuPage_EndCredits;
}

FrontendUi::~FrontendUi()
{
    mFrontendPictures.Deinit();
}

void FrontendUi::StartFrontend()
{
    ConfigureScreenArea();

    // preload resources
    mFrontendPictures.PreloadPictures(mFrontendController.GetFrontendConfig());

    mFontKey = gFontManager.GetFont("F_KEY.FON");
    cxx_assert(mFontKey);

    // activate screen
    gGuiManager.AttachScreen(this);

    for (MenuPage* roller: mMenuPages)
    {
        roller->StartMenuPage(*this);
    }

    // setup menu page
    ChangeMenuPage(eFrontendMenuPage_Main);

    mLogoAnimState.Setup(10.0f, mFrontendPictures.GetLogoFrameCount());

    if (mFontKey)
    {
        mKeyAnimState.Setup(24.0f, mFontKey->GetNumCharacters());
    }
}

void FrontendUi::StopFrontend()
{
    ChangeMenuPage(eFrontendMenuPage_COUNT);
    for (MenuPage* roller: mMenuPages)
    {
        roller->StopMenuPage(*this);
    }

    mLogoAnimState.Clear();
    mKeyAnimState.Clear();

    gGuiManager.DetachScreen(this);
}

void FrontendUi::HandleInputEvent(KeyInputEvent& inputEvent)
{
    if (mCurrentMenuPage)
    {
        mCurrentMenuPage->HandleMenuPageInputEvent(*this, inputEvent);
    }
}

void FrontendUi::UpdateScreen()
{
    const float deltaTime = gTimeManager.mUiFrameDelta;

    mLogoAnimState.Update(deltaTime, true);
    mKeyAnimState.Update(deltaTime, true);

    if (mCurrentMenuPage)
    {
        mCurrentMenuPage->UpdateMenuPage(*this, deltaTime);
    }
}

void FrontendUi::DrawScreen(GuiDrawContext& context)
{
    if (mCurrentMenuPage)
    {
        mCurrentMenuPage->DrawMenuPage(*this, context);
    }
}

void FrontendUi::OnScreenResolutionChanged()
{
    ConfigureScreenArea();
}

void FrontendUi::ConfigureScreenArea()
{
    const Point screenResolution = gGraphicsDevice.mScreenResolution;

    cxx_assert(screenResolution.x >= mReferenceResolution.x);
    cxx_assert(screenResolution.y >= mReferenceResolution.y);

    mScreenArea.y = 0;
    mScreenArea.h = screenResolution.y;

    const float aspectRatio = (mReferenceResolution.x * 1.0f) / mReferenceResolution.y;
    mScreenArea.w = static_cast<int>(mScreenArea.h * aspectRatio);
    mScreenArea.x = (screenResolution.x - mScreenArea.w) / 2;

    mScreenScale = (mScreenArea.h * 1.0f) / mReferenceResolution.y;
    cxx_assert(mScreenScale >= 1.0f);
}

void FrontendUi::ChangeMenuPage(eFrontendMenuPage pageId)
{
    MenuPage* nextMenuPage = (pageId < eFrontendMenuPage_COUNT) ? mMenuPages[pageId] : nullptr;
    if (mCurrentMenuPage == nextMenuPage)
        return;

    if (mCurrentMenuPage)
    {
        mCurrentMenuPage->LeaveMenuPage(*this);
    }
    mCurrentMenuPage = nextMenuPage;
    if (mCurrentMenuPage)
    {
        mCurrentMenuPage->EnterMenuPage(*this);
    }
}

void FrontendUi::DrawLogo(GuiDrawContext& context)
{    
    const FrontendPicture* logoFrame = mFrontendPictures.GetLogoFrame(mLogoAnimState.mFrame);
    DrawFrontendPicture(logoFrame, context, {});
}

void FrontendUi::DrawKey(GuiDrawContext& context, const Point& position)
{
    if (mFontKey == nullptr)
        return;

    const Point offset { 
        mFontKey->GetMaxCharWidth(), 
        mFontKey->GetLineHeight() >> 1 
    };
    const char chars[] = {static_cast<char>(mFontKey->GetFontBaseCharCode() + mKeyAnimState.mFrame), 0};
    mFontKey->DrawString(context, chars, position - offset);
}

void FrontendUi::DrawFrontendPicture(const FrontendPicture* picture, GuiDrawContext& context, const Point& screenPosition)
{
    if (picture == nullptr)
        return;

    const Rect screenRect
    {
        screenPosition.x,
        screenPosition.y,
        picture->mTextureRegion.mRectangle.w,
        picture->mTextureRegion.mRectangle.h
    };
    context.DrawPicture(picture->mTexture, picture->mTextureRegion, screenRect);
}
