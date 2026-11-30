#include "stdafx.h"
#include "Explosion.h"
#include "TimeManager.h"
#include "SpriteManager.h"
#include "DebugRenderer.h"
#include "PhysicsManager.h"
#include "Pedestrian.h"
#include "Vehicle.h"
#include "BroadcastEventsManager.h"
#include "GameObjectsManager.h"
#include "AudioManager.h"
#include "CarnageGame.h"

static const int DrawHeightPixels = 16; // explosion is drawn above hit point
static const int DrawHeightRandomPixels = 15; // max random extra height
static const int TicksPerFrame = 2;
static const int BigSmokeFrame = 9; // big smoke appears with this frame

Explosion::Explosion(GameObject* explodingObject, Pedestrian* causer, eExplosionType explosionType) 
    : GameObject(eGameObjectClass_Explosion, GAMEOBJECT_ID_NULL)
    , mExplosionType(explosionType)
    , mExplodingObject(explodingObject)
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
        if (mExplosionType == eExplosionType_Rocket)
        {
            DamageObjectInContact();
        }
        DamageCarsNearby();
        DamagePedsNearby(mExplosionType == eExplosionType_Rocket);
    }

    if (!mAnimationState.IsActive())
    {
        MarkForDeletion();
    }

    ++mUpdatesCounter;
}

void Explosion::DebugDraw(DebugRenderer& debugRender)
{
    float damageRadius = gGameParams.mExplosionRadius;
    debugRender.DrawSphere(mTransform.mPosition, damageRadius, Color32_Red, false);
}

void Explosion::HandleSpawn()
{
    mRemapClut = 0;
    mUpdatesCounter = 0;

    mDrawSprite.mDrawOrder = eSpriteDrawOrder_Explosion;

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

    // broadcast event
    gBroadcastEvents.RegisterEvent(eBroadcastEvent_Explosion, mTransform.GetPosition2(), gGameParams.mBroadcastExplosionEventDuration);

    StartGameObjectSound(0, eSfxSampleType_Level, SfxLevel_HugeExplosion, SfxFlags_RandomPitch);
}

void Explosion::DamagePedsNearby(bool enableInstantKill)
{
    float killHitDistance = gGameParams.mExplosionRadius * 0.5f;
    float killlHitDistance2 = killHitDistance * killHitDistance;
    float burnDistance2 = gGameParams.mExplosionRadius * gGameParams.mExplosionRadius;

    glm::vec2 centerPoint (mTransform.mPosition.x, mTransform.mPosition.z);
    glm::vec2 extents ( 
        gGameParams.mExplosionRadius, 
        gGameParams.mExplosionRadius );

    PhysicsQueryResult queryResult;
    gPhysics.QueryObjectsWithinBox(centerPoint, extents, queryResult, CollisionGroup_Pedestrian);

    for (int icurr = 0; icurr < queryResult.mElementsCount; ++icurr)
    {
        PhysicsQueryElement& currElement = queryResult.mElements[icurr];

        if (currElement.mPhysicsObject == nullptr)
        {
            debug_assert(false);
            continue;
        }

        GameObject* gameObject = currElement.mPhysicsObject->mGameObject;
        if ((gameObject == nullptr) || !gameObject->IsPedestrianClass())
        {
            debug_assert(false);
            continue;
        }

        Pedestrian* currPedestrian = (Pedestrian*) gameObject;
        if (currPedestrian == nullptr)
            continue;

        glm::vec2 pedestrianPosition = currPedestrian->mTransform.GetPosition2();
        float distanceToExplosionCenter2 = glm::distance2(centerPoint, pedestrianPosition);

        if (enableInstantKill)
        {
            if (distanceToExplosionCenter2 < killlHitDistance2)
            {
                // kill instantly
                DamageInfo damageInfo;
                damageInfo.SetExplosionDamage(this);
                currPedestrian->ReceiveDamage(damageInfo);
                continue;
            }
        }

        if (distanceToExplosionCenter2 < burnDistance2)
        {
            // burn
            DamageInfo damageInfo;
            damageInfo.SetFireDamage(this);
            currPedestrian->ReceiveDamage(damageInfo);
            continue;
        }

    }
    queryResult.Clear();
}

void Explosion::DamageObjectInContact()
{
    if (mExplodingObject)
    {
        DamageInfo damageInfo;
        damageInfo.SetExplosionDamage(this);
        mExplodingObject->ReceiveDamage(damageInfo);
    }
}

void Explosion::DamageCarsNearby()
{
    float explodeDistance2 = gGameParams.mExplosionRadius * gGameParams.mExplosionRadius;

    glm::vec2 centerPoint (mTransform.mPosition.x, mTransform.mPosition.z);
    glm::vec2 extents ( 
        gGameParams.mExplosionRadius, 
        gGameParams.mExplosionRadius );

    PhysicsQueryResult queryResult;
    gPhysics.QueryObjectsWithinBox(centerPoint, extents, queryResult, CollisionGroup_Car);

    for (int icurr = 0; icurr < queryResult.mElementsCount; ++icurr)
    {
        PhysicsQueryElement& currElement = queryResult.mElements[icurr];

        if (currElement.mPhysicsObject == nullptr)
        {
            debug_assert(false);
            continue;
        }

        GameObject* gameObject = currElement.mPhysicsObject->mGameObject;
        if ((gameObject == nullptr) || !gameObject->IsVehicleClass())
        {
            debug_assert(false);
            continue;
        }

        Vehicle* currentCar = (Vehicle*) gameObject;
        if (currentCar == mExplodingObject)
            continue;

        glm::vec2 carPosition = currentCar->mTransform.GetPosition2();
        float distanceToExplosionCenter2 = glm::distance2(centerPoint, carPosition);
        if (distanceToExplosionCenter2 < explodeDistance2)
        {
            DamageInfo damageInfo;
            damageInfo.SetExplosionChainDamage(this);
            currentCar->ReceiveDamage(damageInfo);
        }
    }
    queryResult.Clear();
}