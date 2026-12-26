#include "stdafx.h"
#include "Decoration.h"
#include "TimeManager.h"
#include "SpriteManager.h"
#include "AiManager.h"
#include "GameObjectHelpers.h"
#include "GameObjectsManager.h"
#include "Pedestrian.h"
#include "PhysicsManager.h"
#include "Vehicle.h"
#include "GameObjectsManager.h"

static const int FireHalfSize = 4; // pixels
static const int FireCarDamage = 5; // each tick
static const int BloodPoolFrame = 4; // frame of first blood that makes pool
static const float BloodTimeWithoutBody = 43.0f; // seconds

Decoration::Decoration(GameObjectID id, GameObjectInfo* gameObjectDesc) 
    : GameObject(eGameObjectClass_Decoration, id)
    , mMoveVelocity()
    , mAnimationState()
{
    if (gameObjectDesc)
    {
        mAnimationState.mAnimDesc = gameObjectDesc->mAnimationData;
        mDrawSprite.mDrawOrder = gameObjectDesc->mDrawOrder;
        mObjectType = gameObjectDesc->mObjectType;
        mObjectFlags = gameObjectDesc->mFlags;
        mDrawSprite.mTranslucent = (mObjectFlags & GameObjectFlags_Translucent) != 0;
    }
}

void Decoration::UpdateFrame()
{
    float deltaTime = gTimeManager.mGameFrameDelta;
    const int prevFrame = mAnimationState.mFrameCursor;
    if (mAnimationState.UpdateFrame(deltaTime))
    {
        SetSprite(mAnimationState.GetSpriteIndex(), 0);

        const bool isNewFrame = (mAnimationState.mFrameCursor != prevFrame);
        if (isNewFrame && (mObjectType == GameObjectType_FirstBlood) && (mAnimationState.mFrameCursor == BloodPoolFrame))
        {
            gGameObjectsManager.CreateBlood(GameObjectType_BloodPool, mTransform.mPosition, mOwner);
        }
    }

    glm::vec3 newPosition = mTransform.mPosition + (mMoveVelocity * deltaTime);
    if (newPosition != mTransform.mPosition)
    {
        SetTransform(newPosition, mTransform.mOrientation);
    }

    if (mLifeDuration > 0 && !mAnimationState.IsActive())
    {
        MarkForDeletion();
    }

    if (IsFire())
    {
        UpdateFire();
    }

    if ((mObjectType == GameObjectType_BloodPool) || (mObjectType == GameObjectType_BloodSmear))
    {
        UpdateBlood();
    }
}

void Decoration::UpdateBlood()
{
    if (mOwner && (mOwner->IsDead() || mOwner->IsDies()))
        return;

    mTimeWithoutBody += gTimeManager.mGameFrameDelta;
    if (mTimeWithoutBody > BloodTimeWithoutBody)
    {
        MarkForDeletion();
    }
}

void Decoration::UpdateFire()
{
    mFireTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mFireTicks.NextTick())
    {
        gAiManager.ScarePedestrians(mTransform.mPosition, nullptr);
        if (mAnimationState.mFrameCursor == 0)
        {
            if (Decoration* smoke = gGameObjectsManager.CreateSmoke(mTransform.mPosition, mTransform.mOrientation))
            {
                smoke->SetMinSortHeight(GetSortHeight() + Convert::PixelsToMeters(1)); // above fire
            }
        }
        if (IsAttachedToObject())
            continue;

        DamageInfo damageInfo;
        damageInfo.SetFireDamage(nullptr);
        damageInfo.mVehicleDamage = FireCarDamage;
        damageInfo.mVehicleDamageDurable = FireCarDamage;

        PhysicsQueryResult queryResult;
        gPhysics.QueryObjectsWithinBox(mTransform.mPosition, glm::vec2(Convert::PixelsToMeters(FireHalfSize)), queryResult, CollisionGroup_Pedestrian | CollisionGroup_Car);
        for (int icurr = 0; icurr < queryResult.mElementsCount; ++icurr)
        {
            queryResult.mElements[icurr].mPhysicsObject->mGameObject->ReceiveDamage(damageInfo);
        }
    }
}

bool Decoration::IsFire() const
{
    return (mObjectType == GameObjectType_Fire1) || (mObjectType == GameObjectType_Fire2) || (mObjectType == GameObjectType_LFire);
}

void Decoration::DebugDraw(DebugRenderer& debugRender)
{
}

void Decoration::HandleSpawn()
{
    mRemapClut = 0;

    mAnimationState.ClearState();
    mAnimationState.PlayAnimation(eSpriteAnimLoop_FromStart);

    SetSprite(mAnimationState.GetSpriteIndex(), 0);
}

void Decoration::SetLifeDuration(int numCycles)
{
    mLifeDuration = numCycles;
    mAnimationState.SetMaxRepeatCycles(numCycles);
}

void Decoration::SetAnimationFrame(int frameIndex)
{
    mAnimationState.mFrameCursor = frameIndex;
    SetSprite(mAnimationState.GetSpriteIndex(), 0);
}

void Decoration::ShowFrame(int frameIndex)
{
    mAnimationState.StopAnimation();
    SetAnimationFrame(frameIndex);
}

void Decoration::PlayOnce()
{
    mAnimationState.ClearState();
    mAnimationState.PlayAnimation(eSpriteAnimLoop_None);
    SetSprite(mAnimationState.GetSpriteIndex(), 0);
}

void Decoration::SetAnimationPaused(bool isPaused)
{
    if (isPaused)
    {
        mAnimationState.PauseAnimation();
    }
    else
    {
        mAnimationState.ContinueAnimation();
    }
}

float Decoration::GetAnimationCycleProgress() const
{
    int framesCount = mAnimationState.mAnimDesc.GetFramesCount();
    if (framesCount == 0)
        return 0.0f;

    float framePosition = mAnimationState.mFrameCursor + mAnimationState.mFrameTime * mAnimationState.mAnimDesc.mFrameRate;
    return framePosition / framesCount;
}

void Decoration::SetDrawOrder(eSpriteDrawOrder drawOrder)
{
    mDrawSprite.mDrawOrder = drawOrder;
}

void Decoration::SetOwner(Pedestrian* owner)
{
    mOwner = owner;
}

int Decoration::GetObjectType() const
{
    return mObjectType;
}

bool Decoration::IsSkidMark() const
{
    return (mObjectType == GameObjectType_SkidMark) || (mObjectType == GameObjectType_BloodSkidMark) || (mObjectType == GameObjectType_DirtSkidMark);
}

void Decoration::SetScale(float scale)
{
    mDrawSprite.mScale = scale;
    RefreshDrawSprite();
}

void Decoration::SetMoveVelocity(const glm::vec3& moveVelocity)
{
    mMoveVelocity = moveVelocity;
}
