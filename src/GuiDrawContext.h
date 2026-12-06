#pragma once

//////////////////////////////////////////////////////////////////////////

#include "GuiDefs.h"
#include "SpriteBatch.h"

//////////////////////////////////////////////////////////////////////////

class RenderProgram;

//////////////////////////////////////////////////////////////////////////

class GuiDrawContext
{
public:
    GuiDrawContext();

    bool Initialize();
    void Deinit();

    void BeginFrame(const Rect& virtualScreenRect, const GameCamera2D* camera);
    void EndFrame();

    // helpers
    inline int GetScreenSizex() const { return mVirtualScreenRect.w; }
    inline int GetScreenSizey() const { return mVirtualScreenRect.h; }

    inline glm::vec2 ScreenToVirtualPoint(const glm::vec2& screenPoint) const
    {
        return glm::vec2 {
            (screenPoint.x - static_cast<float>(mCamera->mViewportRect.x)) / mUiScale.x,
            (screenPoint.y - static_cast<float>(mCamera->mViewportRect.y)) / mUiScale.y
        };
    }

    inline glm::vec2 VirtualToScreenPoint(const glm::vec2& virtualPoint) const
    {
        return glm::vec2 {
            static_cast<float>(mCamera->mViewportRect.x) + virtualPoint.x * mUiScale.x,
            static_cast<float>(mCamera->mViewportRect.y) + virtualPoint.y * mUiScale.y
        };
    }

    inline Point VirtualSizeToScreen(const glm::vec2& virtualSize) const
    {
        return Point {
            static_cast<int>(std::lround(virtualSize.x * mUiScale.x)),
            static_cast<int>(std::lround(virtualSize.y * mUiScale.y))
        };
    }

    inline glm::vec2 ScreenSizeToVirtual(const Point& screenSize) const
    {
        return glm::vec2 {
            static_cast<float>(screenSize.x) / mUiScale.x,
            static_cast<float>(screenSize.y) / mUiScale.y
        };
    }

    bool EnterChildClipArea(const Rect& rcLocal);
    void LeaveChildClipArea();

    void ConfigureDefaultSpritesPalettesTable(GpuTexture2D* texture);
    void SetDefaultSpritesPalettesTable();
    void SetSpritesPalettesTable(GpuTexture2D* texture);

    void DrawSprite(const Sprite2D& sourceSprite);

    // draw picture quad
    // will break current sprite batch
    void DrawPicture(GpuTexture2D* texture, const TextureRegion& textureRegion, const Rect& screenRect);

private:
    void TransformClipRect(Rect& rectangle) const;

    void SwitchProgram(RenderProgram* renderProgram);
    void SwitchPicTexture(GpuTexture2D* picTexture);
    void Flush();

private:
    const GameCamera2D* mCamera;
    std::vector<Rect> mClipRectsStack;
    SpriteBatch mSpriteBatch;

    TrimeshBuffer mPicsTrimeshBuffer;
    std::vector<Vertex2D> mPicsVertices;
    std::vector<DrawIndex> mPicsIndices;

    GpuTexture2D* mDefaultSpritesPalettesTable = nullptr;
    GpuTexture2D* mCurrentSpritesPalettesTable = nullptr;
    GpuTexture2D* mCurrentPicTexture = nullptr;
    RenderProgram* mCurrentProgram = nullptr;

    Rect mVirtualScreenRect {};
    glm::vec2 mUiScale {1.0f, 1.0f};
};

//////////////////////////////////////////////////////////////////////////