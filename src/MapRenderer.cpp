#include "stdafx.h"
#include "MapRenderer.h"
#include "RenderingManager.h"
#include "GpuBuffer.h"
#include "CarnageGame.h"
#include "SpriteManager.h"
#include "GpuTexture2D.h"
#include "GameCheatsWindow.h"
#include "PhysicsBody.h"
#include "PhysicsManager.h"
#include "Pedestrian.h"
#include "Vehicle.h"
#include "TrafficManager.h"

//////////////////////////////////////////////////////////////////////////

void MapRenderStats::FrameBegin()
{
    mBlockChunksDrawnCount = 0;
    mSpritesDrawnCount = 0;

    ++mRenderFramesCounter;
}

void MapRenderStats::FrameEnd()
{
}

//////////////////////////////////////////////////////////////////////////

bool MapRenderer::Initialize()
{
    mCityMeshBufferV = gGraphicsDevice.CreateBuffer(eBufferContent_Vertices);
    debug_assert(mCityMeshBufferV);

    mCityMeshBufferI = gGraphicsDevice.CreateBuffer(eBufferContent_Indices);
    debug_assert(mCityMeshBufferI);

    if (mCityMeshBufferV == nullptr || mCityMeshBufferI == nullptr)
        return false;

    if (!mSpriteBatch.Initialize())
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot initialize sprites batch");
        return false;
    }

    return true;
}

void MapRenderer::Deinit()
{
    mSpriteBatch.Deinit();
    if (mCityMeshBufferV)
    {
        gGraphicsDevice.DestroyBuffer(mCityMeshBufferV);
        mCityMeshBufferV = nullptr;
    }

    if (mCityMeshBufferI)
    {
        gGraphicsDevice.DestroyBuffer(mCityMeshBufferI);
        mCityMeshBufferI = nullptr;
    }
}

void MapRenderer::RenderFrameBegin()
{
    mRenderStats.FrameBegin();

    // pre draw game objects
    for (GameObject* gameObject: gGameObjectsManager.mAllObjects)
    {
        if (gameObject->IsAttachedToObject())
            continue;

        PreDrawGameObject(gameObject);
    }
}

void MapRenderer::RenderFrameEnd()
{
    mRenderStats.FrameEnd();
}

void MapRenderer::PreDrawGameObject(GameObject* gameObject)
{
    if (gameObject->IsMarkedForDeletion() || gameObject->IsInvisibleFlag())
        return;

    // process attached objects
    for (GameObject* currAttachment: gameObject->mAttachedObjects)
    {
        PreDrawGameObject(currAttachment);
    }
}

void MapRenderer::RenderFrame(GameCamera* renderview)
{
    debug_assert(renderview);

    gGraphicsDevice.BindTexture(eTextureUnit_3, gSpriteManager.mPalettesTable);
    gGraphicsDevice.BindTexture(eTextureUnit_2, gSpriteManager.mPaletteIndicesTable);

    if (gGameCheatsWindow.mEnableDrawCityMesh)
    {
        DrawCityMesh(renderview);
    }

    mSpriteBatch.BeginBatch(SpriteBatch::DepthAxis_Y, eSpritesSortMode_HeightAndDrawOrder);

    // collect and render game objects sprites
    for (GameObject* gameObject: gGameObjectsManager.mAllObjects)
    {
        // attached objects must be drawn after the object to which they are attached
        if (gameObject->IsAttachedToObject())
            continue;

        DrawGameObject(renderview, gameObject);
    }

    gRenderManager.mSpritesProgram.Activate();
    gRenderManager.mSpritesProgram.UploadCameraTransformMatrices(*renderview);

    RenderStates renderStates = RenderStates()
        .Disable(RenderStateFlags_FaceCulling)
        .Disable(RenderStateFlags_DepthWrite)
        .SetAlphaBlend(eBlendMode_Alpha);
    gGraphicsDevice.SetRenderStates(renderStates);

    mSpriteBatch.Flush();

    gRenderManager.mSpritesProgram.Deactivate();
}

void MapRenderer::DrawGameObject(GameCamera* renderview, GameObject* gameObject)
{
    if (gameObject->IsMarkedForDeletion() || gameObject->IsInvisibleFlag())
        return;

    bool debugSkipDraw = 
        (!gGameCheatsWindow.mEnableDrawPedestrians && gameObject->IsPedestrianClass()) ||
        (!gGameCheatsWindow.mEnableDrawVehicles && gameObject->IsVehicleClass()) ||
        (!gGameCheatsWindow.mEnableDrawObstacles && gameObject->IsObstacleClass()) ||
        (!gGameCheatsWindow.mEnableDrawDecorations && gameObject->IsDecorationClass());

    // detect if gameobject is visible on screen
    if (!debugSkipDraw && gameObject->IsOnScreen(renderview->mOnScreenMapArea))
    {
        mSpriteBatch.DrawSprite(gameObject->mDrawSprite);

        ++mRenderStats.mSpritesDrawnCount;
        gameObject->mLastRenderFrame = mRenderStats.mRenderFramesCounter;
    }

    // draw attached objects
    for (GameObject* currAttachment: gameObject->mAttachedObjects)
    {
        DrawGameObject(renderview, currAttachment);
    }
}

void MapRenderer::DebugDraw(DebugRenderer& debugRender)
{
    for (GameObject* gameObject: gGameObjectsManager.mAllObjects)
    {
        // check if gameobject was on screen in current frame
        if (gameObject->mLastRenderFrame != mRenderStats.mRenderFramesCounter)
            continue;

        gameObject->DebugDraw(debugRender);
    }
}

void MapRenderer::DrawCityMesh(GameCamera* renderview)
{
    RenderStates cityMeshRenderStates;

    gGraphicsDevice.SetRenderStates(cityMeshRenderStates);

    gRenderManager.mCityMeshProgram.Activate();
    gRenderManager.mCityMeshProgram.UploadCameraTransformMatrices(*renderview);

    if (mCityMeshBufferV && mCityMeshBufferI)
    {
        gGraphicsDevice.BindVertexBuffer(mCityMeshBufferV, CityVertex3D_Format::Get());
        gGraphicsDevice.BindIndexBuffer(mCityMeshBufferI);
        gGraphicsDevice.BindTexture(eTextureUnit_0, gSpriteManager.mBlocksTextureArray);
        gGraphicsDevice.BindTexture(eTextureUnit_1, gSpriteManager.mBlocksIndicesTable);

        for (const MapBlocksChunk& currChunk: mMapBlocksChunks)
        {
            if (!renderview->mFrustum.contains(currChunk.mBounds))
                continue;

            gGraphicsDevice.RenderIndexedPrimitives(ePrimitiveType_Triangles, eIndicesType_i32, 
                currChunk.mIndicesStart * Sizeof_DrawIndex, currChunk.mIndicesCount);

            ++mRenderStats.mBlockChunksDrawnCount;
        }
    }
    gRenderManager.mCityMeshProgram.Deactivate();
}

void MapRenderer::BuildMapMesh()
{
    CityMeshData blocksMesh;
    for (int ichunk = 0; ichunk < BlocksBatchCount; ++ichunk)
    {
        const Rect mapArea = GetChunkArea(ichunk);

        unsigned int prevVerticesCount = blocksMesh.mBlocksVertices.size();
        unsigned int prevIndicesCount = blocksMesh.mBlocksIndices.size();

        MapBlocksChunk& currChunk = mMapBlocksChunks[ichunk];
        currChunk.mBounds.mMin = glm::vec3 { mapArea.x * METERS_PER_MAP_UNIT, 0.0f, mapArea.y * METERS_PER_MAP_UNIT };
        currChunk.mBounds.mMax = glm::vec3 { 
            (mapArea.x + mapArea.w) * METERS_PER_MAP_UNIT, MAP_LAYERS_COUNT * METERS_PER_MAP_UNIT, 
            (mapArea.y + mapArea.h) * METERS_PER_MAP_UNIT};

        currChunk.mVerticesStart = prevVerticesCount;
        currChunk.mIndicesStart = prevIndicesCount;

        // append new geometry
        GameMapHelpers::BuildMapMesh(gGameMap, mapArea, blocksMesh);

        currChunk.mVerticesCount = blocksMesh.mBlocksVertices.size() - prevVerticesCount;
        currChunk.mIndicesCount = blocksMesh.mBlocksIndices.size() - prevIndicesCount;
        currChunk.mMaxIndicesCount = currChunk.mIndicesCount + ExtraFacesPerBatch * 6;

        blocksMesh.mBlocksVertices.resize(blocksMesh.mBlocksVertices.size() + ExtraFacesPerBatch * 4);
        blocksMesh.mBlocksIndices.resize(blocksMesh.mBlocksIndices.size() + ExtraFacesPerBatch * 6);
    }

    // upload map geometry to video memory
    int totalVertexDataBytes = blocksMesh.mBlocksVertices.size() * Sizeof_CityVertex3D;
    int totalIndexDataBytes = blocksMesh.mBlocksIndices.size() * Sizeof_DrawIndex;

    // upload vertex data
    mCityMeshBufferV->Setup(eBufferUsage_Static, totalVertexDataBytes, nullptr);
    if (void* pdata = mCityMeshBufferV->Lock(BufferAccess_Write))
    {
        memcpy(pdata, blocksMesh.mBlocksVertices.data(), totalVertexDataBytes);
        mCityMeshBufferV->Unlock();
    }

    // upload index data
    mCityMeshBufferI->Setup(eBufferUsage_Static, totalIndexDataBytes, nullptr);
    if (void* pdata = mCityMeshBufferI->Lock(BufferAccess_Write))
    {
        memcpy(pdata, blocksMesh.mBlocksIndices.data(), totalIndexDataBytes);
        mCityMeshBufferI->Unlock();
    }
}

Rect MapRenderer::GetChunkArea(int chunkIndex)
{
    return Rect {
        (chunkIndex % BlocksBatchesPerSide) * BlocksBatchDims - ExtraBlocksPerSide,
        (chunkIndex / BlocksBatchesPerSide) * BlocksBatchDims - ExtraBlocksPerSide,
        BlocksBatchDims,
        BlocksBatchDims };
}

void MapRenderer::UpdateMapMesh(int coordx, int coordy)
{
    const int chunkIndex = ((coordy + ExtraBlocksPerSide) / BlocksBatchDims) * BlocksBatchesPerSide + ((coordx + ExtraBlocksPerSide) / BlocksBatchDims);
    MapBlocksChunk& chunk = mMapBlocksChunks[chunkIndex];

    CityMeshData chunkMesh;
    GameMapHelpers::BuildMapMesh(gGameMap, GetChunkArea(chunkIndex), chunkMesh);
    if (chunkMesh.mBlocksIndices.empty() || (chunkMesh.mBlocksIndices.size() > chunk.mMaxIndicesCount))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot update map mesh at %d,%d", coordx, coordy);
        return;
    }

    for (DrawIndex& currIndex: chunkMesh.mBlocksIndices)
    {
        currIndex += chunk.mVerticesStart;
    }
    chunk.mVerticesCount = chunkMesh.mBlocksVertices.size();
    chunk.mIndicesCount = chunkMesh.mBlocksIndices.size();
    mCityMeshBufferV->SubData(chunk.mVerticesStart * Sizeof_CityVertex3D, chunk.mVerticesCount * Sizeof_CityVertex3D, chunkMesh.mBlocksVertices.data());
    mCityMeshBufferI->SubData(chunk.mIndicesStart * Sizeof_DrawIndex, chunk.mIndicesCount * Sizeof_DrawIndex, chunkMesh.mBlocksIndices.data());
}
