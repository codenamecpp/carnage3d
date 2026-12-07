#pragma once

//////////////////////////////////////////////////////////////////////////

#include "FrontendDefs.h"
#include "FrontendPictures.h"

//////////////////////////////////////////////////////////////////////////

class FrontendUi: public GuiScreen
{
protected:

    //////////////////////////////////////////////////////////////////////////
    struct AnimationState
    {
        float mTimeSinceLastFrame {};
        float mFrameDuration {};
        int mFramesCounter {};
    };
    //////////////////////////////////////////////////////////////////////////

    class MenuPage
    {
    public:
        virtual ~MenuPage() {}
        virtual void StartMenuPage(FrontendUi& frontend);
        virtual void StopMenuPage(FrontendUi& frontend) {}
        virtual void EnterMenuPage(FrontendUi& frontend) {}
        virtual void LeaveMenuPage(FrontendUi& frontend) {}
        virtual void UpdateMenuPage(FrontendUi& frontend, float deltaTime) {}
        virtual void DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context);
        virtual void HandleMenuPageInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent);
    protected:
        void DrawBackground(FrontendUi& frontend, GuiDrawContext& context);
    protected:
        const FrontendPicture* mPicBgUpper {};
        const FrontendPicture* mPicBgLower {};
        Font* mFontMenuHead {};
    };

    //////////////////////////////////////////////////////////////////////////

    class MenuPage_Main: public MenuPage
    {
    public:
        void StartMenuPage(FrontendUi& frontend) override;
        void DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context) override;
        void HandleMenuPageInputEvent(FrontendUi& frontend, KeyInputEvent& inputEvent) override;
    private:
        int mCurrentItemIndex = 0;
    };

    //////////////////////////////////////////////////////////////////////////

    class MenuPage_Settings: public MenuPage
    {
    public:

    };

    //////////////////////////////////////////////////////////////////////////

    class MenuPage_SelectPlayer: public MenuPage
    {
    public:

    };

    //////////////////////////////////////////////////////////////////////////

    class MenuPage_SelectMission: public MenuPage
    {
    public:
        void StartMenuPage(FrontendUi& frontend) override;
        void DrawMenuPage(FrontendUi& frontend, GuiDrawContext& context) override;
    private:
        Font* mFontCity1 {};
        Font* mFontCity2 {};
        Font* mFontCity3 {};
        Font* mFontCity4 {};
    };

    //////////////////////////////////////////////////////////////////////////

    class MenuPage_Loading: public MenuPage
    {
    public:

    };

    //////////////////////////////////////////////////////////////////////////

    class MenuPage_EndCredits: public MenuPage
    {
    public:

    };

    //////////////////////////////////////////////////////////////////////////

public:
    FrontendUi(const FrontendConfig& frontendConfig);
    virtual ~FrontendUi();

    void StartFrontend();
    void StopFrontend();

    void HandleInputEvent(KeyInputEvent& inputEvent);

    void ChangeMenuPage(eFrontendMenuPage pageId);

    // override GuiScreen
    void UpdateScreen() override;
    void DrawScreen(GuiDrawContext& context) override;
    bool GetScreenCustomScaleFactor(float& scaleFactor) override 
    {
        scaleFactor = mScreenScale;
        return true;
    }
    void OnScreenResolutionChanged() override;

    const FrontendConfig& GetFrontendConfig() const { return mFrontendConfig; }

protected:
    void ConfigureScreenArea();

    void StartAnimation(AnimationState& animState, float frameDuration);
    void UpdateAnimation(AnimationState& animState, float deltaTime);

    void DrawLogo(GuiDrawContext& context);
    void DrawKey(GuiDrawContext& context, const Point& position);

    // helpers
    void DrawFrontendPicture(const FrontendPicture* picture, GuiDrawContext& context, const Point& screenPosition);

protected:
    const FrontendConfig& mFrontendConfig;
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
    MenuPage_EndCredits mMenuPage_EndCredits;

    MenuPage* mMenuPages[eFrontendMenuPage_COUNT];
    MenuPage* mCurrentMenuPage = nullptr;
};

//////////////////////////////////////////////////////////////////////////