#include "stdafx.h"
#include "Explosion.h"
#include "TimeManager.h"
#include "SpriteManager.h"
#include "DebugRenderer.h"
#include "Pedestrian.h"
#include "Vehicle.h"
#include "GameObjectsManager.h"
#include "CarnageGame.h"
#include "Obstacle.h"
#include "GameObjectHelpers.h"

static const int DrawHeightPixels = 16; // explosion is drawn above hit point
static const int DrawHeightRandomPixels = 15; // max random extra height
static const int TicksPerFrame = 2;
static const int BigSmokeFrame = 9; // big smoke appears with this frame
static const int CarArea = 64; // pixels
static const int PedKillArea = 35; // pixels
static const int PedBurnArea = 60; // pixels
static const int ObjectKickArea = 74; // pixels
static const int ObjectKickSpeed = 10; // pixels per tick
static const int BarrelChainArea = 24; // pixels
static const int BarrelChainHeight = 5; // pixels above barrel

// x and y are tested separately, in whole pixels
static bool IsInArea(const glm::ivec2& offset, int area)
{
    return (std::abs(Convert::FixedToPixels(offset.x)) <= area) && (std::abs(Convert::FixedToPixels(offset.y)) <= area);
}

Explosion::Explosion(Pedestrian* causer) 
    : GameObject(eGameObjectClass_Explosion, GAMEOBJECT_ID_NULL)
    , mExplosionCauser(causer)
{
}

void Explosion::UpdateFrame()
{
    float deltaTime = gTimeManager.mGameFrameDelta;
    const int prevFrame = mAnimationState.mFrameCursor;
    if (mAnimationState.UpdateFrame(deltaTime))
    {
        gSpriteManager.GetExplosionTexture(mAnimationState.GetSpriteIndex(), mDrawSprite);
        RefreshDrawSprite();

        if ((mAnimationState.mFrameCursor != prevFrame) && (mAnimationState.mFrameCursor == BigSmokeFrame))
        {
            glm::vec3 currentPosition = mTransform.mPosition;
            // create smoke effect
            Decoration* bigSmoke = gGameObjectsManager.CreateBigSmoke(currentPosition);
            debug_assert(bigSmoke);
        }
    }

    if (mUpdatesCounter == 0)
    {
        DamagePedsNearby();
        PushObjectsNearby();
        BreakCratesNearby();
        DamageCarsNearby();
    }

    if (!mAnimationState.IsActive())
    {
        MarkForDeletion();
    }

    ++mUpdatesCounter;
}

void Explosion::DebugDraw(DebugRenderer& debugRender)
{
    float carAreaSize = Convert::PixelsToMeters(CarArea * 2);
    debugRender.DrawCube(mTransform.mPosition, glm::vec3(carAreaSize, 0.0f, carAreaSize), Color32_Red, false);
}

void Explosion::HandleSpawn()
{
    mRemapClut = 0;
    mUpdatesCounter = 0;

    mDrawSprite.mDrawOrder = eSpriteDrawOrder_Explosion;

    mCenter = Convert::MetersToFixed(mTransform.GetPosition2());
    mCenterLayer = (int) Convert::MetersToMapUnits(mTransform.mPosition.y);

    glm::vec3 position = mTransform.mPosition;
    position.y += Convert::PixelsToMeters(DrawHeightPixels + gCarnageGame.mGameRand.generate_int(DrawHeightRandomPixels));
    position.y = std::min(position.y, Convert::MapUnitsToMeters(MAP_LAYERS_COUNT));
    SetTransform(position, mTransform.mOrientation);

    // last frame is not shown
    mAnimationState.Clear();
    mAnimationState.mAnimDesc.SetFrames(0, gSpriteManager.GetExplosionFramesCount() - 1);
    mAnimationState.PlayAnimation(eSpriteAnimLoop_FromStart, eSpriteAnimMode_Normal, GTA_TICKS_PER_SECOND / TicksPerFrame);
    mAnimationState.SetMaxRepeatCycles(1);

    gSpriteManager.GetExplosionTexture(0, mDrawSprite);
    RefreshDrawSprite();

    StartGameObjectSound(0, eSfxSampleType_Level, SfxLevel_HugeExplosion, SfxFlags_RandomPitch);
}

void Explosion::DamagePedsNearby()
{
    for (Pedestrian* pedestrian: gGameObjectsManager.mPedestriansList)
    {
        if (pedestrian->mCurrentCar || (pedestrian->mPhysicsBody == nullptr) || pedestrian->IsDead() || pedestrian->IsMarkedForDeletion())
            continue;

        // pedestrian is at most one layer above explosion
        int pedestrianLayer = (int) Convert::MetersToMapUnits(pedestrian->mPhysicsBody->mPositionY);
        if (pedestrianLayer > (mCenterLayer + 1))
            continue;

        glm::ivec2 offset = GetOffsetTo(pedestrian->mTransform.GetPosition2());
        if (!IsInArea(offset, PedBurnArea))
            continue;

        const bool isKilled = IsInArea(offset, PedKillArea);
        if (!pedestrian->IsAttachedToObject())
        {
            // pedestrian turns away from explosion, only fire start uses exact direction
            const bool isFireStart = !isKilled && !pedestrian->IsBurn();
            pedestrian->SetOrientation(glm::vec2(isFireStart ? offset : glm::sign(offset)));
        }

        DamageInfo damageInfo;
        if (isKilled)
        {
            damageInfo.SetExplosionDamage(this);
        }
        else
        {
            damageInfo.SetFireDamage(this);
        }
        pedestrian->ReceiveDamage(damageInfo);
    }
}

void Explosion::PushObjectsNearby()
{
    for (GameObject* gameObject: gGameObjectsManager.mAllObjects)
    {
        Obstacle* obstacle = ToObstacle(gameObject);
        if ((obstacle == nullptr) || obstacle->IsMarkedForDeletion() || obstacle->IsAttachedToObject() || (obstacle->GetObjectType() == GameObjectType_Crate))
            continue;

        glm::ivec2 offset = GetOffsetTo(obstacle->mTransform.GetPosition2());
        if (!IsInArea(offset, ObjectKickArea))
            continue;

        obstacle->Kick(ObjectKickSpeed, Convert::VectorToFix16(offset));

        // standing barrel explodes later
        if ((obstacle->GetObjectType() == GameObjectType_Barrel2) && IsInArea(offset, BarrelChainArea) && obstacle->IsStanding())
        {
            obstacle->LieDown();
            glm::vec3 position = obstacle->mTransform.mPosition;
            position.y += Convert::PixelsToMeters(BarrelChainHeight);
            gGameObjectsManager.AddDelayedExplosion(mExplosionCauser, position);
        }
    }
}

void Explosion::BreakCratesNearby()
{
    // crates break in area of 6x6 blocks, area starts at even block
    const int areaSize = 6;
    const glm::ivec2 explosionBlock = Convert::MetersToMapUnits(mTransform.GetPosition2());
    const glm::ivec2 areaStart = (explosionBlock / 2 - 1) * 2;

    for (size_t i = 0, NumElements = gGameObjectsManager.mAllObjects.size(); i < NumElements; ++i)
    {
        Crate* crate = ToCrate(gGameObjectsManager.mAllObjects[i]);
        if (crate == nullptr)
            continue;

        const glm::ivec2 crateBlock = Convert::MetersToMapUnits(crate->mTransform.GetPosition2());
        const glm::ivec2 offset = crateBlock - areaStart;
        if ((offset.x >= 0) && (offset.x < areaSize) && (offset.y >= 0) && (offset.y < areaSize))
        {
            crate->Break();
        }
    }
}

void Explosion::DamageCarsNearby()
{
    for (Vehicle* currentCar: gGameObjectsManager.mVehiclesList)
    {
        if (currentCar->IsMarkedForDeletion() || currentCar->IsModelCar() || !IsInArea(GetOffsetTo(currentCar->mTransform.GetPosition2()), CarArea))
            continue;

        DamageInfo damageInfo;
        damageInfo.SetExplosionChainDamage(this);
        currentCar->ReceiveDamage(damageInfo);
    }
}

glm::ivec2 Explosion::GetOffsetTo(const glm::vec2& position) const
{
    return Convert::MetersToFixed(position) - mCenter;
}
