#pragma once

//////////////////////////////////////////////////////////////////////////

#include "FrontendDefs.h"
#include "FrontendPictures.h"
#include "SfxDefs.h"

//////////////////////////////////////////////////////////////////////////

class MainMenuGamestate;

//////////////////////////////////////////////////////////////////////////

class FrontendUi: public GuiScreen
{
protected:

    enum eKeyPromptAlign { eKeyPromptAlign_Left, eKeyPromptAlign_Center, eKeyPromptAlign_Right };

    //////////////////////////////////////////////////////////////////////////
    
    struct KeyPrompt
    {
        std::string mText;
        eKeyPromptAlign mAlign {};
    };

    //////////////////////////////////////////////////////////////////////////

    struct AnimationState
    {
    public:
        void Setup(float fps, int framesCount);
        void Update(float deltaTime, bool enableLoop);
        void Restart();
        void Clear();
        bool Finished() const;
    public:
        float mTimeSinceLastFrame {};
        float mFrameDuration {};
        int mFramesCount {};
        int mFrame {}; // current frame
    };

    //////////////////////////////////////////////////////////////////////////

    struct CityOnMap
    {
    public:
        Font* mFontAnim {};
        AnimationState mAnimState;
        std::string_view mId;
        std::string_view mDisplayName;
        std::vector<std::string> mMissions;
        std::vector<int> mMissionSections;
        Point mAnimPosition;
        Point mNamePosition;
        Point mMissionsPosition;
    };

    //////////////////////////////////////////////////////////////////////////

    class MenuPage
    {
    public:
        virtual ~MenuPage() {}
        virtual void StartMenuPage(FrontendUi& frontend);
        virtual void StopMenuPage(FrontendUi& frontend) {}
        virtual void EnterMenuPage(FrontendUi& frontend);
        virtual void LeaveMenuPage(FrontendUi& frontend) {}
        virtual void UpdateMenuPage(FrontendUi& frontend, float deltaTime) {}
        virtual void DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context);
        virtual void HandleMenuPageInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent);
        virtual void HandleMenuPageInputEvent(FrontendUi& frontend, KeyCharEvent& inputEvent) {}
        virtual bool GetNextMenuPage(eFrontendMenuPage& pageId) const { return false; }
        virtual bool GetPrevMenuPage(eFrontendMenuPage& pageId) const { return false; }
    protected:
        void DrawBackground(FrontendUi& frontend, GuiDrawContext& context);
        void DrawKeyPrompts(FrontendUi& frontend, GuiDrawContext& context);
        // @param flashingPlace: Place of new score, -1 when there is none
        void DrawHighScores(GuiDrawContext& context, const Point& position, int missionSection, int flashingPlace = -1);
        void PlayFrontendSfx(SfxSampleIndex sampleId) const;
        void SetKeyPrompt(eKeyPromptAlign align, std::string_view keyTextId, std::string_view descTextId);
        void ClearKeyPrompts();
    protected:
        const FrontendPicture* mPicBgUpper {};
        const FrontendPicture* mPicBgLower {};
        Font* mFontMenuHead {};
        Font* mFontMenuText {};
        Font* mFontMenuMiss {};
        std::vector<KeyPrompt> mKeyPrompts;
    };

    //////////////////////////////////////////////////////////////////////////

    class MenuPage_Main: public MenuPage
    {
    public:
        enum eMenuItem { eMenuItem_Start, eMenuItem_Players, eMenuItem_Options, eMenuItem_COUNT };
    public:
        void StartMenuPage(FrontendUi& frontend) override;
        void EnterMenuPage(FrontendUi& frontend) override;
        void DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context) override;
        void HandleMenuPageInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent) override;
        bool GetNextMenuPage(eFrontendMenuPage& pageId) const override;
        bool GetPrevMenuPage(eFrontendMenuPage& pageId) const override;
    private:
        void ChangePlayersCount(FrontendUi& frontend, int step);
        void UpdatePlayersItem();
        int GetMenuItemHeight() const;
        int GetMenuItemsCount() const;
        Point GetMenuItemsPosition() const;
        Point GetMenuItemPosition(int itemIndex) const;
    private:
        int mCurrentItemIndex = 0;
        std::vector<std::string> mItems;
    };

    //////////////////////////////////////////////////////////////////////////

    class MenuPage_Settings: public MenuPage
    {
    public:
        enum eMenuItem { eMenuItem_Sound, eMenuItem_Music, eMenuItem_TextSpeed, eMenuItem_MusicMode, eMenuItem_Transparency, eMenuItem_COUNT };
    public:
        void EnterMenuPage(FrontendUi& frontend) override;
        void DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context) override;
        void HandleMenuPageInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent) override;
        bool GetNextMenuPage(eFrontendMenuPage& pageId) const override;
        bool GetPrevMenuPage(eFrontendMenuPage& pageId) const override;
    private:
        void ChangeCurrentItem(int step);
        void ApplyValues() const;
        std::string GetItemText(int itemIndex) const;
    private:
        int mCurrentItemIndex = 0;
        int mValues[eMenuItem_COUNT] {};
        int mOldValues[eMenuItem_COUNT] {}; // to cancel changes
    };

    //////////////////////////////////////////////////////////////////////////

    class MenuPage_SelectPlayer: public MenuPage
    {
    public:
        void StartMenuPage(FrontendUi& frontend) override;
        void EnterMenuPage(FrontendUi& frontend) override;
        void LeaveMenuPage(FrontendUi& frontend) override;
        void DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context) override;
        void UpdateMenuPage(FrontendUi& frontend, float deltaTime) override;
        void HandleMenuPageInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent) override;
        void HandleMenuPageInputEvent(FrontendUi& frontend, KeyCharEvent& inputEvent) override;
        bool GetNextMenuPage(eFrontendMenuPage& pageId) const override;
        bool GetPrevMenuPage(eFrontendMenuPage& pageId) const override;
    private:
        void SetPlayer(FrontendUi& frontend, const PlayableCharacterInfo* characterInfo);
        void SelectNextPlayer(FrontendUi& frontend, int delta);
        void HandleNameInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent);
        void SetNameInput(bool isNameInput);
        void UpdateKeyPrompts();
    private:
        const FrontendPicture* mPicNameBg {};
        const FrontendPicture* mPicPortrait {};
        std::string_view mPlayableCharacterId;
        std::string_view mName;
        std::string mRenamePrompt;
        std::string mNewName;
        bool mIsNameInput {}; // player types new name
        float mFlashingArrowsTime {};
        bool mFlashingArrowsOn {};
    };

    //////////////////////////////////////////////////////////////////////////

    class MenuPage_SelectMission: public MenuPage
    {
    public:
        void StartMenuPage(FrontendUi& frontend) override;
        void EnterMenuPage(FrontendUi& frontend) override;
        void UpdateMenuPage(FrontendUi& frontend, float deltaTime) override;
        void DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context) override;
        void HandleMenuPageInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent) override;
        bool GetNextMenuPage(eFrontendMenuPage& pageId) const override;
        bool GetPrevMenuPage(eFrontendMenuPage& pageId) const override;
    private:
        void SelectNextCity(int delta);
        void SelectNextMission(int delta);
        int GetCitiesOnMapCount() const;
        int GetMissionsCount() const;
    private:
        std::vector<CityOnMap> mCitiesOnMap;
        int mCurrentCityIndex {};
        int mCurrentMissionIndex {};
    };

    //////////////////////////////////////////////////////////////////////////

    class MenuPage_Loading: public MenuPage
    {
    public:
        void ShowError(const std::string& mapName);
        void LeaveMenuPage(FrontendUi& frontend) override { mErrorMessage.clear(); }
        void DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context) override;
        bool GetPrevMenuPage(eFrontendMenuPage& pageId) const override;
    private:
        std::string mErrorMessage;
    };

    //////////////////////////////////////////////////////////////////////////

    class MenuPage_Cutscene: public MenuPage
    {
    public:
        // @returns false if there is no cutscene for this mission
        bool SetMission(FrontendUi& frontend, int missionSection);
        void EnterMenuPage(FrontendUi& frontend) override;
        void LeaveMenuPage(FrontendUi& frontend) override;
        void UpdateMenuPage(FrontendUi& frontend, float deltaTime) override;
        void DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context) override;
        void HandleMenuPageInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent) override;
    private:
        void EndCutscene(FrontendUi& frontend);
    private:
        const FrontendConfig::Cutscene* mCutscene {};
        const FrontendPicture* mPicture {};
        std::vector<Font*> mPartFonts;
        Font* mSubtitleFont {};
        bool mHasSpeech {};
        float mTime {}; // seconds
    };

    //////////////////////////////////////////////////////////////////////////

    class MenuPage_MissionResult: public MenuPage
    {
    public:
        void SetResult(FrontendUi& frontend, const MissionResultInfo& resultInfo);
        bool HasCutscene() const { return mHasCutscene; }
        void EnterMenuPage(FrontendUi& frontend) override;
        void DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context) override;
        void HandleMenuPageInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent) override;
        bool GetNextMenuPage(eFrontendMenuPage& pageId) const override;
        bool GetPrevMenuPage(eFrontendMenuPage& pageId) const override;
    private:
        void DrawCrimes(GuiDrawContext& context);
    private:
        const FrontendPicture* mPicPortrait {};
        int mCrimes[eCrime_COUNT] = {};
        bool mHasCutscene = false;
        int mMissionSection = 0;
        int mHighScorePlace = -1;
        std::string mScoreText;
        std::string mMissionsText;
        std::string mSecretMissionsText;
        std::string mResultText;
    };

    //////////////////////////////////////////////////////////////////////////

    // Game ends after this page
    class MenuPage_EndCredits: public MenuPage
    {
    public:
        void UpdateMenuPage(FrontendUi& frontend, float deltaTime) override;
        void DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context) override;
        void HandleMenuPageInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent) override;
    private:
        float mScrollPosition = -288.0f; // pixels, text starts below the screen
    };

    //////////////////////////////////////////////////////////////////////////

public:
    FrontendUi(MainMenuGamestate& frontendController);
    virtual ~FrontendUi();

    void StartFrontend();
    void StopFrontend();

    void HandleInputEvent(KeyInputEvent& inputEvent);
    void HandleInputEvent(KeyCharEvent& inputEvent);

    void ChangeMenuPage(eFrontendMenuPage pageId);
    void ShowLoadError(const std::string& mapName) { mMenuPage_Loading.ShowError(mapName); }
    void ShowMissionResult(const MissionResultInfo& resultInfo);

    // override GuiScreen
    void UpdateScreen() override;
    void DrawScreen(GuiDrawContext& context) override;
    bool GetScreenCustomScaleFactor(float& scaleFactor) override 
    {
        scaleFactor = mScreenScale;
        return true;
    }
    void OnScreenResolutionChanged() override;

protected:
    void ConfigureScreenArea();

    void DrawLogo(GuiDrawContext& context);
    void DrawKey(GuiDrawContext& context, const Point& position);

    // helpers
    void DrawFrontendPicture(const FrontendPicture* picture, GuiDrawContext& context, const Point& screenPosition);

protected:
    MainMenuGamestate& mFrontendController;

    const Point mReferenceResolution;
    float mScreenScale = 1.0f;

    FrontendPictures mFrontendPictures;
    Font* mFontKey = nullptr;

    AnimationState mLogoAnimState;
    AnimationState mKeyAnimState;

    MenuPage_Main mMenuPage_Main;
    MenuPage_Settings mMenuPage_Settings;
    MenuPage_SelectPlayer mMenuPage_SelectPlayer;
    MenuPage_SelectMission mMenuPage_SelectMission;
    MenuPage_Loading mMenuPage_Loading;
    MenuPage_Cutscene mMenuPage_Cutscene;
    MenuPage_MissionResult mMenuPage_MissionResult;
    MenuPage_EndCredits mMenuPage_EndCredits;

    MenuPage* mMenuPages[eFrontendMenuPage_COUNT];
    MenuPage* mCurrentMenuPage = nullptr;
};

//////////////////////////////////////////////////////////////////////////