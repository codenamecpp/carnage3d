#include "stdafx.h"
#include "FrontendUi.h"
#include "TimeManager.h"
#include "GuiDrawContext.h"
#include "FontManager.h"
#include "Font.h"
#include "GameTextsManager.h"

//////////////////////////////////////////////////////////////////////////

void FrontendUi::MenuPage::StartMenuPage(FrontendUi& frontend)
{
    mPicBgUpper = frontend.mFrontendPictures.GetPicture("UPPER");
    cxx_assert(mPicBgUpper);

    mPicBgLower = frontend.mFrontendPictures.GetPicture("LOWER0");
    cxx_assert(mPicBgLower);

    mFontMenuHead = gFontManager.GetFont("F_MHEAD.FON");
    cxx_assert(mFontMenuHead);
}

void FrontendUi::MenuPage::DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context)
{
    DrawBackground(frontend, context);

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

//////////////////////////////////////////////////////////////////////////

void FrontendUi::MenuPage_Main::StartMenuPage(FrontendUi& frontend)
{
    MenuPage::StartMenuPage(frontend);

    mCurrentItemIndex = 0;
}

void FrontendUi::MenuPage_Main::DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context)
{
    MenuPage::DrawMenuPage(frontend, context);

    static const Point baseOffset {196, 220};

    Point keyOffset = baseOffset;
    if (mFontMenuHead)
    {
        // todo: temporary implementation

        Point itemOffset = baseOffset;
        
        mFontMenuHead->DrawString(context, gGameTexts.GetText("Play"), itemOffset);
        if (mCurrentItemIndex == 0)
        {
            keyOffset = itemOffset;
        }

        itemOffset.y += mFontMenuHead->GetLineHeight();
        mFontMenuHead->DrawString(context, gGameTexts.GetText("Options"), itemOffset);
        if (mCurrentItemIndex == 1)
        {
            keyOffset = itemOffset;
        }

        keyOffset.y -= mFontMenuHead->GetLineHeight() / 2;
        keyOffset.x -= 80; // todo: magic number
    }

    frontend.DrawKey(context, keyOffset);
}

void FrontendUi::MenuPage_Main::HandleMenuPageInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent)
{
    // todo: temporary implementation

    if (inputEvent.HasPressed(eKeycode_UP))
    {
        mCurrentItemIndex = (mCurrentItemIndex > 0) ? 0 : 1;
    }

    if (inputEvent.HasPressed(eKeycode_DOWN))
    {
        mCurrentItemIndex = (mCurrentItemIndex == 0) ? 1 : 0;
    }

    if (inputEvent.HasPressed(eKeycode_ENTER))
    {
        if (mCurrentItemIndex == 0)
        {
            frontend.ChangeMenuPage(eFrontendMenuPage_SelectMission);
        }
    }
}

//////////////////////////////////////////////////////////////////////////

void FrontendUi::MenuPage_SelectMission::StartMenuPage(FrontendUi& frontend)
{
    MenuPage::StartMenuPage(frontend);

    mPicBgLower = frontend.mFrontendPictures.GetPicture("LOWER1");
    cxx_assert(mPicBgLower);

    mFontCity1 = gFontManager.GetFont("F_CITY1.FON");
    cxx_assert(mFontCity1);

    mFontCity2 = gFontManager.GetFont("F_CITY2.FON");
    cxx_assert(mFontCity2);

    mFontCity3 = gFontManager.GetFont("F_CITY3.FON");
    cxx_assert(mFontCity3);

    mFontCity4 = gFontManager.GetFont("F_CITY4.FON");
    cxx_assert(mFontCity4);
}

void FrontendUi::MenuPage_SelectMission::DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context)
{
    MenuPage::DrawMenuPage(frontend, context);

    std::string chars = "0";
    chars[0] = static_cast<char>(mFontCity1->GetFontBaseCharCode());
    mFontCity1->DrawString(context, chars, {30, 30});

    chars[0] = static_cast<char>(mFontCity2->GetFontBaseCharCode());
    mFontCity2->DrawString(context, chars, {70, 70});

    chars[0] = static_cast<char>(mFontCity3->GetFontBaseCharCode());
    mFontCity3->DrawString(context, chars, {110, 110});

    chars[0] = static_cast<char>(mFontCity4->GetFontBaseCharCode());
    mFontCity4->DrawString(context, chars, {130, 130});
}

//////////////////////////////////////////////////////////////////////////

FrontendUi::FrontendUi(const FrontendConfig& frontendConfig)
    : mFrontendConfig(frontendConfig)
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
    mFrontendPictures.PreloadPictures(mFrontendConfig);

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

    StartAnimation(mLogoAnimState, 1.0f / 10.0f);
    StartAnimation(mKeyAnimState, 1.0f / 24.0f);
}

void FrontendUi::StopFrontend()
{
    ChangeMenuPage(eFrontendMenuPage_COUNT);
    for (MenuPage* roller: mMenuPages)
    {
        roller->StopMenuPage(*this);
    }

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

    UpdateAnimation(mLogoAnimState, deltaTime);
    UpdateAnimation(mKeyAnimState, deltaTime);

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

void FrontendUi::StartAnimation(AnimationState& animState, float frameDuration)
{
    animState = {};
    animState.mFrameDuration = frameDuration;
}

void FrontendUi::UpdateAnimation(AnimationState& animState, float deltaTime)
{
    if (animState.mFrameDuration > 0.0f)
    {
        animState.mTimeSinceLastFrame += deltaTime;
        while (animState.mTimeSinceLastFrame >= animState.mFrameDuration)
        {
            animState.mTimeSinceLastFrame -= animState.mFrameDuration;
            ++animState.mFramesCounter;
        }
    }
}

void FrontendUi::DrawLogo(GuiDrawContext& context)
{
    const int animationFrame = mLogoAnimState.mFramesCounter % mFrontendPictures.GetLogoFrameCount();
    
    const FrontendPicture* logoFrame = mFrontendPictures.GetLogoFrame(animationFrame);
    DrawFrontendPicture(logoFrame, context, {});
}

void FrontendUi::DrawKey(GuiDrawContext& context, const Point& position)
{
    if (mFontKey == nullptr)
        return;

    const int animationFrame = mKeyAnimState.mFramesCounter % mFontKey->GetNumCharacters();

    std::string chars;
    chars.push_back(static_cast<char>(mFontKey->GetFontBaseCharCode() + animationFrame));
    mFontKey->DrawString(context, chars, position);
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
