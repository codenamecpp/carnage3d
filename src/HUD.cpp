#include "stdafx.h"
#include "HUD.h"
#include "SpriteBatch.h"
#include "GuiDrawContext.h"
#include "Pedestrian.h"
#include "SpriteManager.h"
#include "GameMapManager.h"
#include "FontManager.h"
#include "Font.h"
#include "GameTextsManager.h"
#include "TimeManager.h"
#include "HumanPlayer.h"
#include "CarnageGame.h"
#include "GameObjectsManager.h"
#include "Vehicle.h"
#include "cvars.h"

CvarInt gCvarTextSpeed("g_textSpeed", 2, 1, 3, "Speed of ingame messages in range 1-3", CvarFlags_Archive);

//////////////////////////////////////////////////////////////////////////

HUDPanel::HUDPanel()
    : mScreenPosition()
    , mSize()
    , mMinSize()
    , mMaxSize()
    , mLocalPosition()
{
}

HUDPanel::~HUDPanel()
{
}

void HUDPanel::SetPosition(const Point& localPosition)
{
    mLocalPosition = localPosition;
}

void HUDPanel::SetSizeLimits(const Point& minSize, const Point& maxSize)
{
    mMaxSize = maxSize;
    debug_assert(mMaxSize.x >= 0);
    debug_assert(mMaxSize.y >= 0);

    mMinSize = minSize;
    debug_assert(mMinSize.x >= 0);
    debug_assert(mMinSize.y >= 0);

    debug_assert(mMinSize.x <= mMaxSize.x);
    debug_assert(mMinSize.y <= mMaxSize.y);
}

void HUDPanel::Self_ComputeSize(Point& outputSize) const
{
    // do nothing
}

void HUDPanel::Self_DrawFrame(GuiDrawContext& guiContext)
{
    // do nothing
}

void HUDPanel::Self_UpdateFrame()
{
    // do nothing
}

void HUDPanel::Self_SetupHUD()
{
    // do nothing
}

void HUDPanel::ComputeSize()
{
    Point childSize_max {0, 0};
    Point childSize_acc {0, 0};

    mSize.x = 0;
    mSize.y = 0;

    bool isFirst = true;

    for (HUDPanel* currChild: mChildPanels)
    {
        if (!currChild->IsVisible())
            continue;

        currChild->ComputeSize();
        childSize_max.x = std::max(currChild->mSize.x, childSize_max.x);
        childSize_max.y = std::max(currChild->mSize.y, childSize_max.y);
        childSize_acc.x += currChild->mSize.x;
        childSize_acc.y += currChild->mSize.y;

        if (mLayoutMode == eLayoutMode_None)
        {
            if (currChild->mHorzAlignMode == eHorzAlignMode_None)
            {
                mSize.x = std::max(mSize.x, currChild->mLocalPosition.x + currChild->mSize.x);
            }
            else
            {
                mSize.x = std::max(mSize.x, currChild->mSize.x);
            }

            if (currChild->mVertAlignMode == eVertAlignMode_None)
            {
                mSize.y = std::max(mSize.y, currChild->mLocalPosition.y + currChild->mSize.y);
            }
            else
            {
                mSize.y = std::max(mSize.y, currChild->mSize.y);
            }
        }

        // spacing
        if (isFirst)
        {
            childSize_acc.x += mInnerSpacing;
            childSize_acc.y += mInnerSpacing;
        }
        isFirst = false;
    }

    Self_ComputeSize(mSize);

    if (mLayoutMode == eLayoutMode_Vert)
    {
        mSize.x = std::max(childSize_max.x, mSize.x);
        mSize.y = std::max(childSize_acc.y, mSize.y);
    }
    else if (mLayoutMode == eLayoutMode_Horz)
    {
        mSize.x = std::max(childSize_acc.x, mSize.x);
        mSize.y = std::max(childSize_max.y, mSize.y);
    }

    if (mMaxSize.x > 0)
    {
        mSize.x = std::min(mSize.x, mMaxSize.x);
    }

    if (mMaxSize.y > 0)
    {
        mSize.y = std::min(mSize.y, mMaxSize.y);
    }

    if (mMinSize.x > 0)
    {
        mSize.x = std::max(mSize.x, mMinSize.x);
    }

    if (mMinSize.y > 0)
    {
        mSize.y = std::max(mSize.y, mMinSize.y);
    }
}

void HUDPanel::ComputePosition()
{
    ComputeOwnScreenPosition();

    Point child_offet = mScreenPosition;
    for (HUDPanel* currChild: mChildPanels)
    {
        if (!currChild->IsVisible())
            continue;

        // apply layout before compute full position
        if (mLayoutMode == eLayoutMode_Horz)
        {
            currChild->mScreenPosition.x = child_offet.x;
        }
        if (mLayoutMode == eLayoutMode_Vert)
        {
            currChild->mScreenPosition.y = child_offet.y;
        }
        currChild->ComputePosition();
        child_offet.x += currChild->mSize.x + mInnerSpacing;
        child_offet.y += currChild->mSize.y + mInnerSpacing;
    }
}

void HUDPanel::ComputeOwnScreenPosition()
{
    if (mParentContainer == nullptr)
    {
        mScreenPosition = mLocalPosition;
        return;
    }
    
    if (mParentContainer->mLayoutMode != eLayoutMode_Horz)
    {
        mScreenPosition.x = mParentContainer->mScreenPosition.x + mLocalPosition.x; // compute x coord
        switch (mHorzAlignMode)
        {
        case HUDPanel::eHorzAlignMode_Right: 
            mScreenPosition.x = mParentContainer->mScreenPosition.x + (mParentContainer->mSize.x - mSize.x);
        break;
        case HUDPanel::eHorzAlignMode_Center: 
            mScreenPosition.x = mParentContainer->mScreenPosition.x + (mParentContainer->mSize.x / 2) - (mSize.x / 2);
        break;
        default:
        break;
        }
    }

    if (mParentContainer->mLayoutMode != eLayoutMode_Vert)
    {
        mScreenPosition.y = mParentContainer->mScreenPosition.y + mLocalPosition.y; // compute y coord
        switch (mVertAlignMode)
        {
        case HUDPanel::eVertAlignMode_Bottom:
            mScreenPosition.y = mParentContainer->mScreenPosition.y + (mParentContainer->mSize.y - mSize.y);
        break;
        case HUDPanel::eVertAlignMode_Center:
            mScreenPosition.y = mParentContainer->mScreenPosition.y + (mParentContainer->mSize.y / 2) - (mSize.y / 2);
        break;
        case HUDPanel::eVertAlignMode_Quarter:
            mScreenPosition.y = mParentContainer->mScreenPosition.y + (mParentContainer->mSize.y - mSize.y) / 4;
        break;
        default:
        break;
        }
    }
}

void HUDPanel::SetAlignMode(eHorzAlignMode horzAlignMode, eVertAlignMode vertAlignMode)
{
    mHorzAlignMode = horzAlignMode;
    mVertAlignMode = vertAlignMode;
}

void HUDPanel::SetVisible(bool isVisible)
{
    mIsVisible = isVisible;
}

bool HUDPanel::IsVisible() const
{
    return mIsVisible;
}

void HUDPanel::SetClipChildren(bool isClipChildren)
{
    mClipChildren = isClipChildren;
}

void HUDPanel::SetLayoutMode(eLayoutMode layoutMode)
{
    mLayoutMode = layoutMode;
}

void HUDPanel::SetInnerSpacing(int panelsSpacing)
{
    mInnerSpacing = panelsSpacing;
}

void HUDPanel::AttachPanel(HUDPanel* panel)
{
    debug_assert(panel);
    if ((panel == nullptr) || (panel == this))
        return;

    if (cxx::contains(mChildPanels, panel))
        return;

    if (panel->mParentContainer)
    {
        panel->mParentContainer->DetachPanel(panel);
    }
    panel->mParentContainer = this;
    mChildPanels.push_back(panel);
}

void HUDPanel::DetachPanel(HUDPanel* panel)
{
    debug_assert(panel);
    debug_assert(panel->mParentContainer == this);
    if (panel->mParentContainer == this)
    {
        panel->mParentContainer = nullptr;
        cxx::erase_elements(mChildPanels, panel);
    }
}

void HUDPanel::SetupHUD()
{
    for (HUDPanel* currPanel: mChildPanels)
    {
        currPanel->SetupHUD();
    }
    Self_SetupHUD();
}

void HUDPanel::DrawFrame(GuiDrawContext& guiContext)
{
    Self_DrawFrame(guiContext);

    bool enableClipChildren = mClipChildren && !mChildPanels.empty();
    if (enableClipChildren)
    {
        Rect cliprect {mScreenPosition.x, mScreenPosition.y, mSize.x, mSize.y};
        if (!guiContext.EnterChildClipArea(cliprect))
            return;
    }

    for (HUDPanel* currPanel: mChildPanels)
    {
        if (currPanel->IsVisible())
        {
            currPanel->DrawFrame(guiContext);
        }
    }

    if (enableClipChildren)
    {
        guiContext.LeaveChildClipArea();
    }
}

void HUDPanel::UpdateFrame()
{
    Self_UpdateFrame();
    for (HUDPanel* currPanel: mChildPanels)
    {
        if (currPanel->IsVisible())
        {
            currPanel->UpdateFrame();
        }
    }
}

//////////////////////////////////////////////////////////////////////////

void HUDText::SetTextFont(Font* textFont, int fontRemap)
{
    mTextFont = textFont;
    mTextPaletteIndex = gGameMap.mStyleData.GetFontPaletteIndex(fontRemap);
}

void HUDText::SetText(const std::string& textString)
{
    mText = textString;
}

void HUDText::SetText(const std::string& textString, int maxWidth)
{
    mText = mTextFont ? mTextFont->WrapText(textString, maxWidth) : textString;
}

void HUDText::SetTextRemap(int fontRemap)
{
    mTextPaletteIndex = gGameMap.mStyleData.GetFontPaletteIndex(fontRemap);
}

void HUDText::Self_DrawFrame(GuiDrawContext& guiContext)
{
    if ((mTextFont == nullptr) || mText.empty())
        return;

    mTextFont->DrawString(guiContext, mText, mScreenPosition, mSize, mTextPaletteIndex);
}

void HUDText::Self_ComputeSize(Point& outputSize) const
{
    if ((mTextFont == nullptr) || mText.empty())
        return;

    mTextFont->MeasureString(mText, mMaxSize, outputSize);
}

//////////////////////////////////////////////////////////////////////////

void HUDSprite::Self_ComputeSize(Point& outputSize) const
{
    outputSize.x = mSprite.mTextureRegion.mRectangle.w;
    outputSize.y = mSprite.mTextureRegion.mRectangle.h;
}

void HUDSprite::Self_DrawFrame(GuiDrawContext& guiContext)
{
    mSprite.mPosition.x = mScreenPosition.x * 1.0f;
    mSprite.mPosition.y = mScreenPosition.y * 1.0f;
    guiContext.DrawSprite(mSprite);
}

void HUDSprite::Self_UpdateFrame()
{
    if (mAnimationState.UpdateFrame(gTimeManager.mGameFrameDelta))
    {
        int spriteIndex = gGameMap.mStyleData.GetSpriteIndex(eSpriteType_Arrow, mAnimationState.GetSpriteIndex());
        gSpriteManager.GetSpriteTexture(GAMEOBJECT_ID_NULL, spriteIndex, 0, mSprite);
    }
}

//////////////////////////////////////////////////////////////////////////

void HUDWeaponPanel::SetWeapon(Weapon& weaponState, int killFrenzyTicks)
{
    if (weaponState.mIsUnlimited)
    {
        mCounter.SetText(cxx::va("%d", killFrenzyTicks / MISSION_TICKS_PER_SECOND)); // time left
    }
    else
    {
        mCounter.SetText(cxx::va("%02d", weaponState.mAmmunition));
    }
    mIsBlinkOff = weaponState.mIsUnlimited && ((killFrenzyTicks % 5) < 2); // 3 ticks on and 2 ticks off

    WeaponInfo* weaponInfo = weaponState.GetWeaponInfo();
    int spriteIndex = gGameMap.mStyleData.GetSpriteIndex(eSpriteType_Arrow, weaponInfo->mSpriteIndex);

    gSpriteManager.GetSpriteTexture(GAMEOBJECT_ID_NULL, spriteIndex, 0, mIcon.mSprite);

    const Point iconSize(mIcon.mSprite.mTextureRegion.mRectangle.w, mIcon.mSprite.mTextureRegion.mRectangle.h);
    mCounter.SetPosition(Point(iconSize.x - weaponInfo->mCounterOffset.x, iconSize.y - weaponInfo->mCounterOffset.y));
    SetSizeLimits(iconSize, iconSize);
}

void HUDWeaponPanel::DrawFrame(GuiDrawContext& guiContext)
{
    if (!mIsBlinkOff)
    {
        HUDPanel::DrawFrame(guiContext);
    }
}

void HUDWeaponPanel::Self_SetupHUD()
{
    mIcon.mSprite.mHeight = 0.0f;
    mIcon.mSprite.mScale = HUD_SPRITE_SCALE;
    mIcon.mSprite.mOriginMode = eSpriteOrigin_TopLeft;

    Font* counterFont = gFontManager.GetFont("SUB2.FON");
    debug_assert(counterFont);
    mCounter.SetTextFont(counterFont, FontRemap_Default);

    AttachPanel(&mIcon);
    AttachPanel(&mCounter);
}

//////////////////////////////////////////////////////////////////////////

void HUDBigFontMessage::SetMessageText(const std::string& messageText, int fontRemap)
{
    // one word per line, last line has the rest
    const int lastLine = CountOf(mLines) - 1;
    std::string text = messageText;
    for (int iline = 0; iline <= lastLine; ++iline)
    {
        const size_t lineLength = (iline == lastLine) ? text.length() : std::min(text.find(' '), text.length());
        mLines[iline].SetText(text.substr(0, lineLength));
        mLines[iline].SetTextRemap(fontRemap);
        mLines[iline].SetVisible(lineLength > 0);
        text.erase(0, lineLength + 1);
    }
}

void HUDBigFontMessage::Self_SetupHUD()
{
    SetAlignMode(HUDPanel::eHorzAlignMode_Center, HUDPanel::eVertAlignMode_Quarter);
    SetLayoutMode(HUDPanel::eLayoutMode_Vert);

    Font* bigFont = gFontManager.GetFont("BIG2.FON");
    debug_assert(bigFont);

    const Point lineSize(0, bigFont->GetLineHeight() + 1);
    for (HUDText& currLine: mLines)
    {
        currLine.SetTextFont(bigFont, FontRemap_Default);
        currLine.SetAlignMode(HUDPanel::eHorzAlignMode_Center, HUDPanel::eVertAlignMode_None);
        currLine.SetSizeLimits(lineSize, lineSize);
        AttachPanel(&currLine);
    }
}

//////////////////////////////////////////////////////////////////////////

static bool IsMissionMessageIcon(int iconID)
{
    return (iconID >= eSpriteID_Arrow_SpeechMessage) && (iconID <= eSpriteID_Arrow_MobileMessage);
}

void HUDMessageBox::SetMessageText(const std::string& messageText, int iconID)
{
    mMessageText = messageText;
    mIconID = iconID;

    const int spriteIndex = gGameMap.mStyleData.GetSpriteIndex(eSpriteType_Arrow, iconID);
    gSpriteManager.GetSpriteTexture(GAMEOBJECT_ID_NULL, spriteIndex, 0, mIcon.mSprite);
}

void HUDMessageBox::FitWidth(int maxWidth)
{
    mTextLines.SetText(mMessageText, maxWidth - mIcon.mSprite.mTextureRegion.mRectangle.w - mInnerSpacing);
}

void HUDMessageBox::Self_SetupHUD()
{
    SetAlignMode(HUDPanel::eHorzAlignMode_Left, HUDPanel::eVertAlignMode_Bottom);
    SetLayoutMode(HUDPanel::eLayoutMode_Horz);
    SetInnerSpacing(2);

    mIcon.mSprite.mHeight = 0.0f;
    mIcon.mSprite.mScale = HUD_SPRITE_SCALE;
    mIcon.mSprite.mOriginMode = eSpriteOrigin_TopLeft;
    mIcon.SetAlignMode(HUDPanel::eHorzAlignMode_None, HUDPanel::eVertAlignMode_Bottom);
    AttachPanel(&mIcon);

    Font* textFont = gFontManager.GetFont("SUB2.FON");
    debug_assert(textFont);
    mTextLines.SetTextFont(textFont, FontRemap_Default);
    mTextLines.SetAlignMode(HUDPanel::eHorzAlignMode_None, HUDPanel::eVertAlignMode_Bottom);
    AttachPanel(&mTextLines);
}

//////////////////////////////////////////////////////////////////////////

void HUDCarNamePanel::SetMessageText(const std::string& messageText)
{
    mMessageText.SetText(messageText);
}

void HUDCarNamePanel::Self_SetupHUD()
{
    SetAlignMode(HUDPanel::eHorzAlignMode_Center, HUDPanel::eVertAlignMode_None);

    Font* messageFont = gFontManager.GetFont("SUB2.FON");
    debug_assert(messageFont);
    mMessageText.SetTextFont(messageFont, FontRemap_Default);

    int spriteIndex = gGameMap.mStyleData.GetSpriteIndex(eSpriteType_Arrow, eSpriteID_Arrow_VehicleDisplay);
    gSpriteManager.GetSpriteTexture(GAMEOBJECT_ID_NULL, spriteIndex, 0, mSprite);

    mSprite.mHeight = 0.0f;
    mSprite.mScale = HUD_SPRITE_SCALE;
    mSprite.mOriginMode = eSpriteOrigin_TopLeft;

    AttachPanel(&mMessageText);
    mMessageText.SetAlignMode(HUDPanel::eHorzAlignMode_Center, HUDPanel::eVertAlignMode_None);
    mMessageText.SetPosition(Point(0, 6));
}

//////////////////////////////////////////////////////////////////////////

void HUDDistrictNamePanel::SetMessageText(const std::string& messageText)
{
    mMessageText.SetText(messageText);
}

void HUDDistrictNamePanel::Self_SetupHUD()
{
    SetAlignMode(HUDPanel::eHorzAlignMode_Center, HUDPanel::eVertAlignMode_None);

    mBgContainer.SetLayoutMode(HUDPanel::eLayoutMode_Horz);
    mBgContainer.AttachPanel(&mBgLeftPart);
    mBgContainer.AttachPanel(&mBgRightPart);
    AttachPanel(&mBgContainer);

    Font* messageFont = gFontManager.GetFont("STREET2.FON");
    debug_assert(messageFont);
    mMessageText.SetTextFont(messageFont, FontRemap_Default);
    AttachPanel(&mMessageText);
    mMessageText.SetAlignMode(HUDPanel::eHorzAlignMode_Center, HUDPanel::eVertAlignMode_None);
    mMessageText.SetPosition(Point(0, 4));

    // setup left part sprite
    int spriteIndex = gGameMap.mStyleData.GetSpriteIndex(eSpriteType_Arrow, eSpriteID_Arrow_AreaDisplayLeft);
    gSpriteManager.GetSpriteTexture(GAMEOBJECT_ID_NULL, spriteIndex, 0, mBgLeftPart.mSprite);
    mBgLeftPart.mSprite.mHeight = 0.0f;
    mBgLeftPart.mSprite.mScale = HUD_SPRITE_SCALE;
    mBgLeftPart.mSprite.mOriginMode = eSpriteOrigin_TopLeft;
    // setup right part sprite
    spriteIndex = gGameMap.mStyleData.GetSpriteIndex(eSpriteType_Arrow, eSpriteID_Arrow_AreaDisplayRight);
    gSpriteManager.GetSpriteTexture(GAMEOBJECT_ID_NULL, spriteIndex, 0, mBgRightPart.mSprite);
    mBgRightPart.mSprite.mHeight = 0.0f;
    mBgRightPart.mSprite.mScale = HUD_SPRITE_SCALE;
    mBgRightPart.mSprite.mOriginMode = eSpriteOrigin_TopLeft;
}

//////////////////////////////////////////////////////////////////////////

void HUDWantedLevelPanel::SetWantedLevel(int wantedLevel)
{
    debug_assert(mCurrWantedLevel <= GAME_MAX_WANTED_LEVEL);
    if (mCurrWantedLevel == wantedLevel)
        return;

    mCurrWantedLevel = wantedLevel;
    for (HUDSprite& currLevel: mLevels)
    {
        currLevel.SetVisible(wantedLevel-- > 0);
    }
}

void HUDWantedLevelPanel::Self_SetupHUD()
{
    SetLayoutMode(HUDPanel::eLayoutMode_Horz);
    SetAlignMode(HUDPanel::eHorzAlignMode_Center, HUDPanel::eVertAlignMode_None);

    for (HUDSprite& currLevel: mLevels)
    {
        currLevel.mSprite.mHeight = 0.0f;
        currLevel.mSprite.mScale = HUD_SPRITE_SCALE;
        currLevel.mSprite.mOriginMode = eSpriteOrigin_TopLeft;

        currLevel.mAnimationState.Clear();
        currLevel.mAnimationState.mAnimDesc.SetFrames(
            {
                eSpriteID_Arrow_WantedFrame1,
                eSpriteID_Arrow_WantedFrame2
            });
        currLevel.mAnimationState.PlayAnimation(eSpriteAnimLoop_FromStart);
        currLevel.SetVisible(false);
        // initial sprite
        gSpriteManager.GetSpriteTexture(GAMEOBJECT_ID_NULL, eSpriteID_Arrow_WantedFrame1, 0, currLevel.mSprite);
        AttachPanel(&currLevel);
    }
}

//////////////////////////////////////////////////////////////////////////

static const int ScoreDigitRollTicks = 8;

static char GetNextDigit(char digit)
{
    return (digit == '9') ? '0' : (digit + 1);
}

void HUDScoreCounter::SetScore(int score)
{
    mScoreDigits = cxx::va("%0*d", DigitsCount, score);
}

void HUDScoreCounter::Self_UpdateFrame()
{
    mTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mTicks.NextTick())
    {
        for (int idigit = 0; idigit < DigitsCount; ++idigit)
        {
            char& digit = mShownDigits[idigit];
            if ((digit == mScoreDigits[idigit]) && (mRollTicks[idigit] == 0))
                continue;

            if (++mRollTicks[idigit] == ScoreDigitRollTicks)
            {
                digit = GetNextDigit(digit);
                mRollTicks[idigit] = 0;
            }
        }
    }

    // hide zeros at the left, but not the last digit
    const size_t firstDigit = std::min(mShownDigits.find_first_not_of('0'), mShownDigits.length() - 1);
    mText = mShownDigits.substr(firstDigit);
}

void HUDScoreCounter::Self_DrawFrame(GuiDrawContext& guiContext)
{
    if (mTextFont == nullptr)
        return;

    const int digitWidth = mTextFont->GetMaxCharWidth();
    const int digitHeight = mTextFont->GetLineHeight();
    const int firstDigit = DigitsCount - (int) mText.length();

    // hidden zeros are at the left of panel, they can roll too
    Point position(mScreenPosition.x - (firstDigit * digitWidth), mScreenPosition.y);
    const Rect clipRect { position.x, position.y, DigitsCount * digitWidth, digitHeight };
    if (!guiContext.EnterChildClipArea(clipRect))
        return;

    for (int idigit = 0; idigit < DigitsCount; ++idigit)
    {
        // next digit is on the line above, both move down
        const char digit = mShownDigits[idigit];
        const std::string lines { GetNextDigit(digit), '\n', (idigit < firstDigit) ? ' ' : digit };
        const int rollOffset = (mRollTicks[idigit] * digitHeight) / ScoreDigitRollTicks;
        mTextFont->DrawString(guiContext, lines, Point(position.x, position.y + rollOffset - digitHeight), mTextPaletteIndex);
        position.x += digitWidth;
    }
    guiContext.LeaveChildClipArea();
}

//////////////////////////////////////////////////////////////////////////

void HUDScoresPanel::SetScores(int score, int lives, int multiplier)
{
    mScoreCounter.SetScore(score);

    if (lives != mCurrLives)
    {
        mCurrLives = lives;
        mLivesCounter.SetText(cxx::va(":%d", lives));
    }

    if (multiplier != mCurrMultiplier)
    {
        mCurrMultiplier = multiplier;
        mMultiplierCounter.SetText(cxx::va(":%d", multiplier));
    }
}

void HUDScoresPanel::DrawFrame(GuiDrawContext& guiContext)
{
    // lives and multiplier cover digits that roll in
    mScoreCounter.DrawFrame(guiContext);
    mSmallInfoContainer.DrawFrame(guiContext);
}

void HUDScoresPanel::Self_SetupHUD()
{
    Font* fontLives = gFontManager.GetFont("MISSMUL2.FON");
    debug_assert(fontLives);
    if (fontLives)
    {
        fontLives->SetFontBaseCharCode('0');
    }
    mLivesCounter.SetTextFont(fontLives, FontRemap_Green);
    mSmallInfoContainer.AttachPanel(&mLivesCounter);

    Font* fontMultiplier = gFontManager.GetFont("MISSMUL2.FON");
    debug_assert(fontMultiplier);
    if (fontMultiplier)
    {
        fontMultiplier->SetFontBaseCharCode('0');
    }
    mMultiplierCounter.SetTextFont(fontMultiplier, FontRemap_Default);
    mSmallInfoContainer.AttachPanel(&mMultiplierCounter);

    mSmallInfoContainer.SetLayoutMode(HUDPanel::eLayoutMode_Vert);
    mSmallInfoContainer.SetAlignMode(HUDPanel::eHorzAlignMode_Left, HUDPanel::eVertAlignMode_Top);
    AttachPanel(&mSmallInfoContainer);

    Font* fontScore = gFontManager.GetFont("SCORE2.FON");
    debug_assert(fontScore);
    if (fontScore)
    {
        fontScore->SetFontBaseCharCode('0');
    }
    mScoreCounter.SetTextFont(fontScore, FontRemap_Default);
    AttachPanel(&mScoreCounter);
    SetLayoutMode(HUDPanel::eLayoutMode_Horz);
}

//////////////////////////////////////////////////////////////////////////

void HUDBonusPanel::SetBonus(bool hasJailCard, int armorCount, bool isSpeedUp)
{
    if ((mCurrArmorAmount == 0) || (mCurrArmorAmount != armorCount))
    {
        mArmorCounter.SetText(cxx::va("%d", armorCount));
        mCurrArmorAmount = armorCount;
    }

    mKeyIcon.SetVisible(hasJailCard);
    mArmorIcon.SetVisible(mCurrArmorAmount > 0);
    mSpeedIcon.SetVisible(isSpeedUp);
}

void HUDBonusPanel::Self_SetupHUD()
{
    SetLayoutMode(HUDPanel::eLayoutMode_Horz);
    SetInnerSpacing(1);
    SetupIcon(mKeyIcon, eSpriteID_Arrow_BonusKeyFrame1, eSpriteID_Arrow_BonusKeyFrame2);
    SetupIcon(mArmorIcon, eSpriteID_Arrow_BonusArmorFrame1, eSpriteID_Arrow_BonusArmorFrame2);
    SetupIcon(mSpeedIcon, eSpriteID_Arrow_BonusSpeedFrame1, eSpriteID_Arrow_BonusSpeedFrame2);

    Font* font = gFontManager.GetFont("SUB2.FON");
    debug_assert(font);
    mArmorCounter.SetTextFont(font, FontRemap_Red);

    // counter hangs over the corner of icon
    const Point iconSize(mArmorIcon.mSprite.mTextureRegion.mRectangle.w, mArmorIcon.mSprite.mTextureRegion.mRectangle.h);
    mArmorCounter.SetPosition(Point(iconSize.x - 10, iconSize.y - 10));
    mArmorIcon.SetSizeLimits(iconSize, iconSize);
    mArmorIcon.AttachPanel(&mArmorCounter);
}

void HUDBonusPanel::SetupIcon(HUDSprite& icon, int frame1, int frame2)
{
    icon.mSprite.mHeight = 0.0f;
    icon.mSprite.mScale = HUD_SPRITE_SCALE;
    icon.mSprite.mOriginMode = eSpriteOrigin_TopLeft;

    // one frame for each game tick, second sprite shows longer
    icon.mAnimationState.Clear();
    icon.mAnimationState.mAnimDesc.SetFrames({ frame2, frame2, frame2, frame1, frame1 });
    icon.mAnimationState.mAnimDesc.mFrameRate = GTA_TICKS_PER_SECOND;
    icon.mAnimationState.PlayAnimation(eSpriteAnimLoop_FromStart);
    AttachPanel(&icon);

    // setup sprite
    const int spriteIndex = gGameMap.mStyleData.GetSpriteIndex(eSpriteType_Arrow, icon.mAnimationState.GetSpriteIndex());
    gSpriteManager.GetSpriteTexture(GAMEOBJECT_ID_NULL, spriteIndex, 0, icon.mSprite);
}

//////////////////////////////////////////////////////////////////////////

void HUDPausePanel::ShowPause(bool isPaused)
{
    SetVisible(isPaused);
    mProgress = eProgress_TargetScore;
    mProgressTime = 0.0f;
    UpdateProgressText();
}

void HUDPausePanel::Self_SetupHUD()
{
    SetAlignMode(HUDPanel::eHorzAlignMode_Center, HUDPanel::eVertAlignMode_Center);
    SetLayoutMode(HUDPanel::eLayoutMode_Vert);

    Font* textFont = gFontManager.GetFont("SUB2.FON");
    debug_assert(textFont);
    SetInnerSpacing(textFont->GetLineHeight() + 2); // empty line between texts

    for (HUDText* currText: { &mPauseText, &mProgressText })
    {
        currText->SetTextFont(textFont, FontRemap_Default);
        currText->SetAlignMode(HUDPanel::eHorzAlignMode_Center, HUDPanel::eVertAlignMode_None);
        AttachPanel(currText);
    }
    mPauseText.SetText(gGameTexts.GetText("paused"));
}

void HUDPausePanel::Self_UpdateFrame()
{
    static const float ProgressTextDuration = 40.0f / GTA_TICKS_PER_SECOND; // seconds

    mProgressTime += gTimeManager.mSystemFrameDelta;
    if (mProgressTime >= ProgressTextDuration)
    {
        mProgressTime = 0.0f;
        mProgress = (mProgress + 1) % eProgress_COUNT;
        UpdateProgressText();
    }
}

void HUDPausePanel::UpdateProgressText()
{
    const GameMission& mission = gCarnageGame.GetGameMission();
    switch (mProgress)
    {
        case eProgress_TargetScore:
            mProgressText.SetText(gGameTexts.GetText("target_score") + cxx::va(" %d", mission.GetTargetScore()));
        break;
        case eProgress_Missions:
            mProgressText.SetText(gGameTexts.GetText("missions-comp") + cxx::va(" %d/%d",
                mission.GetPassedMissionsCount(eMissionObjectType_MissionCounter), mission.GetTotalMissionsCount()));
        break;
        case eProgress_SecretMissions:
            mProgressText.SetText(gGameTexts.GetText("secrets_found") + cxx::va(" %d/%d",
                mission.GetPassedMissionsCount(eMissionObjectType_SecretMissionCounter), mission.GetTotalSecretMissionsCount()));
        break;
    }
}

//////////////////////////////////////////////////////////////////////////

void HUDQuitPanel::Self_SetupHUD()
{
    SetAlignMode(HUDPanel::eHorzAlignMode_Center, HUDPanel::eVertAlignMode_Center);
    SetLayoutMode(HUDPanel::eLayoutMode_Vert);
    SetInnerSpacing(1);

    Font* textFont = gFontManager.GetFont("SUB2.FON");
    for (HUDText* currText: { &mQuestionText, &mConfirmText, &mCancelText })
    {
        currText->SetTextFont(textFont, FontRemap_Default);
        currText->SetAlignMode(HUDPanel::eHorzAlignMode_Center, HUDPanel::eVertAlignMode_None);
        AttachPanel(currText);
    }
    mQuestionText.SetText(gGameTexts.GetText("quit1"));
    mConfirmText.SetText(gGameTexts.GetText("quit2"));
    mCancelText.SetText(gGameTexts.GetText("quit3"));
}

//////////////////////////////////////////////////////////////////////////

static const float TimedTextSecond = MISSION_TICKS_PER_SECOND / GTA_TICKS_PER_SECOND;

bool HUDPagerMessage::AddText(const std::string& messageText)
{
    PagerText newText;
    newText.mText = cxx::upper_string(messageText); // font has no small letters
    PagerText* currentText = GetCurrentText();
    if (currentText && !currentText->IsTimed())
    {
        if (currentText->mText.find(newText.mText) != std::string::npos)
            return false;

        currentText->mText += ' ' + newText.mText;
        return true;
    }
    AddText(newText);
    return true;
}

void HUDPagerMessage::AddTimedText(const std::string& messageText, int seconds)
{
    PagerText newText;
    newText.mText = cxx::upper_string(messageText);
    newText.mTimeLeft = seconds * TimedTextSecond;
    AddText(newText);
}

void HUDPagerMessage::AddText(const PagerText& pagerText)
{
    if (mTexts.empty())
    {
        mLastText.clear();
    }
    mTexts.push_back(pagerText);
    SetVisible(true);
    UpdateTextScroll(0.0f);
}

void HUDPagerMessage::RemoveTimedText(const std::string& messageText)
{
    const std::string upperText = cxx::upper_string(messageText);
    cxx::erase_elements_if(mTexts, [&upperText](const PagerText& pagerText) { return pagerText.IsTimed() && (pagerText.mText == upperText); });
    SetVisible(!mTexts.empty());
}

void HUDPagerMessage::ClearTexts()
{
    mTexts.clear();
    mLastText.clear();
    SetVisible(false);
}

void HUDPagerMessage::RepeatLastText()
{
    if (!mLastText.empty())
    {
        PagerText lastText;
        lastText.mText.swap(mLastText);
        mTexts.insert(mTexts.begin(), lastText);
        SetVisible(true);
    }
    if (PagerText* currentText = GetCurrentText())
    {
        currentText->mScrollPosition = 0.0f;
    }
}

bool HUDPagerMessage::HasTimedText() const
{
    for (const PagerText& currText: mTexts)
    {
        if (currText.IsTimed())
            return true;
    }
    return false;
}

HUDPagerMessage::PagerText* HUDPagerMessage::GetCurrentText()
{
    for (PagerText& currText: mTexts)
    {
        if (!currText.IsTimed())
            return &currText;
    }
    return mTexts.empty() ? nullptr : &mTexts.front();
}

void HUDPagerMessage::Self_SetupHUD()
{
    int spriteIndex = gGameMap.mStyleData.GetSpriteIndex(eSpriteType_Arrow, eSpriteID_Arrow_Pager);
    gSpriteManager.GetSpriteTexture(GAMEOBJECT_ID_NULL, spriteIndex, 0, mBackground.mSprite);

    mBackground.mSprite.mHeight = 0.0f;
    mBackground.mSprite.mScale = HUD_SPRITE_SCALE;
    mBackground.mSprite.mOriginMode = eSpriteOrigin_TopLeft;

    AttachPanel(&mBackground);

    spriteIndex = gGameMap.mStyleData.GetSpriteIndex(eSpriteType_Arrow, eSpriteID_Arrow_PagerFlash);
    gSpriteManager.GetSpriteTexture(GAMEOBJECT_ID_NULL, spriteIndex, 0, mFlash.mSprite);

    mFlash.mSprite.mHeight = 0.0f;
    mFlash.mSprite.mScale = HUD_SPRITE_SCALE;
    mFlash.mSprite.mOriginMode = eSpriteOrigin_TopLeft;
    mFlash.SetAlignMode(HUDPanel::eHorzAlignMode_None, HUDPanel::eVertAlignMode_Bottom);
    mFlash.SetPosition(Point(22, 0));
    AttachPanel(&mFlash);

    mMessageContainer.SetPosition(Point(22, 12));
    mMessageContainer.SetSizeLimits(Point(116, 20), Point(116, 20));
    mMessageContainer.SetClipChildren(true);
    AttachPanel(&mMessageContainer);

    Font* messageFont = gFontManager.GetFont("PAGER2.FON");
    debug_assert(messageFont);
    mMessageText.SetTextFont(messageFont, FontRemap_Default);
    mMessageContainer.AttachPanel(&mMessageText);
}

void HUDPagerMessage::Self_UpdateFrame()
{
    UpdatePagerFlash(gTimeManager.mGameFrameDelta);
    UpdateTimedTexts(gTimeManager.mGameFrameDelta);
    UpdateTextScroll(gTimeManager.mGameFrameDelta);
}

void HUDPagerMessage::UpdateTimedTexts(float dt)
{
    for (PagerText& currText: mTexts)
    {
        if (currText.IsTimed() && (currText.mTimeLeft <= dt))
        {
            currText.mText += '0'; // now it is usual text and scrolls out
        }
        currText.mTimeLeft -= dt;
    }
}

void HUDPagerMessage::UpdateTextScroll(float dt)
{
    const float textScrollSpeed = gCvarTextSpeed.mValue * GTA_TICKS_PER_SECOND; // pixels per second

    PagerText* currentText = GetCurrentText();
    currentText->mScrollPosition += dt * textScrollSpeed;

    std::string shownText = currentText->mText;
    if (currentText->IsTimed())
    {
        shownText += std::to_string((int) std::ceil(currentText->mTimeLeft / TimedTextSecond));
    }
    mMessageText.SetText(shownText);
    ComputeSize();
    if (currentText->IsTimed())
    {
        currentText->mScrollPosition = std::min(currentText->mScrollPosition, mMessageText.mSize.x + (mMessageContainer.mMaxSize.x / 2.0f));
    }
    mMessageText.SetPosition(Point(mMessageContainer.mMaxSize.x - (int) currentText->mScrollPosition, 0));

    if (currentText->mScrollPosition > (mMessageText.mSize.x + mMessageContainer.mSize.x))
    {
        mLastText = currentText->mText;
        mTexts.erase(mTexts.begin() + (currentText - &mTexts.front()));
        SetVisible(!mTexts.empty());
    }
}

void HUDPagerMessage::UpdatePagerFlash(float dt)
{
    static const float PagerFlashStateChangeTime = 5.0f / GTA_TICKS_PER_SECOND; // seconds
    mFlashTimeDelta += dt;
    if (mFlashTimeDelta > PagerFlashStateChangeTime)
    {
        mFlashTimeDelta = 0.0f;
        mFlash.SetVisible(!mFlash.IsVisible());
    }
}

//////////////////////////////////////////////////////////////////////////

void HUD::InitHUD(HumanPlayer* humanPlayer)
{
    mHumanPlayer = humanPlayer;
    debug_assert(mHumanPlayer);

    // setup hud panels
    mTopLeftContainer.SetAlignMode(HUDPanel::eHorzAlignMode_Left, HUDPanel::eVertAlignMode_Top);
    mTopLeftContainer.SetLayoutMode(HUDPanel::eLayoutMode_Vert);
    mTopLeftContainer.SetInnerSpacing(1);
    mTopLeftContainer.AttachPanel(&mPagerPanel);
    mTopLeftContainer.AttachPanel(&mWeaponPanel);
    mTopLeftContainer.AttachPanel(&mBonusPanel);
    for (HUDText& currTimer: mMissionTimers)
    {
        currTimer.SetTextFont(gFontManager.GetFont("SUB2.FON"), FontRemap_Default);
        currTimer.SetVisible(false);
        mTopLeftContainer.AttachPanel(&currTimer);
    }

    mTopMiddleContainer.SetAlignMode(HUDPanel::eHorzAlignMode_Center, HUDPanel::eVertAlignMode_Top);
    mTopMiddleContainer.SetLayoutMode(HUDPanel::eLayoutMode_Vert);
    mTopMiddleContainer.SetInnerSpacing(2);
    mTopMiddleContainer.AttachPanel(&mWantedLevelPanel);
    mTopMiddleContainer.AttachPanel(&mDistrictNamePanel);
    mTopMiddleContainer.AttachPanel(&mCarNamePanel);
    mPickupText.SetTextFont(gFontManager.GetFont("SUB2.FON"), FontRemap_Red);
    mPickupText.SetAlignMode(HUDPanel::eHorzAlignMode_Center, HUDPanel::eVertAlignMode_None);
    mTopMiddleContainer.AttachPanel(&mPickupText);

    mTopRightContainer.SetAlignMode(HUDPanel::eHorzAlignMode_Right, HUDPanel::eVertAlignMode_Top);
    mTopRightContainer.AttachPanel(&mScoresPanel);

    mPanelsContainer.AttachPanel(&mTopLeftContainer);
    mPanelsContainer.AttachPanel(&mTopMiddleContainer);
    mPanelsContainer.AttachPanel(&mTopRightContainer);
    mPanelsContainer.AttachPanel(&mBigFontMessage);
    mPanelsContainer.AttachPanel(&mMessageBox);
    mPanelsContainer.AttachPanel(&mPausePanel);
    mPanelsContainer.AttachPanel(&mQuitPanel);

    mPanelsContainer.SetupHUD();

    mPagerPanel.SetVisible(false);
    mBigFontMessage.SetVisible(false);
    mMessageBox.SetVisible(false);
    mPausePanel.SetVisible(false);
    mQuitPanel.SetVisible(false);
    mCarNamePanel.SetVisible(false);
    mPickupText.SetVisible(false);
    mDistrictNamePanel.SetVisible(false);
    mWantedLevelPanel.SetVisible(false);
    gGuiManager.AttachScreen(this);

    mScorePointsFont = gFontManager.GetFont("EXPSCOR2.FON");
    debug_assert(mScorePointsFont);
    if (mScorePointsFont)
    {
        mScorePointsFont->SetFontBaseCharCode('0');
    }

    // force update
    UpdateScreen();
}

void HUD::DeinitHUD()
{
    mAutoHidePanels.clear();
    mWaitingMessageText.clear();
    mScorePointsTexts.clear();
    gGuiManager.DetachScreen(this);
}

bool HUD::PushPagerMessage(const std::string& messageText)
{
    return mPagerPanel.AddText(messageText);
}

void HUD::PushArrestMessage(const std::string& messageText)
{
    PushMessage(messageText, eSpriteID_Arrow_ArrestMessage);
}

void HUD::PushHelpMessage(const std::string& textID)
{
    PushMessage(gGameTexts.GetText(textID), eSpriteID_Arrow_HelpMessage);
}

void HUD::PushKillFrenzyMessage(const std::string& textID)
{
    PushMessage(gGameTexts.GetText(textID), eSpriteID_Arrow_KillFrenzy);
}

void HUD::PushMissionMessage(const std::string& messageText, int iconID)
{
    if (mMessageBox.IsVisible() && IsMissionMessageIcon(mMessageBox.GetIconID()))
    {
        PushMessage(messageText, iconID);
        return;
    }
    ShowMessage(messageText, iconID);
}

void HUD::RepeatMissionMessage()
{
    if (!mMissionMessageText.empty())
    {
        PushMissionMessage(mMissionMessageText, mMissionMessageIconID);
    }
}

void HUD::RepeatPagerMessage()
{
    mPagerPanel.RepeatLastText();
}

void HUD::PushTimedPagerMessage(const std::string& messageText, int seconds)
{
    mPagerPanel.AddTimedText(messageText, seconds);
}

void HUD::CancelTimedPagerMessage(const std::string& messageText)
{
    mPagerPanel.RemoveTimedText(messageText);
}

void HUD::ClearMissionMessages()
{
    if (IsMissionMessageIcon(mMessageBox.GetIconID()))
    {
        mMessageBox.SetVisible(false);
    }
    if (IsMissionMessageIcon(mWaitingMessageIconID))
    {
        mWaitingMessageText.clear();
    }
    mPagerPanel.ClearTexts();
}

void HUD::PushMessage(const std::string& messageText, int iconID)
{
    mWaitingMessageText = messageText;
    mWaitingMessageIconID = iconID;
    ShowWaitingMessage();
}

void HUD::ShowMessage(const std::string& messageText, int iconID)
{
    if (IsMissionMessageIcon(iconID))
    {
        mMissionMessageText = messageText;
        mMissionMessageIconID = iconID;
    }
    mMessageBox.SetMessageText(messageText, iconID);
    // each step of text speed halves time of message
    const float showTicks = (messageText.length() + 25) * 2.0f / (1 << (gCvarTextSpeed.mValue - 1));
    ShowAutoHidePanel(&mMessageBox, showTicks / GTA_TICKS_PER_SECOND);
}

void HUD::ShowWaitingMessage()
{
    if (mWaitingMessageText.empty() || mMessageBox.IsVisible())
        return;

    ShowMessage(mWaitingMessageText, mWaitingMessageIconID);
    mWaitingMessageText.clear();
}

void HUD::ShowBigFontMessage(eHUDBigFontMessage messageType)
{
    // todo: move this elsewhere
    static const std::string messageIDs[] =
    {
        "2500", // MissionComplete
        "2501", // MissionFailed
        "2503", // KillFrenzy
        "2504", // FrenzyFailed
        "2505", // ExtraLifeBonus
        "8787", // Gouranga
        "4000", // YouGotIt
        "4001", // FrenzyPassed
        "4002", // BonusLost
        "4003", // Busted
        "4004", // Wasted
        "4005", // GoGoGo
    };

    // these messages cannot replace other ones
    const bool isLowPriority = (messageType == eHUDBigFontMessage_Wasted) || (messageType == eHUDBigFontMessage_Busted);
    if (isLowPriority && mBigFontMessage.IsVisible())
        return;

    if (messageType < CountOf(messageIDs))
    {
        ShowBigFontMessage(gGameTexts.GetText(messageIDs[messageType]), FontRemap_Default);
    }
    else
    {
        debug_assert(false);
    }
}

void HUD::ShowBigFontMessage(const std::string& messageText, int fontRemap)
{
    mBigFontMessage.SetMessageText(messageText, fontRemap);
    ShowAutoHidePanel(&mBigFontMessage, (5 * messageText.length()) / GTA_TICKS_PER_SECOND);
}

void HUD::UpdateMissionTimers()
{
    for (int itimer = 0; itimer < eMissionTimer_COUNT; ++itimer)
    {
        const int ticks = mHumanPlayer->GetMissionTimerTicks((eMissionTimer) itimer);
        mMissionTimers[itimer].SetVisible(ticks >= 0);
        mMissionTimers[itimer].SetText(cxx::va("%d", ticks / MISSION_TICKS_PER_SECOND));
    }
}

void HUD::ShowCarNameMessage(eVehicleModel carModel)
{
    debug_assert(carModel < eVehicle_COUNT);

    std::string textID = cxx::va("car%d", carModel);
    if (!gGameTexts.HasText(textID)) // helicopter has no name
        return;

    const std::string& messageText = gGameTexts.GetText(textID);
    mCarNamePanel.SetMessageText(messageText);
    ShowAutoHidePanel(&mCarNamePanel, gGameParams.mHudCarNameShowDuration);
}

void HUD::ShowPickupMessage(const char* textID)
{
    mPickupText.SetText(gGameTexts.GetText(textID));
    ShowAutoHidePanel(&mPickupText, 45 / GTA_TICKS_PER_SECOND);
}

void HUD::ShowDistrictNameMessage(int districtIndex, const std::string& districtSide)
{
    if (districtIndex == -1)
    {
        mDistrictNamePanel.SetVisible(false);
        return;
    }

    std::string textID = cxx::va("%03darea%03d", gGameMap.mStyleFileNumber, districtIndex);
    std::string messageText = gGameTexts.GetText(textID);
    if (!districtSide.empty())
    {
        messageText = gGameTexts.GetText(districtSide) + " " + messageText;
    }
    mDistrictNamePanel.SetMessageText(messageText);
    ShowAutoHidePanel(&mDistrictNamePanel, gGameParams.mHudDistrictNameShowDuration);
}

void HUD::UpdateScreen()
{
    Pedestrian* character = mHumanPlayer->mCharacter;

    // update weapon info
    if (character->mCurrentWeapon == eWeapon_Fists)
    {
        mWeaponPanel.SetVisible(false);
    }
    else
    {
        mWeaponPanel.SetWeapon(character->mWeapons[character->mCurrentWeapon], mHumanPlayer->GetKillFrenzyTicks());
        mWeaponPanel.SetVisible(true);
    }

    // update wanted level
    int currentWantedLevel = mHumanPlayer->GetWantedLevel();
    mWantedLevelPanel.SetWantedLevel(currentWantedLevel);
    if (currentWantedLevel == 0)
    {
        mWantedLevelPanel.SetVisible(false);
    }
    else
    {
        mWantedLevelPanel.SetVisible(true);
    }

    // update scores
    mScoresPanel.SetScores(mHumanPlayer->GetScore(), mHumanPlayer->GetLives(), mHumanPlayer->GetScoreMultiplier());

    mBonusPanel.SetBonus(mHumanPlayer->HasJailCard(), character->mArmorHitPoints, character->IsSpeedUp());

    UpdateMissionTimers();

    TickAutoHidePanels();
    ShowWaitingMessage();

    mArrowTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mArrowTicks.NextTick())
    {
        for (HUDArrow& currArrow: mArrows)
        {
            UpdateArrow(currArrow);
        }
    }

    int scorePointsGrow = 0;
    while (!mScorePointsTexts.empty() && !GetScorePointsGrow(mScorePointsTexts.front().mShowTime, scorePointsGrow))
    {
        mScorePointsTexts.pop_front();
    }

    mPanelsContainer.UpdateFrame();
}

void HUD::DrawScreen(GuiDrawContext& context)
{
    const Point viewportSize 
    {
        context.GetScreenSizex(),
        context.GetScreenSizey()
    };

    mMessageBox.FitWidth(viewportSize.x);
    mPanelsContainer.SetPosition(Point(0, 0));
    mPanelsContainer.SetSizeLimits(viewportSize, viewportSize);
    mPanelsContainer.ComputeSize();
    mPanelsContainer.ComputePosition();
    mPanelsContainer.DrawFrame(context);

    DrawScorePoints(context);

    DrawArrow(context, mArrows[eHUDArrow_Mission], GetPlayerFontRemap());
    DrawArrow(context, mArrows[eHUDArrow_Red], FontRemap_Red2);

    if (gGameMap.IsUnderRoof(GetPlayerPosition()))
    {
        DrawArrow(context, GetPlayerPosition(), GetPlayerOrientation(), GetPlayerFontRemap());
    }
}

void HUD::ShowScorePoints(int points, const glm::vec3& position)
{
    static const int MaxScorePointsTexts = 32;
    if ((int) mScorePointsTexts.size() == MaxScorePointsTexts)
    {
        mScorePointsTexts.pop_front();
    }
    mScorePointsTexts.emplace_back();
    ScorePointsText& scorePointsText = mScorePointsTexts.back();
    scorePointsText.mText = cxx::va("%d", points);
    scorePointsText.mPosition = position;
    scorePointsText.mShowTime = gTimeManager.mGameTime;
}

int HUD::GetPlayerFontRemap() const
{
    static const int PlayerFontRemaps[GAME_MAX_PLAYERS] = { FontRemap_Yellow, FontRemap_Green, FontRemap_Red2, FontRemap_Blue };

    const int playerIndex = std::max(gCarnageGame.GetHumanPlayerIndex(mHumanPlayer->mCharacter), 0);
    return PlayerFontRemaps[playerIndex];
}

void HUD::ShowArrow(eHUDArrow arrowType, const glm::vec3& targetPosition)
{
    mArrows[arrowType] = HUDArrow();
    mArrows[arrowType].mIsVisible = true;
    mArrows[arrowType].mTargetPosition = targetPosition;
    if (arrowType == eHUDArrow_Red)
    {
        mArrows[arrowType].mTargetDistance = 38; // does not cover mission arrow
    }
}

void HUD::ShowArrow(eHUDArrow arrowType, const GameObject* targetObject)
{
    ShowArrow(arrowType, targetObject->mTransform.mPosition);
    mArrows[arrowType].mTargetObjectID = targetObject->mObjectID;
}

void HUD::HideArrow(eHUDArrow arrowType)
{
    mArrows[arrowType].mIsVisible = false;
}

bool HUD::GetArrowTarget(const HUDArrow& arrow, glm::vec3& targetPosition) const
{
    if (!arrow.mIsVisible)
        return false;

    targetPosition = arrow.mTargetPosition;
    if (arrow.mTargetObjectID == GAMEOBJECT_ID_NULL)
        return true;

    const GameObject* targetObject = gGameObjectsManager.GetGameObjectByID(arrow.mTargetObjectID);
    if ((targetObject == nullptr) || (targetObject == mHumanPlayer->mCharacter->mCurrentCar))
        return false;

    targetPosition = targetObject->mTransformSmooth.mPosition;
    return true;
}

glm::vec3 HUD::GetPlayerPosition() const
{
    const Pedestrian* character = mHumanPlayer->mCharacter;
    return character->mCurrentCar ? character->mCurrentCar->mTransformSmooth.mPosition : character->mTransformSmooth.mPosition;
}

cxx::angle_t HUD::GetPlayerOrientation() const
{
    const Pedestrian* character = mHumanPlayer->mCharacter;
    return character->mCurrentCar ? character->mCurrentCar->mTransformSmooth.mOrientation : character->mTransformSmooth.mOrientation;
}

int HUD::GetArrowBaseDistance(const HUDArrow& arrow) const
{
    // height of camera above the top of the map
    const float cameraHeight = Convert::MetersToMapUnits(mHumanPlayer->mViewCamera.mPosition.y) - MAP_LAYERS_COUNT;
    return arrow.mTargetDistance + std::max((int) (cameraHeight * PIXELS_PER_MAP_UNIT), 0) / 4;
}

void HUD::UpdateArrow(HUDArrow& arrow)
{
    static const int MoveStep = 8; // pixels

    glm::vec3 targetPosition;
    if (!GetArrowTarget(arrow, targetPosition))
        return;

    if (!mHumanPlayer->mViewCamera.mOnScreenMapArea.contains(glm::vec2(targetPosition.x, targetPosition.z)))
    {
        arrow.mMoveDistance = std::max(arrow.mMoveDistance - MoveStep, 0);
        return;
    }

    const glm::vec3 offset = glm::abs(targetPosition - GetPlayerPosition());
    const int targetDistance = std::max(Convert::MetersToPixels(std::max(offset.x, offset.z)) - arrow.mTargetDistance, 0);
    const int baseDistance = GetArrowBaseDistance(arrow);
    if (arrow.mMoveDistance + baseDistance < targetDistance - arrow.mTargetDistance)
    {
        arrow.mMoveDistance += MoveStep;
    }
    else
    {
        arrow.mMoveDistance = targetDistance - baseDistance;
    }
}

void HUD::DrawArrow(GuiDrawContext& guiContext, const HUDArrow& arrow, int fontRemap)
{
    glm::vec3 targetPosition;
    if (!GetArrowTarget(arrow, targetPosition))
        return;

    const glm::vec3 playerPosition = GetPlayerPosition();
    const cxx::angle_t arrowAngle = cxx::angle_t::from_radians(std::atan2(targetPosition.z - playerPosition.z, targetPosition.x - playerPosition.x));
    const float distance = Convert::PixelsToMeters(GetArrowBaseDistance(arrow) + arrow.mMoveDistance);
    const glm::vec3 arrowPosition = playerPosition + glm::vec3(std::cos(arrowAngle.to_radians()), 0.0f, std::sin(arrowAngle.to_radians())) * distance;

    DrawArrow(guiContext, arrowPosition, arrowAngle, fontRemap);
}

void HUD::DrawArrow(GuiDrawContext& guiContext, const glm::vec3& position, cxx::angle_t angle, int fontRemap)
{
    glm::vec2 screenPosition;
    if (!mHumanPlayer->mViewCamera.ProjectPointToScreen(position, screenPosition))
        return;

    Sprite2D arrowSprite;
    gSpriteManager.GetSpriteTexture(GAMEOBJECT_ID_NULL, eSpriteID_Arrow_Pointer, 0, arrowSprite);
    arrowSprite.mPaletteIndex = gGameMap.mStyleData.GetFontPaletteIndex(fontRemap);
    arrowSprite.mScale = HUD_SPRITE_SCALE;
    arrowSprite.mDrawOrder = eSpriteDrawOrder_HUD_Arrow;
    arrowSprite.mTranslucent = true;
    arrowSprite.mRotateAngle = angle + cxx::angle_t::from_degrees(SPRITE_ZERO_ANGLE);
    arrowSprite.mPosition = guiContext.ScreenToVirtualPoint(screenPosition);
    guiContext.DrawSprite(arrowSprite);
}

void HUD::DrawScorePoints(GuiDrawContext& guiContext)
{
    if (mScorePointsFont == nullptr)
        return;

    const int paletteIndex = gGameMap.mStyleData.GetFontPaletteIndex(GetPlayerFontRemap());

    for (const ScorePointsText& scorePointsText: mScorePointsTexts)
    {
        int grow = 0;
        if (!GetScorePointsGrow(scorePointsText.mShowTime, grow))
            continue;

        glm::vec2 screenPosition;
        if (!mHumanPlayer->mViewCamera.ProjectPointToScreen(scorePointsText.mPosition, screenPosition))
            continue;

        const glm::vec2 centerPosition = guiContext.ScreenToVirtualPoint(screenPosition);
        mScorePointsFont->DrawExplodingString(guiContext, scorePointsText.mText, Point((int) centerPosition.x, (int) centerPosition.y), grow, paletteIndex);
    }
}

bool HUD::GetScorePointsGrow(float showTime, int& grow) const
{
    static const int StillTicks = 4; // text keeps its size for this time
    static const int GrowStep = 6; // then text grows by this on each tick, pixels
    static const int MaxGrow = 99; // text goes away when it grows more than this, pixels

    const int ticks = (int) ((gTimeManager.mGameTime - showTime) * GTA_TICKS_PER_SECOND);
    grow = std::max(ticks - StillTicks, 0) * GrowStep;
    return (grow <= MaxGrow);
}

void HUD::ShowAutoHidePanel(HUDPanel* panel, float showDuration)
{
    debug_assert(panel);
    panel->SetVisible(true);

    // check if already in list
    for (AutoHidePanel& currElement: mAutoHidePanels)
    {
        if (currElement.mPointer == panel)
        {
            currElement.mShowTime = gTimeManager.mGameTime;
            currElement.mShowDuration = showDuration;
            return;
        }
    }
    // add new entry
    mAutoHidePanels.emplace_back();
    AutoHidePanel& currElements = mAutoHidePanels.back();
    currElements.mPointer = panel;
    currElements.mShowTime = gTimeManager.mGameTime;
    currElements.mShowDuration = showDuration;
}

void HUD::TickAutoHidePanels()
{
    for (auto panels_iterator = mAutoHidePanels.begin(); panels_iterator != mAutoHidePanels.end(); )
    {
        AutoHidePanel& currElement = *panels_iterator;

        bool removeFromList = false;
        // process show timeout
        if (currElement.mPointer->IsVisible())
        {
            float showTimeEnd = (currElement.mShowTime + currElement.mShowDuration);
            if (gTimeManager.mGameTime > showTimeEnd)
            {
                currElement.mPointer->SetVisible(false);
                removeFromList = true;
            }
        }
        else
        {
            removeFromList = true;
        }

        if (removeFromList)
        {
            panels_iterator = mAutoHidePanels.erase(panels_iterator);
            continue;
        }

        ++panels_iterator;
    }
}
