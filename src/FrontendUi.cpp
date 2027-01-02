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
#include "cvars.h"

static const int TextSpeedsCount = 3;

//////////////////////////////////////////////////////////////////////////

void FrontendUi::AnimationState::Setup(float fps, int framesCount)
{
    cxx_assert(fps > 0.0f);
    cxx_assert(framesCount > 0);

    mFramesCount = framesCount;
    mFrame = 0;
    mTimeSinceLastFrame = 0.0f;
    mFrameDuration = 1.0f / fps;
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
    if (inputEvent.HasPressed(eKeycode_ESCAPE))
    {
        eFrontendMenuPage pageId {};
        if (GetPrevMenuPage(pageId))
        {
            inputEvent.SetConsumed();
            PlayFrontendSfx(SfxFrontend_Back);
            frontend.ChangeMenuPage(pageId);
        }
    }

    if (inputEvent.HasPressed(eKeycode_ENTER))
    {
        eFrontendMenuPage pageId {};
        if (GetNextMenuPage(pageId))
        {
            inputEvent.SetConsumed(); 
            PlayFrontendSfx(SfxFrontend_Enter);
            frontend.ChangeMenuPage(pageId);
        }
    }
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

void FrontendUi::MenuPage::DrawHighScores(GuiDrawContext& context, const Point& position, int missionSection, int flashingPlace)
{
    if ((mFontMenuText == nullptr) || (mFontMenuMiss == nullptr))
        return;

    const int listWidth = 184;
    const int lineStep = 12;
    const float flashPeriod = 0.3f; // seconds

    const std::string& title = gGameTexts.GetText("high-scores");
    Point textDims;
    mFontMenuText->MeasureString(title, textDims);
    mFontMenuText->DrawString(context, title, {position.x + ((listWidth - textDims.x) >> 1), position.y});

    const bool isFlashHidden = std::fmod(gTimeManager.mGameTime, flashPeriod) > flashPeriod * 0.5f;
    const HighScores::Entries& entries = gCarnageGame.GetHighScores().GetEntries(missionSection);
    for (int place = 0; place < HighScores::PlacesCount; ++place)
    {
        if (isFlashHidden && (place == flashingPlace))
            continue;

        const Point linePosition = position + Point{0, (place + 2) * lineStep};
        const std::string scoreText = std::to_string(entries[place].mScore);
        mFontMenuMiss->MeasureString(scoreText, textDims);
        mFontMenuMiss->DrawString(context, entries[place].mName, linePosition);
        mFontMenuMiss->DrawString(context, scoreText, linePosition + Point{listWidth - textDims.x, 0});
    }
}

void FrontendUi::MenuPage::PlayFrontendSfx(SfxSampleIndex sampleId) const
{
    gAudioManager.StartSound(eSfxSampleType_Frontend, sampleId, SfxFlags_None, {});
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
    mItems.emplace_back();
    mItems.push_back(gGameTexts.GetText("Options"));
    UpdatePlayersItem();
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
    MenuPage::HandleMenuPageInputEvent(frontend, inputEvent);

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

    if ((mCurrentItemIndex == eMenuItem_Players) && inputEvent.HasPressed(eKeycode_LEFT))
    {
        inputEvent.SetConsumed();
        ChangePlayersCount(frontend, -1);
    }

    if ((mCurrentItemIndex == eMenuItem_Players) && inputEvent.HasPressed(eKeycode_RIGHT))
    {
        inputEvent.SetConsumed();
        ChangePlayersCount(frontend, 1);
    }
}

void FrontendUi::MenuPage_Main::ChangePlayersCount(FrontendUi& frontend, int step)
{
    gCvarNumPlayers.mValue = glm::clamp(gCvarNumPlayers.mValue + step, 1, GAME_MAX_PLAYERS);
    UpdatePlayersItem();
    PlayFrontendSfx(SfxFrontend_ChangePlayer);

    // split screen has its own missions
    frontend.mMenuPage_SelectMission.StartMenuPage(frontend);
}

void FrontendUi::MenuPage_Main::UpdatePlayersItem()
{
    gGameTexts.GetTextF("sdcolon", mItems[eMenuItem_Players], "Players", gCvarNumPlayers.mValue);
}

bool FrontendUi::MenuPage_Main::GetNextMenuPage(eFrontendMenuPage& pageId) const
{
    if (mCurrentItemIndex == eMenuItem_Start)
    {
        pageId = eFrontendMenuPage_SelectPlayer;
        return true;
    }
    if (mCurrentItemIndex == eMenuItem_Options)
    {
        pageId = eFrontendMenuPage_Settings;
        return true;
    }
    return false;
}

bool FrontendUi::MenuPage_Main::GetPrevMenuPage(eFrontendMenuPage& pageId) const
{
    pageId = eFrontendMenuPage_EndCredits;
    return true;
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

void FrontendUi::MenuPage_Settings::EnterMenuPage(FrontendUi& frontend)
{
    MenuPage::EnterMenuPage(frontend);

    SetKeyPrompt(eKeyPromptAlign_Left, "esc-key", "Cancel");
    SetKeyPrompt(eKeyPromptAlign_Right, "rtn-key", "save");

    mCurrentItemIndex = 0;
    mValues[eMenuItem_Sound] = gCvarSoundsVolume.mValue;
    mValues[eMenuItem_Music] = gCvarMusicVolume.mValue;
    mValues[eMenuItem_TextSpeed] = gCvarTextSpeed.mValue;
    mValues[eMenuItem_MusicMode] = gCvarGameMusicMode.mValue;
    mValues[eMenuItem_Transparency] = gCvarGraphicsTransparency.mValue;
    std::copy(std::begin(mValues), std::end(mValues), mOldValues);
}

void FrontendUi::MenuPage_Settings::DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context)
{
    MenuPage::DrawMenuPage(frontend, context);

    if ((mFontMenuHead == nullptr) || (mFontMenuText == nullptr))
        return;

    const std::string& title = gGameTexts.GetText("Options");
    Point titleDims;
    mFontMenuHead->MeasureString(title, titleDims);
    mFontMenuHead->DrawString(context, title, Point {(frontend.mReferenceResolution.x - titleDims.x) >> 1, 176});

    for (int itemIndex = 0; itemIndex < eMenuItem_COUNT; ++itemIndex)
    {
        const Point itemPosition {196, 224 + itemIndex * mFontMenuText->GetLineHeight()};
        mFontMenuText->DrawString(context, GetItemText(itemIndex), itemPosition);
        if (itemIndex == mCurrentItemIndex)
        {
            frontend.DrawKey(context, itemPosition + Point{-8, mFontMenuText->GetLineHeight() >> 1});
        }
    }
}

void FrontendUi::MenuPage_Settings::HandleMenuPageInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent)
{
    if (inputEvent.HasPressed(eKeycode_ESCAPE))
    {
        std::copy(std::begin(mOldValues), std::end(mOldValues), mValues);
        ApplyValues();
    }

    if (inputEvent.HasPressed(eKeycode_ENTER))
    {
        gSystem.SaveConfiguration();
    }

    MenuPage::HandleMenuPageInputEvent(frontend, inputEvent);

    if (inputEvent.HasPressed(eKeycode_UP))
    {
        inputEvent.SetConsumed();
        mCurrentItemIndex = (mCurrentItemIndex + eMenuItem_COUNT - 1) % eMenuItem_COUNT;
        PlayFrontendSfx(SfxFrontend_Up);
    }

    if (inputEvent.HasPressed(eKeycode_DOWN))
    {
        inputEvent.SetConsumed();
        mCurrentItemIndex = (mCurrentItemIndex + 1) % eMenuItem_COUNT;
        PlayFrontendSfx(SfxFrontend_Down);
    }

    if (inputEvent.HasPressed(eKeycode_LEFT))
    {
        inputEvent.SetConsumed();
        ChangeCurrentItem(-1);
    }

    if (inputEvent.HasPressed(eKeycode_RIGHT))
    {
        inputEvent.SetConsumed();
        ChangeCurrentItem(1);
    }
}

bool FrontendUi::MenuPage_Settings::GetNextMenuPage(eFrontendMenuPage& pageId) const
{
    pageId = eFrontendMenuPage_Main;
    return true;
}

bool FrontendUi::MenuPage_Settings::GetPrevMenuPage(eFrontendMenuPage& pageId) const
{
    pageId = eFrontendMenuPage_Main;
    return true;
}

void FrontendUi::MenuPage_Settings::ChangeCurrentItem(int step)
{
    int& value = mValues[mCurrentItemIndex];
    const int oldValue = value;
    if (mCurrentItemIndex == eMenuItem_TextSpeed)
    {
        value = (value - 1 + step + TextSpeedsCount) % TextSpeedsCount + 1;
        PlayFrontendSfx(SfxFrontend_TextSpeed_Slow + value - 1);
    }
    else if (mCurrentItemIndex == eMenuItem_MusicMode)
    {
        const bool isConstant = (value != eGameMusicMode_Constant);
        value = isConstant ? eGameMusicMode_Constant : eGameMusicMode_Radio;
        PlayFrontendSfx(isConstant ? SfxFrontend_MusicMode_Constant : SfxFrontend_MusicMode_Radio);
    }
    else if (mCurrentItemIndex == eMenuItem_Transparency)
    {
        value = !value;
    }
    else
    {
        value = glm::clamp(value + step, AudioMinVolume, AudioMaxVolume);
    }
    ApplyValues();

    if ((mCurrentItemIndex == eMenuItem_Sound) && (value != oldValue))
    {
        PlayFrontendSfx(SfxFrontend_Volume);
    }
}

void FrontendUi::MenuPage_Settings::ApplyValues() const
{
    gCvarSoundsVolume.mValue = mValues[eMenuItem_Sound];
    gCvarMusicVolume.mValue = mValues[eMenuItem_Music];
    gCvarTextSpeed.mValue = mValues[eMenuItem_TextSpeed];
    gCvarGameMusicMode.mValue = (eGameMusicMode) mValues[eMenuItem_MusicMode];
    gCvarGraphicsTransparency.mValue = (mValues[eMenuItem_Transparency] != 0);
    gAudioManager.UpdateVolume();
}

std::string FrontendUi::MenuPage_Settings::GetItemText(int itemIndex) const
{
    static const char* const ItemNames[eMenuItem_COUNT] = { "Sound", "Music", "Text", "music-mode", "trans-effects" };
    static const char* const TextSpeeds[TextSpeedsCount] = { "Slow", "Normal", "Fast" };

    const int value = mValues[itemIndex];
    const char* valueName = nullptr;
    if (itemIndex == eMenuItem_TextSpeed)
    {
        valueName = TextSpeeds[value - 1];
    }
    else if (value == 0)
    {
        valueName = "Off";
    }
    else if (itemIndex == eMenuItem_MusicMode)
    {
        valueName = (value == eGameMusicMode_Constant) ? "constant" : "radio";
    }
    else if (itemIndex == eMenuItem_Transparency)
    {
        valueName = "On";
    }

    const std::string& itemName = gGameTexts.GetText(ItemNames[itemIndex]);
    std::string itemText;
    if (valueName)
    {
        gGameTexts.GetTextF("sscolon", itemText, itemName.c_str(), gGameTexts.GetText(valueName).c_str());
    }
    else
    {
        gGameTexts.GetTextF("sdcolon", itemText, itemName.c_str(), value);
    }
    return itemText;
}

//////////////////////////////////////////////////////////////////////////

void FrontendUi::MenuPage_SelectPlayer::StartMenuPage(FrontendUi& frontend)
{
    MenuPage::StartMenuPage(frontend);

    SetPlayer(frontend, gCarnageGame.GetCurrentPlayableCharacter());

    mPicNameBg = frontend.mFrontendPictures.GetPicture("PLAYN");
    cxx_assert(mPicNameBg);

    gGameTexts.GetTextF("sscolon", mRenamePrompt, gGameTexts.GetText("del-key").c_str(), gGameTexts.GetText("rename").c_str());
}

void FrontendUi::MenuPage_SelectPlayer::EnterMenuPage(FrontendUi& frontend)
{
    MenuPage::EnterMenuPage(frontend);

    SetNameInput(false);
}

void FrontendUi::MenuPage_SelectPlayer::LeaveMenuPage(FrontendUi& frontend)
{
    gCarnageGame.SetCurrentPlayableCharacter(mPlayableCharacterId);
}

void FrontendUi::MenuPage_SelectPlayer::DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context)
{
    MenuPage::DrawMenuPage(frontend, context);

    const Point screenCenter {frontend.mReferenceResolution.x >> 1, frontend.mReferenceResolution.y >> 1};

    if (mPicPortrait)
    {
        const int pictureWidth = mPicPortrait->mTextureRegion.mRectangle.w;
        frontend.DrawFrontendPicture(mPicPortrait, context, {screenCenter.x - (pictureWidth >> 1), 192}); // hardcoded
    }

    if (mIsNameInput)
    {
        if (mFontMenuHead)
        {
            Point textDims;
            mFontMenuHead->MeasureString(mNewName, textDims);
            mFontMenuHead->DrawString(context, mNewName, {screenCenter.x - (textDims.x >> 1), 356}); // hardcoded

            if (mFlashingArrowsOn)
            {
                mFontMenuHead->DrawString(context, "<", {screenCenter.x + (textDims.x >> 1), 356}); // hardcoded
            }
        }
        return;
    }

    if (mFontMenuMiss)
    {
        mFontMenuMiss->DrawString(context, mRenamePrompt, {440, 400}); // hardcoded
    }

    Point nameBgPicDims {};
    if (mPicNameBg)
    {
        nameBgPicDims = mPicNameBg->mTextureRegion.mRectangle.GetSize();
        frontend.DrawFrontendPicture(mPicNameBg, context, {screenCenter.x - (nameBgPicDims.x >> 1), 342}); // hardcoded
    }

    if (mFontMenuText)
    {
        Point textDims;
        mFontMenuText->MeasureString(mName, textDims);
        mFontMenuText->DrawString(context, mName, {screenCenter.x - (textDims.x >> 1), 356}); // hardcoded

        if (mFlashingArrowsOn)
        {
            // draw arrows
            mFontMenuText->DrawString(context, "<", {screenCenter.x - 104, 356}); // hardcoded
            mFontMenuText->DrawString(context, ">", {screenCenter.x + 100, 356}); // hardcoded
        }
    }
}

void FrontendUi::MenuPage_SelectPlayer::UpdateMenuPage(FrontendUi& frontend, float deltaTime)
{
    MenuPage::UpdateMenuPage(frontend, deltaTime);

    mFlashingArrowsTime -= deltaTime;
    if (mFlashingArrowsTime <= 0.0f)
    {
        mFlashingArrowsOn = !mFlashingArrowsOn;
        mFlashingArrowsTime = 0.15f; 
    }
}

void FrontendUi::MenuPage_SelectPlayer::HandleMenuPageInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent)
{
    if (mIsNameInput)
    {
        HandleNameInputEvent(frontend, inputEvent);
        return;
    }

    MenuPage::HandleMenuPageInputEvent(frontend, inputEvent);

    if (inputEvent.HasPressed(eKeycode_DELETE) || inputEvent.HasPressed(eKeycode_BACKSPACE))
    {
        inputEvent.SetConsumed();
        PlayFrontendSfx(SfxFrontend_Type_Char);
        SetNameInput(true);
    }

    if (inputEvent.HasPressed(eKeycode_LEFT))
    {
        inputEvent.SetConsumed();
        PlayFrontendSfx(SfxFrontend_ChangePlayer);
        SelectNextPlayer(frontend, 1);
    }

    if (inputEvent.HasPressed(eKeycode_RIGHT))
    {
        inputEvent.SetConsumed();
        PlayFrontendSfx(SfxFrontend_ChangePlayer);
        SelectNextPlayer(frontend, -1);
    }
}

void FrontendUi::MenuPage_SelectPlayer::HandleMenuPageInputEvent(FrontendUi& frontend, KeyCharEvent& inputEvent)
{
    static const size_t MaxNameLength = 14;

    if (!mIsNameInput || (mFontMenuHead == nullptr) || (mNewName.length() >= MaxNameLength))
        return;

    const int charCode = static_cast<int>(inputEvent.mUnicodeChar);
    const int firstCharCode = mFontMenuHead->GetFontBaseCharCode();
    const bool isInFont = (charCode >= firstCharCode) && (charCode < firstCharCode + mFontMenuHead->GetNumCharacters());
    if (isInFont || (charCode == ' '))
    {
        inputEvent.SetConsumed();
        PlayFrontendSfx(SfxFrontend_Type_Char);
        mNewName.push_back(static_cast<char>(charCode));
        UpdateKeyPrompts();
    }
}

void FrontendUi::MenuPage_SelectPlayer::HandleNameInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent)
{
    if (inputEvent.HasPressed(eKeycode_ESCAPE))
    {
        inputEvent.SetConsumed();
        PlayFrontendSfx(SfxFrontend_Back);
        SetNameInput(false);
    }

    if (inputEvent.HasPressed(eKeycode_ENTER))
    {
        inputEvent.SetConsumed();
        PlayFrontendSfx(gCarnageGame.EnableCheat(mNewName) ? SfxFrontend_Up : SfxFrontend_Enter);
        gCarnageGame.SetPlayableCharacterName(mPlayableCharacterId, mNewName);
        SetPlayer(frontend, gCarnageGame.GetPlayableCharacter(mPlayableCharacterId));
        SetNameInput(false);
    }

    const bool isErased = inputEvent.HasPressed(eKeycode_BACKSPACE) || inputEvent.HasPressed(eKeycode_DELETE);
    if (isErased && !mNewName.empty())
    {
        inputEvent.SetConsumed();
        PlayFrontendSfx(SfxFrontend_Type_Erase);
        mNewName.pop_back();
        UpdateKeyPrompts();
    }
}

void FrontendUi::MenuPage_SelectPlayer::SetNameInput(bool isNameInput)
{
    mIsNameInput = isNameInput;
    mNewName.clear();
    UpdateKeyPrompts();
}

void FrontendUi::MenuPage_SelectPlayer::UpdateKeyPrompts()
{
    SetKeyPrompt(eKeyPromptAlign_Left, "esc-key", "Cancel");
    if (mIsNameInput)
    {
        // empty name gives default name back
        SetKeyPrompt(eKeyPromptAlign_Right, "rtn-key", mNewName.empty() ? "Reset" : "finish");
    }
    else
    {
        SetKeyPrompt(eKeyPromptAlign_Right, "rtn-key", "Play");
    }
}

bool FrontendUi::MenuPage_SelectPlayer::GetNextMenuPage(eFrontendMenuPage& pageId) const
{
    pageId = eFrontendMenuPage_SelectMission;
    return true;
}

bool FrontendUi::MenuPage_SelectPlayer::GetPrevMenuPage(eFrontendMenuPage& pageId) const
{
    pageId = eFrontendMenuPage_Main;
    return true;
}

void FrontendUi::MenuPage_SelectPlayer::SetPlayer(FrontendUi& frontend, const PlayableCharacterInfo* avatarInfo)
{
    cxx_assert(avatarInfo);

    if (avatarInfo == nullptr)
        return;

    mPicPortrait = frontend.mFrontendPictures.GetPicture(avatarInfo->mPortraitId);
    mPlayableCharacterId = avatarInfo->mId;
    mName = avatarInfo->GetName();
}

void FrontendUi::MenuPage_SelectPlayer::SelectNextPlayer(FrontendUi& frontend, int delta)
{
    if (delta == 0)
        return;

    const auto& avatars = gCarnageGame.GetAllPlayableCharacters();
    cxx_assert(!avatars.empty());

    if (avatars.empty())
        return;

    int itemIndex = cxx::get_element_index_if(avatars, [this](const PlayableCharacterInfo& info)
        {
            return info.mId == this->mPlayableCharacterId;
        });

    const PlayableCharacterInfo* avatarInfo = &avatars[0];
    if (itemIndex != -1)
    {
        itemIndex = (static_cast<int>(avatars.size()) + itemIndex + delta) % avatars.size();
        avatarInfo = &avatars[itemIndex];
    }
    SetPlayer(frontend, avatarInfo);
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

        const std::vector<GameMissionInfo>& missions = gCarnageGame.GetCityMissions(cityInfo);
        cityOnMap.mMissions.reserve(missions.size());
        cityOnMap.mMissionSections.reserve(missions.size());
        for (const GameMissionInfo& missionInfo: missions)
        {
            cityOnMap.mMissionSections.push_back(missionInfo.mSection);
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
            const int offsetY = (gCvarNumPlayers.mValue > 1) ? -28 : 0; // split screen has more missions
            cityOnMap.mAnimPosition = Point{368, 338 + offsetY}; // hardcoded 
            cityOnMap.mNamePosition = Point{368, 410 + offsetY}; // hardcoded 
            cityOnMap.mMissionsPosition = Point{368, 440 + offsetY}; // hardcoded 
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

    const std::vector<int>& missionSections = mCitiesOnMap[mCurrentCityIndex].mMissionSections;
    if ((gCvarNumPlayers.mValue == 1) && (mCurrentMissionIndex < (int) missionSections.size()))
    {
        DrawHighScores(context, {440, 130}, missionSections[mCurrentMissionIndex]);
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
    MenuPage::HandleMenuPageInputEvent(frontend, inputEvent);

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
            const CityOnMap& cityOnMap = mCitiesOnMap[mCurrentCityIndex];
            frontend.mFrontendController.OnPlayerSelectMission(cityOnMap.mId, cityOnMap.mMissionSections[mCurrentMissionIndex]);
            PlayFrontendSfx(SfxFrontend_Enter);
        }
    }
}

bool FrontendUi::MenuPage_SelectMission::GetNextMenuPage(eFrontendMenuPage& pageId) const
{
    return false;
}

bool FrontendUi::MenuPage_SelectMission::GetPrevMenuPage(eFrontendMenuPage& pageId) const
{
    pageId = eFrontendMenuPage_SelectPlayer;
    return true;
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

void FrontendUi::MenuPage_Loading::ShowError(const std::string& mapName)
{
    gGameTexts.GetTextF("sscolon", mErrorMessage, gGameTexts.GetText("failed").c_str(), mapName.c_str());
    SetKeyPrompt(eKeyPromptAlign_Center, "esc-key", "Cancel");
}

bool FrontendUi::MenuPage_Loading::GetPrevMenuPage(eFrontendMenuPage& pageId) const
{
    pageId = eFrontendMenuPage_SelectMission;
    return !mErrorMessage.empty();
}

void FrontendUi::MenuPage_Loading::DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context)
{
    MenuPage::DrawMenuPage(frontend, context);

    if (mFontMenuHead)
    {
        const std::string& loadingText = mErrorMessage.empty() ? gGameTexts.GetText("Loading") : mErrorMessage;

        Point textDims;
        mFontMenuHead->MeasureString(loadingText, textDims);
        mFontMenuHead->DrawString(context, loadingText, Point {(frontend.mReferenceResolution.x - textDims.x) >> 1, 410});
    }
}

//////////////////////////////////////////////////////////////////////////

static const float CutsceneFramesPerSecond = 10.0f;
static const float CutsceneRepeatTime = 19.2f; // seconds, without speech

bool FrontendUi::MenuPage_Cutscene::SetMission(FrontendUi& frontend, int missionSection)
{
    mCutscene = nullptr;
    for (const FrontendConfig::Cutscene& currCutscene: frontend.mFrontendController.GetFrontendConfig().mCutscenes)
    {
        if (currCutscene.mMissionSection == missionSection)
        {
            mCutscene = &currCutscene;
        }
    }
    if (mCutscene == nullptr)
        return false;

    mPicture = frontend.mFrontendPictures.GetPicture(mCutscene->mPicture);
    mSubtitleFont = gFontManager.GetFont("CUTTEXT.FON");
    mPartFonts.clear();
    for (const FrontendConfig::CutscenePart& currPart: mCutscene->mParts)
    {
        mPartFonts.push_back(gFontManager.GetFont(currPart.mFont));
    }
    return mPicture != nullptr;
}

void FrontendUi::MenuPage_Cutscene::EnterMenuPage(FrontendUi& frontend)
{
    MenuPage::EnterMenuPage(frontend);

    mTime = 0.0f;
    mHasSpeech = gAudioManager.StartCutsceneSpeech(mCutscene->mSpeech);
}

void FrontendUi::MenuPage_Cutscene::LeaveMenuPage(FrontendUi& frontend)
{
    gAudioManager.StopCutsceneSpeech();
}

void FrontendUi::MenuPage_Cutscene::UpdateMenuPage(FrontendUi& frontend, float deltaTime)
{
    // without speech cutscene repeats until key press
    if (!mHasSpeech)
    {
        mTime = std::fmod(mTime + deltaTime, CutsceneRepeatTime);
    }
    else if (gAudioManager.IsCutsceneSpeechPlaying())
    {
        mTime = std::max(mTime, gAudioManager.GetCutsceneSpeechTime()); // play time is 0 after speech ends
    }
    else
    {
        EndCutscene(frontend);
    }
}

void FrontendUi::MenuPage_Cutscene::EndCutscene(FrontendUi& frontend)
{
    PlayFrontendSfx(SfxFrontend_Enter);
    frontend.ChangeMenuPage(eFrontendMenuPage_MissionResult);
}

void FrontendUi::MenuPage_Cutscene::DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context)
{
    frontend.DrawFrontendPicture(mPicture, context, {});

    const size_t frame = (size_t) (mTime * CutsceneFramesPerSecond);
    for (size_t ipart = 0; ipart < mPartFonts.size(); ++ipart)
    {
        const FrontendConfig::CutscenePart& part = mCutscene->mParts[ipart];
        const char image = part.mFrames[std::min(frame, part.mFrames.length() - 1)];
        if ((image != '.') && mPartFonts[ipart])
        {
            const char imageCharacter[] = { static_cast<char>(mPartFonts[ipart]->GetFontBaseCharCode() + image - '0'), 0 };
            mPartFonts[ipart]->DrawString(context, imageCharacter, part.mPosition);
        }
    }

    const int subtitle = (int) std::count_if(mCutscene->mSubtitleTimes.begin(), mCutscene->mSubtitleTimes.end(), [this](float startTime)
        {
            return mTime >= startTime;
        });
    if ((subtitle > 0) && mSubtitleFont)
    {
        const std::string& text = gGameTexts.GetText(mCutscene->mSubtitle + std::to_string(subtitle - 1));
        Point textDims;
        mSubtitleFont->MeasureString(text, textDims);
        const Point resolution = frontend.mReferenceResolution;
        mSubtitleFont->DrawString(context, text, {(resolution.x - textDims.x) / 2, resolution.y - mSubtitleFont->GetLineHeight() * 2});
    }
}

void FrontendUi::MenuPage_Cutscene::HandleMenuPageInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent)
{
    if (inputEvent.HasPressed(eKeycode_ENTER) || inputEvent.HasPressed(eKeycode_ESCAPE) || inputEvent.HasPressed(eKeycode_SPACE))
    {
        inputEvent.SetConsumed();
        EndCutscene(frontend);
    }
}

//////////////////////////////////////////////////////////////////////////

void FrontendUi::MenuPage_MissionResult::SetResult(FrontendUi& frontend, const MissionResultInfo& resultInfo)
{
    const PlayableCharacterInfo* character = gCarnageGame.GetCurrentPlayableCharacter();
    mPicPortrait = character ? frontend.mFrontendPictures.GetPicture(character->mPortraitId) : nullptr;

    mHasCutscene = (resultInfo.mResult == eMissionResult_Success) && frontend.mMenuPage_Cutscene.SetMission(frontend, resultInfo.mSection);
    mMissionSection = resultInfo.mSection;
    mHighScorePlace = resultInfo.mHighScorePlace;
    std::copy(std::begin(resultInfo.mCrimes), std::end(resultInfo.mCrimes), mCrimes);
    gGameTexts.GetTextF("sdcolon", mScoreText, gGameTexts.GetText("Score").c_str(), resultInfo.mScore);
    mMissionsText = gGameTexts.GetText("missions-comp") + cxx::va(" %d / %d", resultInfo.mPassedMissions, resultInfo.mTotalMissions);
    mSecretMissionsText = gGameTexts.GetText("secrets_found") + cxx::va(" %d / %d", resultInfo.mPassedSecretMissions, resultInfo.mTotalSecretMissions);

    static const char* textIDs[] = { "m22incomplete", "m22success", "m22failed", "m22dead" };
    static_assert(CountOf(textIDs) == eMissionResult_COUNT, "Mission result texts count mismatch");
    const std::string& resultText = gGameTexts.GetText(textIDs[resultInfo.mResult]);
    mResultText = mFontMenuText ? mFontMenuText->WrapText(resultText, 510) : resultText;
}

void FrontendUi::MenuPage_MissionResult::EnterMenuPage(FrontendUi& frontend)
{
    MenuPage::EnterMenuPage(frontend);

    SetKeyPrompt(eKeyPromptAlign_Left, "esc-key", "menu");
    if (mHasCutscene)
    {
        SetKeyPrompt(eKeyPromptAlign_Center, "spc-key", "story");
    }
    SetKeyPrompt(eKeyPromptAlign_Right, "rtn-key", "Play");
}

void FrontendUi::MenuPage_MissionResult::DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context)
{
    DrawBackground(frontend, context);
    DrawKeyPrompts(frontend, context);

    const int screenWidth = frontend.mReferenceResolution.x;
    if (mPicPortrait)
    {
        frontend.DrawFrontendPicture(mPicPortrait, context, {(screenWidth - mPicPortrait->mTextureRegion.mRectangle.w) >> 1, 110});
    }

    DrawCrimes(context);
    DrawHighScores(context, {418, 112}, mMissionSection, mHighScorePlace);

    const auto drawCenteredText = [&context, screenWidth](Font* font, const std::string& text, int positionY, int offsetX = 0)
    {
        Point textDims;
        font->MeasureString(text, textDims);
        font->DrawString(context, text, {((screenWidth - textDims.x) >> 1) + offsetX, positionY});
    };
    if (mFontMenuHead)
    {
        drawCenteredText(mFontMenuHead, mScoreText, 26);
    }
    if (mFontMenuMiss)
    {
        drawCenteredText(mFontMenuMiss, mMissionsText, 265, -2);
        drawCenteredText(mFontMenuMiss, mSecretMissionsText, 277, -2);
    }
    if (mFontMenuText)
    {
        mFontMenuText->DrawString(context, mResultText, {64, 312});
    }
}

void FrontendUi::MenuPage_MissionResult::DrawCrimes(GuiDrawContext& context)
{
    if ((mFontMenuText == nullptr) || (mFontMenuMiss == nullptr))
        return;

    const int titleWidth = 120;
    const int countOffset = 128;

    const std::string& title = gGameTexts.GetText("crimes");
    Point textDims;
    mFontMenuText->MeasureString(title, textDims);
    mFontMenuText->DrawString(context, title, {64 + ((titleWidth - textDims.x) >> 1), 120});

    Point linePosition {64, 158};
    for (int icrime = 0; icrime < eCrime_COUNT; ++icrime)
    {
        mFontMenuMiss->DrawString(context, gGameTexts.GetCrimeText((eCrime) icrime), linePosition);
        mFontMenuMiss->DrawString(context, std::to_string(mCrimes[icrime]), linePosition + Point{countOffset, 0});
        linePosition.y += mFontMenuMiss->GetLineHeight();
    }
}

void FrontendUi::MenuPage_MissionResult::HandleMenuPageInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent)
{
    MenuPage::HandleMenuPageInputEvent(frontend, inputEvent);

    if (mHasCutscene && inputEvent.HasPressed(eKeycode_SPACE))
    {
        inputEvent.SetConsumed();
        PlayFrontendSfx(SfxFrontend_Back);
        frontend.ChangeMenuPage(eFrontendMenuPage_Cutscene);
    }
}

bool FrontendUi::MenuPage_MissionResult::GetNextMenuPage(eFrontendMenuPage& pageId) const
{
    pageId = eFrontendMenuPage_SelectMission;
    return true;
}

bool FrontendUi::MenuPage_MissionResult::GetPrevMenuPage(eFrontendMenuPage& pageId) const
{
    pageId = eFrontendMenuPage_Main;
    return true;
}

//////////////////////////////////////////////////////////////////////////

void FrontendUi::MenuPage_EndCredits::UpdateMenuPage(FrontendUi& frontend, float deltaTime)
{
    const float scrollSpeed = 57.0f; // pixels per second
    mScrollPosition += scrollSpeed * deltaTime;

    const int linesCount = (int) frontend.mFrontendController.GetFrontendConfig().mCredits.size();
    if ((linesCount == 0) || (mFontMenuText == nullptr) || (mScrollPosition >= linesCount * mFontMenuText->GetLineHeight()))
    {
        frontend.mFrontendController.OnPlayerQuittingGame();
    }
}

void FrontendUi::MenuPage_EndCredits::DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context)
{
    MenuPage::DrawMenuPage(frontend, context);

    const Rect textArea {0, 192, 640, 288};
    if ((mFontMenuText == nullptr) || !context.EnterChildClipArea(textArea))
        return;

    int positionY = textArea.y - (int) mScrollPosition;
    for (const std::string& line: frontend.mFrontendController.GetFrontendConfig().mCredits)
    {
        if (!line.empty() && (positionY + mFontMenuText->GetLineHeight() > textArea.y) && (positionY < textArea.y + textArea.h))
        {
            const bool isName = (line[0] == '@');
            mFontMenuText->DrawString(context, std::string_view(line).substr(isName ? 1 : 0), {isName ? 128 : 64, positionY});
        }
        positionY += mFontMenuText->GetLineHeight();
    }
    context.LeaveChildClipArea();
}

void FrontendUi::MenuPage_EndCredits::HandleMenuPageInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent)
{
    if (inputEvent.HasPressed(eKeycode_ENTER) || inputEvent.HasPressed(eKeycode_ESCAPE) || inputEvent.HasPressed(eKeycode_SPACE))
    {
        inputEvent.SetConsumed();
        frontend.mFrontendController.OnPlayerQuittingGame();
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
    mMenuPages[eFrontendMenuPage_Cutscene] = &mMenuPage_Cutscene;
    mMenuPages[eFrontendMenuPage_MissionResult] = &mMenuPage_MissionResult;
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

void FrontendUi::ShowMissionResult(const MissionResultInfo& resultInfo)
{
    mMenuPage_MissionResult.SetResult(*this, resultInfo);
    ChangeMenuPage(mMenuPage_MissionResult.HasCutscene() ? eFrontendMenuPage_Cutscene : eFrontendMenuPage_MissionResult);
}

void FrontendUi::HandleInputEvent(KeyInputEvent& inputEvent)
{
    if (mCurrentMenuPage)
    {
        mCurrentMenuPage->HandleMenuPageInputEvent(*this, inputEvent);
    }
}

void FrontendUi::HandleInputEvent(KeyCharEvent& inputEvent)
{
    if (mCurrentMenuPage)
    {
        mCurrentMenuPage->HandleMenuPageInputEvent(*this, inputEvent);
    }
}

void FrontendUi::UpdateScreen()
{
    const float deltaTime = gTimeManager.mGameFrameDelta;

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
