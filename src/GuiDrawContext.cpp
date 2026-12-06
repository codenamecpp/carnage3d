#include "stdafx.h"
#include "GuiDrawContext.h"
#include "RenderingManager.h"

//////////////////////////////////////////////////////////////////////////

static const GameCamera2D sDummyCamera;

const int NumIndicesPerPic = 6;
const int NumVerticesPerPic = 4;
const int MaxPicsBufferSize = 128;
const int MaxPicsVertices = MaxPicsBufferSize * NumVerticesPerPic;
const int MaxPicsIndices = MaxPicsBufferSize * NumIndicesPerPic;

//////////////////////////////////////////////////////////////////////////

GuiDrawContext::GuiDrawContext()
    : mCamera(&sDummyCamera)
    , mVirtualScreenRect()
{
}

bool GuiDrawContext::Initialize()
{
    if (!mSpriteBatch.Initialize())
    {
        cxx_assert(false);
        return false;
    }
    mPicsVertices.reserve(MaxPicsVertices);
    mPicsIndices.reserve(MaxPicsIndices);
    return true;
}

void GuiDrawContext::Deinit()
{
    mSpriteBatch.Deinit();
    mPicsTrimeshBuffer.Deinit();
    mPicsVertices.clear();
    mPicsIndices.clear();
    mClipRectsStack.clear();
    mDefaultSpritesPalettesTable = nullptr;
    mCurrentSpritesPalettesTable = nullptr;
    mCurrentPicTexture = nullptr;
    mCurrentProgram = nullptr;
}

void GuiDrawContext::BeginFrame(const Rect& virtualScreenRect, const GameCamera2D* camera)
{
    mVirtualScreenRect = virtualScreenRect;

    debug_assert(mVirtualScreenRect.w > 0.0f);
    debug_assert(mVirtualScreenRect.h > 0.0f);

    mSpriteBatch.BeginBatch(SpriteBatch::DepthAxis_Z, eSpritesSortMode_None);

    if (camera)
    {
        mCamera = camera;
    }
    // compute ui scale
    mUiScale.x = (mVirtualScreenRect.w > 0.0f) ? (static_cast<float>(mCamera->mViewportRect.w) / mVirtualScreenRect.w) : 1.0f;
    mUiScale.y = (mVirtualScreenRect.h > 0.0f) ? (static_cast<float>(mCamera->mViewportRect.h) / mVirtualScreenRect.h) : 1.0f;

    gGraphicsDevice.SetViewportRect(mCamera->mViewportRect);

    SwitchProgram(&gRenderManager.mSpritesProgram);

    gGraphicsDevice.BindTexture(eTextureUnit_0, (GpuTexture2D*) nullptr);
    gGraphicsDevice.BindTexture(eTextureUnit_2, (GpuTexture2D*) nullptr);
    gGraphicsDevice.BindTexture(eTextureUnit_3, mCurrentSpritesPalettesTable);
}

void GuiDrawContext::EndFrame()
{
    Flush();

    SwitchPicTexture(nullptr);
    SwitchProgram(nullptr);

    mCamera = &sDummyCamera;
}

bool GuiDrawContext::EnterChildClipArea(const Rect& rcLocal)
{
    Rect newCliprect = rcLocal;
    TransformClipRect(newCliprect);

    Rect currentCliprect = gGraphicsDevice.mScissorBox;

    newCliprect = newCliprect.GetIntersection(currentCliprect);
    if (newCliprect.h < 1 || newCliprect.w < 1)
        return false;

    mClipRectsStack.push_back(currentCliprect);
    if (newCliprect != currentCliprect)
    {
        Flush();
        gGraphicsDevice.SetScissorRect(newCliprect);
    }
    return true;
}

void GuiDrawContext::LeaveChildClipArea()
{
    if (mClipRectsStack.empty())
    {
        debug_assert(false);
        return;
    }

    Rect prevCliprect = mClipRectsStack.back();
    mClipRectsStack.pop_back();

    Rect currentCliprect = gGraphicsDevice.mScissorBox;

    if (currentCliprect != prevCliprect)
    {
        Flush();
        gGraphicsDevice.SetScissorRect(prevCliprect);
    }
}

void GuiDrawContext::ConfigureDefaultSpritesPalettesTable(GpuTexture2D* texture)
{
    mDefaultSpritesPalettesTable = texture;
}

void GuiDrawContext::SetDefaultSpritesPalettesTable()
{
    SetSpritesPalettesTable(mDefaultSpritesPalettesTable);
}

void GuiDrawContext::SetSpritesPalettesTable(GpuTexture2D* texture)
{
    if (texture == mCurrentSpritesPalettesTable)
        return;

    Flush();

    mCurrentSpritesPalettesTable = texture;
    gGraphicsDevice.BindTexture(eTextureUnit_3, mCurrentSpritesPalettesTable);
}

void GuiDrawContext::DrawSprite(const Sprite2D& sourceSprite)
{
    SwitchProgram(&gRenderManager.mSpritesProgram);
    mSpriteBatch.DrawSprite(sourceSprite);
}

void GuiDrawContext::DrawPicture(GpuTexture2D* texture, const TextureRegion& textureRegion, const Rect& screenRect)
{
    SwitchProgram(&gRenderManager.mGuiTexColorProgram);
    SwitchPicTexture(texture);

    bool needFlush = ((mPicsIndices.size() + NumIndicesPerPic) > MaxPicsIndices) ||
        ((mPicsVertices.size() + NumVerticesPerPic) > MaxPicsVertices);

    if (needFlush)
    {
        Flush();
    }

    const int vertexOffset = mPicsVertices.size();
    mPicsVertices.resize(vertexOffset + NumVerticesPerPic);

    Vertex2D* vertexData = mPicsVertices.data() + vertexOffset;
    vertexData[0].mColor = Color32_White;
    vertexData[0].mPosition.x = screenRect.x * 1.0f;
    vertexData[0].mPosition.y = screenRect.y * 1.0f;
    vertexData[0].mTexcoord.x = textureRegion.mU0;
    vertexData[0].mTexcoord.y = textureRegion.mV0;
    vertexData[1].mColor = Color32_White;
    vertexData[1].mPosition.x = vertexData[0].mPosition.x + screenRect.w * 1.0f;
    vertexData[1].mPosition.y = vertexData[0].mPosition.y;
    vertexData[1].mTexcoord.x = textureRegion.mU1;
    vertexData[1].mTexcoord.y = textureRegion.mV0;
    vertexData[2].mColor = Color32_White;
    vertexData[2].mPosition.x = vertexData[0].mPosition.x;
    vertexData[2].mPosition.y = vertexData[0].mPosition.y + screenRect.h * 1.0f;
    vertexData[2].mTexcoord.x = textureRegion.mU0;
    vertexData[2].mTexcoord.y = textureRegion.mV1;
    vertexData[3].mColor = Color32_White;
    vertexData[3].mPosition.x = vertexData[1].mPosition.x;
    vertexData[3].mPosition.y = vertexData[2].mPosition.y;
    vertexData[3].mTexcoord.x = textureRegion.mU1;
    vertexData[3].mTexcoord.y = textureRegion.mV1;

    const int indexOffset = mPicsIndices.size();
    mPicsIndices.resize(indexOffset + NumIndicesPerPic);

    DrawIndex* indexData = mPicsIndices.data() + indexOffset;
    indexData[0] = vertexOffset + 0;
    indexData[1] = vertexOffset + 1;
    indexData[2] = vertexOffset + 2;
    indexData[3] = vertexOffset + 1;
    indexData[4] = vertexOffset + 2;
    indexData[5] = vertexOffset + 3;
}

void GuiDrawContext::TransformClipRect(Rect& rectangle) const
{
    // assume logical rectangle, (0..mVirtualScreenRect)

    rectangle.x = mCamera->mViewportRect.x + (int)std::lround(rectangle.x * mUiScale.x);
    rectangle.y = mCamera->mViewportRect.y + (int)std::lround(rectangle.y * mUiScale.y);
    rectangle.w = static_cast<int>(std::lround(rectangle.w * mUiScale.x));
    rectangle.h = static_cast<int>(std::lround(rectangle.h * mUiScale.y));

    rectangle.y = gGraphicsDevice.mScreenResolution.y - (rectangle.y + rectangle.h);
}

void GuiDrawContext::SwitchProgram(RenderProgram* renderProgram)
{
    if (mCurrentProgram == renderProgram)
        return;

    Flush();

    if (mCurrentProgram)
    {
        mCurrentProgram->Deactivate();
    }
    mCurrentProgram = renderProgram;
    if (mCurrentProgram)
    {
        mCurrentProgram->Activate();
        mCurrentProgram->UploadCameraTransformMatrices(*mCamera);
    }
}

void GuiDrawContext::SwitchPicTexture(GpuTexture2D* picTexture)
{
    if (mCurrentPicTexture == picTexture)
        return;

    Flush();

    mCurrentPicTexture = picTexture;
    gGraphicsDevice.BindTexture(eTextureUnit_0, mCurrentPicTexture);
}

void GuiDrawContext::Flush()
{
    mSpriteBatch.Flush();

    if (!mPicsVertices.empty())
    {
        mPicsTrimeshBuffer.SetVertices(mPicsVertices.size() * Sizeof_Vertex2D, mPicsVertices.data());
        mPicsTrimeshBuffer.SetIndices(mPicsIndices.size() * Sizeof_DrawIndex, mPicsIndices.data());
        mPicsTrimeshBuffer.Bind(Vertex2D_Format::Get());
        gGraphicsDevice.RenderIndexedPrimitives(ePrimitiveType_Triangles, eIndicesType_i32, 0, mPicsIndices.size());
        mPicsVertices.clear();
        mPicsIndices.clear();
    }
}
