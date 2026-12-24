#pragma once

#include "GuiDefs.h"
#include "GameDefs.h"
#include "GuiScreen.h"

//////////////////////////////////////////////////////////////////////////

// Base class of all HUD elements
class HUDPanel: public cxx::noncopyable
{
    friend class HUD;

public:
    // readonly
    Point mScreenPosition;
    Point mSize; // manual compute it with UpdatePanelSize
    Point mMinSize;
    Point mMaxSize;
    Point mLocalPosition; 

    enum eHorzAlignMode { eHorzAlignMode_None, eHorzAlignMode_Left, eHorzAlignMode_Right, eHorzAlignMode_Center };
    eHorzAlignMode mHorzAlignMode = eHorzAlignMode_None;

    enum eVertAlignMode { eVertAlignMode_None, eVertAlignMode_Top, eVertAlignMode_Bottom, eVertAlignMode_Center, eVertAlignMode_Quarter };
    eVertAlignMode mVertAlignMode = eVertAlignMode_None;

    enum eLayoutMode { eLayoutMode_None, eLayoutMode_Vert, eLayoutMode_Horz };
    eLayoutMode mLayoutMode = eLayoutMode_None;

    HUDPanel* mParentContainer = nullptr;

public:
    HUDPanel();
    virtual ~HUDPanel();

    void SetupHUD();
    virtual void DrawFrame(GuiDrawContext& guiContext);
    void UpdateFrame();

    // Set top left corner position on screen
    void SetPosition(const Point& position);
    void SetSizeLimits(const Point& minSize, const Point& maxSize);

    void SetAlignMode(eHorzAlignMode horzAlignMode, eVertAlignMode vertAlignMode);

    // set attached panels layout
    void SetLayoutMode(eLayoutMode layoutMode);

    // set attached panels spacing
    // @param innerSpacing: additional spacing between attached panels, works only if layout mode set
    void SetInnerSpacing(int innerSpacing);

    // manage attached panels
    void AttachPanel(HUDPanel* panel);
    void DetachPanel(HUDPanel* panel);

    // Show or hide panel
    void SetVisible(bool isVisible);
    bool IsVisible() const;

    void SetClipChildren(bool isClipChildren);

protected:
    // overridable methods
    virtual void Self_ComputeSize(Point& outputSize) const;
    virtual void Self_DrawFrame(GuiDrawContext& guiContext);
    virtual void Self_UpdateFrame();
    virtual void Self_SetupHUD();

protected:
    void ComputeSize();
    void ComputePosition();
    void ComputeOwnScreenPosition();

protected:
    bool mIsVisible = true; // whether the panel should draw and update
    bool mClipChildren = false;

    std::vector<HUDPanel*> mChildPanels; // all attached panels
    int mInnerSpacing = 0; // attached panels spacing
};

//////////////////////////////////////////////////////////////////////////

class HUDText: public HUDPanel
{
public:
    void SetTextFont(Font* textFont, int fontRemap);
    void SetText(const std::string& textString);
    // Set text and break it into lines
    // @param maxWidth: Max line width in pixels
    void SetText(const std::string& textString, int maxWidth);
    void SetTextRemap(int fontRemap);
protected:
    // override HUDPanel
    void Self_ComputeSize(Point& outputSize) const override;
    void Self_DrawFrame(GuiDrawContext& guiContext) override;
protected:
    Font* mTextFont = nullptr;
    std::string mText;
    int mTextPaletteIndex = 0;
};

//////////////////////////////////////////////////////////////////////////

class HUDSprite: public HUDPanel
{
public:
    Sprite2D mSprite;
    SpriteAnimation mAnimationState; // optional
protected:
    // override HUDPanel
    void Self_ComputeSize(Point& outputSize) const override;
    void Self_DrawFrame(GuiDrawContext& guiContext) override;
    void Self_UpdateFrame() override;
};

//////////////////////////////////////////////////////////////////////////
class Weapon;
class HUDWeaponPanel: public HUDPanel
{
public:
    void SetWeapon(Weapon& weaponState, int killFrenzyTicks);
    // override HUDPanel
    void DrawFrame(GuiDrawContext& guiContext) override;
protected:
    // override HUDPanel
    void Self_SetupHUD() override;
private:
    HUDSprite mIcon;
    HUDText mCounter;
    bool mIsBlinkOff = false;
};

//////////////////////////////////////////////////////////////////////////

class HUDBigFontMessage: public HUDPanel
{
public:
    void SetMessageText(const std::string& messageText, int fontRemap);
protected:
    // override HUDPanel
    void Self_SetupHUD() override;
private:
    HUDText mLines[3];
};

//////////////////////////////////////////////////////////////////////////

// Icon and text at the bottom of screen
class HUDMessageBox: public HUDPanel
{
public:
    // @param iconID: Arrow sprite
    void SetMessageText(const std::string& messageText, int iconID);
    int GetIconID() const { return mIconID; }
    // Break text into lines
    void FitWidth(int maxWidth);
protected:
    // override HUDPanel
    void Self_SetupHUD() override;
private:
    HUDSprite mIcon;
    HUDText mTextLines;
    std::string mMessageText;
    int mIconID = 0;
};

//////////////////////////////////////////////////////////////////////////

class HUDCarNamePanel: public HUDSprite
{
public:
    void SetMessageText(const std::string& messageText);
protected:
    // override HUDPanel
    void Self_SetupHUD() override;
private:
    HUDText mMessageText;
};

//////////////////////////////////////////////////////////////////////////

class HUDDistrictNamePanel: public HUDPanel
{
public:
    void SetMessageText(const std::string& messageText);
protected:
    // override HUDPanel
    void Self_SetupHUD() override;
private:
    HUDText mMessageText;
    HUDPanel mBgContainer;
    HUDSprite mBgLeftPart;
    HUDSprite mBgRightPart;
};

//////////////////////////////////////////////////////////////////////////

class HUDWantedLevelPanel: public HUDPanel
{
public:
    void SetWantedLevel(int level);
protected:
    // override HUDPanel
    void Self_SetupHUD() override;
private:
    HUDSprite mLevels[GAME_MAX_WANTED_LEVEL];
    int mCurrWantedLevel = 0;
};

//////////////////////////////////////////////////////////////////////////

// Each digit rolls up to its new value on its own, 0 comes after 9
class HUDScoreCounter: public HUDText
{
public:
    void SetScore(int score);
protected:
    // override HUDPanel
    void Self_DrawFrame(GuiDrawContext& guiContext) override;
    void Self_UpdateFrame() override;
private:
    static const int DigitsCount = 9;

    std::string mScoreDigits = std::string(DigitsCount, '0');
    std::string mShownDigits = std::string(DigitsCount, '0');
    int mRollTicks[DigitsCount] = {}; // time since digit started to roll, 0 when it does not roll
    GameTicksCounter mTicks;
};

//////////////////////////////////////////////////////////////////////////

class HUDScoresPanel: public HUDPanel
{
public:
    void SetScores(int score, int lives, int multiplier);
    // override HUDPanel
    void DrawFrame(GuiDrawContext& guiContext) override;
protected:
    // override HUDPanel
    void Self_SetupHUD() override;
private:
    HUDPanel mSmallInfoContainer;
    HUDScoreCounter mScoreCounter;
    HUDText mLivesCounter;
    HUDText mMultiplierCounter;
    // cache score values
    int mCurrLives = 0;
    int mCurrMultiplier = 0;
};

//////////////////////////////////////////////////////////////////////////

class HUDBonusPanel: public HUDPanel
{
public:
    void SetBonus(bool hasJailCard, int armorCount, bool isSpeedUp);
protected:
    // override HUDPanel
    void Self_SetupHUD() override;
private:
    void SetupIcon(HUDSprite& icon, int frame1, int frame2);
private:
    HUDSprite mKeyIcon;
    HUDSprite mArmorIcon;
    HUDSprite mSpeedIcon;
    HUDText mArmorCounter;
    int mCurrArmorAmount = 0;
};

//////////////////////////////////////////////////////////////////////////

// Pause text and progress of the game
class HUDPausePanel: public HUDPanel
{
public:
    void ShowPause(bool isPaused);
protected:
    // override HUDPanel
    void Self_SetupHUD() override;
    void Self_UpdateFrame() override;
private:
    void UpdateProgressText();
private:
    enum eProgress
    {
        eProgress_TargetScore,
        eProgress_Missions,
        eProgress_SecretMissions,
        eProgress_COUNT
    };
    HUDText mPauseText;
    HUDText mProgressText;
    int mProgress = eProgress_TargetScore;
    float mProgressTime = 0.0f; // seconds since last change of progress text
};

//////////////////////////////////////////////////////////////////////////

// Asks player before the game ends
class HUDQuitPanel: public HUDPanel
{
protected:
    // override HUDPanel
    void Self_SetupHUD() override;
private:
    HUDText mQuestionText;
    HUDText mConfirmText;
    HUDText mCancelText;
};

//////////////////////////////////////////////////////////////////////////

class HUDPagerMessage: public HUDPanel
{
public:
    // Text scrolls one time, new text goes after the current one
    // @returns false when pager already shows this text
    bool AddText(const std::string& messageText);
    // Text with countdown stays on pager until time is over
    void AddTimedText(const std::string& messageText, int seconds);
    void RemoveTimedText(const std::string& messageText);
    void ClearTexts();
    // Show last text again from the start
    void RepeatLastText();
    bool HasTimedText() const;
protected:
    // override HUDPanel
    void Self_SetupHUD() override;
    void Self_UpdateFrame() override;
private:
    struct PagerText
    {
    public:
        bool IsTimed() const { return mTimeLeft > 0.0f; }
    public:
        std::string mText;
        float mTimeLeft = 0.0f; // seconds
        float mScrollPosition = 0.0f; // pixels
    };
    // Usual text goes before texts with countdown
    PagerText* GetCurrentText();
    void AddText(const PagerText& pagerText);
    void UpdateTimedTexts(float dt);
    void UpdateTextScroll(float dt);
    void UpdatePagerFlash(float dt);
private:
    HUDSprite mBackground;
    HUDSprite mFlash;
    HUDText mMessageText;
    HUDPanel mMessageContainer;
    float mFlashTimeDelta = 0.0; // seconds since last flash state change
    std::vector<PagerText> mTexts;
    std::string mLastText; // it is not on pager now
};

//////////////////////////////////////////////////////////////////////////

enum eHUDArrow
{
    eHUDArrow_Mission,
    eHUDArrow_Red,
    eHUDArrow_COUNT
};

// Arrow near player that points to its target
struct HUDArrow
{
public:
    bool mIsVisible = false;
    glm::vec3 mTargetPosition;
    GameObjectID mTargetObjectID = GAMEOBJECT_ID_NULL; // arrow follows this object, optional
    int mTargetDistance = 32; // arrow stops in front of target, pixels
    int mMoveDistance = 0; // arrow moves closer to target that is on screen, pixels
};

//////////////////////////////////////////////////////////////////////////

// In-game heads-up-display
class HUD: public GuiScreen
{
public:
    // Initialze HUD
    void InitHUD(HumanPlayer* humanPlayer);
    void DeinitHUD();
    
    // Show messages
    // @returns false when pager already shows this text
    bool PushPagerMessage(const std::string& messageText);
    // Only one message can wait until message box is free
    void PushArrestMessage(const std::string& messageText);
    void PushHelpMessage(const std::string& textID);
    void PushKillFrenzyMessage(const std::string& textID);
    // Mission message replaces other messages
    // @param iconID: Arrow sprite
    void PushMissionMessage(const std::string& messageText, int iconID);
    void RepeatMissionMessage();
    // @returns text of last mission message
    const std::string& GetMissionMessage() const { return mMissionMessageText; }
    void RepeatPagerMessage();
    void PushTimedPagerMessage(const std::string& messageText, int seconds);
    void CancelTimedPagerMessage(const std::string& messageText);
    void ClearMissionMessages();
    bool HasTimedPagerMessage() const { return mPagerPanel.HasTimedText(); }
    void ShowPause(bool isPaused) { mPausePanel.ShowPause(isPaused); }
    void ShowQuitQuestion(bool isVisible) { mQuitPanel.SetVisible(isVisible); }
    bool IsQuitQuestionVisible() const { return mQuitPanel.IsVisible(); }

    void ShowBigFontMessage(eHUDBigFontMessage messageType);
    void ShowBigFontMessage(const std::string& messageText, int fontRemap);
    void ShowCarNameMessage(eVehicleModel carModel);
    void ShowPickupMessage(const char* textID);
    // Show district name where player is located now
    // @param districtIndex: -1 hides the name
    // @param districtSide: Text ID of side, can be empty
    void ShowDistrictNameMessage(int districtIndex, const std::string& districtSide);
    // Show points that player gets, text stays at world position
    void ShowScorePoints(int points, const glm::vec3& position);

    void ShowArrow(eHUDArrow arrowType, const glm::vec3& targetPosition);
    void ShowArrow(eHUDArrow arrowType, const GameObject* targetObject);
    void HideArrow(eHUDArrow arrowType);

    // override GuiScreen
    void UpdateScreen() override;
    void DrawScreen(GuiDrawContext& context) override;

private:
    void UpdateMissionTimers();
    int GetPlayerFontRemap() const;
    void DrawArrow(GuiDrawContext& guiContext, const HUDArrow& arrow, int fontRemap);
    void DrawArrow(GuiDrawContext& guiContext, const glm::vec3& position, cxx::angle_t angle, int fontRemap);
    // @returns false when arrow is hidden
    bool GetArrowTarget(const HUDArrow& arrow, glm::vec3& targetPosition) const;
    // @returns distance from player to arrow while target is not on screen, pixels
    int GetArrowBaseDistance(const HUDArrow& arrow) const;
    glm::vec3 GetPlayerPosition() const;
    cxx::angle_t GetPlayerOrientation() const;
    void UpdateArrow(HUDArrow& arrow);
    void DrawScorePoints(GuiDrawContext& guiContext);
    // @returns false when text is gone
    bool GetScorePointsGrow(float showTime, int& grow) const;

    void PushMessage(const std::string& messageText, int iconID);
    void ShowMessage(const std::string& messageText, int iconID);
    void ShowWaitingMessage();

    // Manager auto-hide panels
    void ShowAutoHidePanel(HUDPanel* panel, float showDuration);
    void TickAutoHidePanels();

private:
    HumanPlayer* mHumanPlayer = nullptr;

    std::string mWaitingMessageText;
    int mWaitingMessageIconID = 0;
    std::string mMissionMessageText; // last one
    int mMissionMessageIconID = 0;

    HUDPanel mPanelsContainer;

    HUDArrow mArrows[eHUDArrow_COUNT];
    GameTicksCounter mArrowTicks;

    // show panel for a limited time and then automatically hide it
    struct AutoHidePanel
    {
        HUDPanel* mPointer = nullptr;
        float mShowTime = 0.0f;
        float mShowDuration = 0.0f; 
    };
    std::vector<AutoHidePanel> mAutoHidePanels;

    struct ScorePointsText
    {
        std::string mText;
        glm::vec3 mPosition;
        float mShowTime = 0.0f;
    };
    std::deque<ScorePointsText> mScorePointsTexts;
    Font* mScorePointsFont = nullptr;

    // all hud panels
    HUDPanel mTopLeftContainer;
    HUDPanel mTopMiddleContainer;
    HUDPanel mTopRightContainer;

    HUDWeaponPanel mWeaponPanel;
    HUDBigFontMessage mBigFontMessage;
    HUDText mMissionTimers[eMissionTimer_COUNT];
    HUDCarNamePanel mCarNamePanel;
    HUDText mPickupText;
    HUDDistrictNamePanel mDistrictNamePanel;
    HUDWantedLevelPanel mWantedLevelPanel;
    HUDScoresPanel mScoresPanel;
    HUDBonusPanel mBonusPanel;
    HUDPagerMessage mPagerPanel;
    HUDMessageBox mMessageBox;
    HUDPausePanel mPausePanel;
    HUDQuitPanel mQuitPanel;
};