#include "stdafx.h"
#include "Projectile.h"
#include "AiManager.h"
#include "FireTruckManager.h"
#include "PhysicsManager.h"
#include "SpriteManager.h"
#include "GameMapManager.h"
#include "TimeManager.h"
#include "DebugRenderer.h"
#include "GameObjectsManager.h"
#include "AudioManager.h"
#include "CarnageGame.h"
#include "GameObjectHelpers.h"

static const int WallFireStartFrames = 7; // wall fire starts at random one of first frames

// fire in map block at any height
static bool IsFireInBlock(const glm::ivec2& mapBlock)
{
    for (GameObject* gameObject: gGameObjectsManager.mAllObjects)
    {
        Decoration* decoration = ToDecoration(gameObject);
        if (decoration && !decoration->IsMarkedForDeletion() && (decoration->GetObjectType() == GameObjectType_Fire1) &&
            (glm::ivec2(Convert::MetersToMapUnits(decoration->mTransform.GetPosition2())) == mapBlock))
            return true;
    }
    return false;
}

Projectile::Projectile(WeaponInfo* weaponInfo, Pedestrian* shooter) 
    : GameObject(eGameObjectClass_Projectile, GAMEOBJECT_ID_NULL)
    , mWeaponInfo(weaponInfo)
    , mShooter(shooter)
{
}

void Projectile::HandleSpawn()
{
    debug_assert(mWeaponInfo);

    mStartPosition = mTransform.mPosition;
    mDrawSpriteOrientation = eSpriteOrientation_N;

    mRemapClut = 0;

    PhysicsBody* projectilePhysics = gPhysics.CreateBody(this, PhysicsBodyFlags_Bullet | PhysicsBodyFlags_FixRotation | PhysicsBodyFlags_NoGravity);
    debug_assert(projectilePhysics);

    CollisionShape shapeData;
    shapeData.SetAsCircle(mWeaponInfo ? mWeaponInfo->mProjectileSize : 0.1f);
    PhysicsMaterial shapeMaterial;
    Collider* collisionShape = projectilePhysics->AddCollider(0, shapeData, shapeMaterial, CollisionGroup_Projectile, 
        CollisionGroup_Pedestrian | CollisionGroup_Car | CollisionGroup_Obstacle, ColliderFlags_None);
    debug_assert(collisionShape);

    SetPhysics(projectilePhysics);

    // setup animation
    mAnimationState.Clear();

    if (mWeaponInfo)
    {
        mSpeed = mWeaponInfo->mProjectileStartSpeed;

        StyleData& cityStyle = gGameMap.mStyleData;

        int objectindex = mWeaponInfo->mProjectileObject;
        if (objectindex > 0 && objectindex < (int) cityStyle.mObjects.size())
        {
            GameObjectInfo& objectInfo = cityStyle.mObjects[objectindex];
            debug_assert(objectInfo.mClassID == eGameObjectClass_Projectile);
            
            mAnimationState.mAnimDesc = objectInfo.mAnimationData;

            eSpriteAnimLoop loopType = eSpriteAnimLoop_FromStart;
            if (!mWeaponInfo->IsFireDamage()) // todo: move to configs
            {
                loopType = eSpriteAnimLoop_None;
            }
            mAnimationState.PlayAnimation(loopType, eSpriteAnimMode_Normal, 24.0f); // todo: move to config
            SetSprite(mAnimationState.GetSpriteIndex(), 0);
        }
    }
    mDrawSprite.mDrawOrder = eSpriteDrawOrder_Projectiles;
    ClearCurrentHit();
}

void Projectile::SimulationStep()
{
    debug_assert(mPhysicsBody);

    if (mHitSomething)
    {
        mPhysicsBody->ClearForces(); // stop
        return;
    }

    if (mWeaponInfo == nullptr)
    {
        debug_assert(false);
        return;
    }

    // setup physics
    glm::vec2 velocity = mTransform.GetDirectionVector();
    mPhysicsBody->SetLinearVelocity(velocity * mSpeed);
    mSpeed = std::min(mSpeed + mWeaponInfo->mProjectileAcceleration * gPhysics.GetSimulationStepTime(), mWeaponInfo->mProjectileSpeed);

    // inspect current contacts
    for (const Contact& currContact: mObjectsContacts)
    {
        if (!currContact.HasContactPoints())
            continue;

        if (currContact.mThatObject->IsPedestrianClass())
        {
            Pedestrian* otherPedestrian = (Pedestrian*) currContact.mThatObject;
            if (mShooter && (mShooter == otherPedestrian)) // ignore shooter ped
                continue;

            if (otherPedestrian->IsDead() || otherPedestrian->IsAttachedToObject())
                continue;

            if (mWeaponInfo->IsFireDamage() && otherPedestrian->IsBurn())
                continue;
        }

        if (currContact.mThatObject->IsVehicleClass())
        {
            Vehicle* otherCar = (Vehicle*) currContact.mThatObject;
            if (mShooter && (mShooter->mCurrentCar == otherCar)) // ignore shooter car
                continue;

            if (mWeaponInfo->IsFireDamage() && (otherCar->IsWrecked() || otherCar->IsModelCar()))
                continue;
        }

        mHitSomething = true;
        mHitObject = currContact.mThatObject;
        mHitPoint = currContact.mContactPoints[0]; // get first contact point
        return;
    }

    CheckWalls();
}

void Projectile::CheckWalls()
{
    const float height = mPhysicsBody->mPositionY;
    const glm::vec2 center = mPhysicsBody->GetPosition2();
    mHitPoint.mPosition = center;
    mHitPoint.mPositionY = height;

    mHitBlock = glm::ivec3(Convert::MetersToMapUnits(center), Convert::MetersToMapUnits(height));
    mHitSomething = gGameMap.GetBlockInfo(mHitBlock)->mGroundType == eGroundType_Building;
    if (mHitSomething)
        return;

    // box is as long as projectile moves in two game ticks
    const glm::vec2 direction = mTransform.GetDirectionVector();
    const glm::vec2 forward = mPhysicsBody->GetLinearVelocity() / GTA_TICKS_PER_SECOND;
    const glm::vec2 side = glm::vec2(-direction.y, direction.x) * Convert::PixelsToMeters(mWeaponInfo->IsBulletDamage() ? 2 : 4);
    const glm::vec2 corners[4] = { center - forward - side, center + forward - side, center + forward + side, center - forward + side };
    int topLayer = 0;
    int bottomLayer = 0;
    gPhysics.GetCornersMapLayers(corners, height, topLayer, bottomLayer);

    const glm::vec2 halfSize = glm::abs(forward) + glm::abs(side);
    const glm::ivec2 minBlock = Convert::MetersToMapUnits(center - halfSize);
    const glm::ivec2 maxBlock = Convert::MetersToMapUnits(center + halfSize);
    bool isSlopeEndHit = false;
    for (int y = minBlock.y; y <= maxBlock.y; ++y)
    for (int x = minBlock.x; x <= maxBlock.x; ++x)
    for (eBlockFace face: {eBlockFace_W, eBlockFace_E, eBlockFace_N, eBlockFace_S})
    {
        const glm::ivec3 mapBlock (x, y, topLayer);
        if (!GameMapManager::IsBlockFaceInRotatedBox(mapBlock, face, corners))
            continue;

        if (gGameMap.IsProjectileFence(mapBlock, face))
        {
            mHitBlock = mapBlock;
            mHitSomething = true;
            return;
        }

        isSlopeEndHit = isSlopeEndHit || ((topLayer == bottomLayer) && gGameMap.IsSlopeEnd(mapBlock, face));
    }

    // slope end removes projectile with no effects
    if (isSlopeEndHit)
    {
        MarkForDeletion();
    }
}

bool Projectile::ExplodeAtBlockFaces()
{
    struct BlockSide
    {
        eBlockFace mFace;
        glm::ivec2 mOutward;
        int mFireOffset;
    };
    static const BlockSide blockSides[] =
    {
        { eBlockFace_W, { -1, 0 }, 4 },
        { eBlockFace_E, { 1, 0 }, 4 },
        { eBlockFace_N, { 0, -1 }, 10 },
        { eBlockFace_S, { 0, 1 }, 10 },
    };

    const glm::ivec2 mapBlock (mHitBlock);
    const int layer = mHitBlock.z;
    const MapBlockInfo* blockInfo = gGameMap.GetBlockInfo(mHitBlock);
    const float height = Convert::MapUnitsToMeters(layer + 1.0f) + Convert::PixelsToMeters(1);
    GameObjectInfo& fireInfo = gGameMap.mStyleData.mObjects[GameObjectType_Fire1];
    const cxx::angle_t fireAngle = Convert::Fix16ToOrientation(0); // sprite is not rotated

    // explosion and fire at each wall of hit block
    bool hasWall = false;
    for (const BlockSide& side: blockSides)
    {
        // flat block has walls on west and north faces only
        const bool isOpenSide = blockInfo->mIsFlat && ((side.mFace == eBlockFace_E) || (side.mFace == eBlockFace_S));
        if (isOpenSide || (blockInfo->mFaces[side.mFace] == 0))
            continue;

        hasWall = true;
        const glm::vec2 wallCenter = Convert::MapUnitsToMeters(glm::vec2(mapBlock) + 0.5f + glm::vec2(side.mOutward) * 0.5f);
        gGameObjectsManager.CreateExplosion(mShooter, glm::vec3(wallCenter.x, height, wallCenter.y));

        // one fire in map block outside wall
        const glm::vec2 firePosition = wallCenter + glm::vec2(side.mOutward) * Convert::PixelsToMeters(side.mFireOffset);
        if ((INVERT_MAP_LAYER(layer) < 2) || IsFireInBlock(Convert::MetersToMapUnits(firePosition)))
            continue;

        Decoration* fire = gGameObjectsManager.CreateDecoration(glm::vec3(firePosition.x, height, firePosition.y), fireAngle, &fireInfo);
        if (fire)
        {
            fire->SetAnimationFrame(gCarnageGame.mGameRand.generate_int(WallFireStartFrames - 1));
            gFireTrucks.CallFireTruck(fire);
        }
    }
    return hasWall;
}

bool Projectile::ShouldCollide(GameObject* otherObject) const
{
    // disable collision resolving
    return false;
}

void Projectile::UpdateFrame()
{
    if (mWeaponInfo == nullptr)
    {
        MarkForDeletion();
        return;
    }

    // flying bullet scares pedestrians on its way
    gAiManager.ScarePedestrians(mTransform.mPosition, mShooter);

    float deltaTime = gTimeManager.mGameFrameDelta;
    if (mAnimationState.UpdateFrame(deltaTime))
    {
        SetSprite(mAnimationState.GetSpriteIndex(), 0);
    }

    if (!mHitSomething)
    {
        const glm::vec2 startPosition(mStartPosition.x, mStartPosition.z);
        if (glm::distance(startPosition, mTransform.GetPosition2()) >= mWeaponInfo->mBaseHitRange)
        {
            if (mWeaponInfo->IsExplosionDamage())
            {
                glm::vec3 explosionPosition = mTransform.mPosition;
                explosionPosition.y = gGameMap.GetHeightAtPosition(explosionPosition) + Convert::PixelsToMeters(2);
                gGameObjectsManager.CreateExplosion(mShooter, explosionPosition);
            }
            MarkForDeletion();
        }
        return;
    }

    const Pedestrian* hitPedestrian = ToPedestrian(mHitObject);
    const bool isTeammate = hitPedestrian && mShooter && hitPedestrian->IsTeammate(mShooter);
    if (mHitObject && !isTeammate)
    {
        DamageInfo damageInfo;
        damageInfo.SetDamage(*mWeaponInfo, this);

        mHitObject->ReceiveDamage(damageInfo);
    }

    glm::vec3 hitPosition(mHitPoint.mPosition.x, mHitPoint.mPositionY, mHitPoint.mPosition.y);

    if (mWeaponInfo->IsExplosionDamage() && (mHitObject || !ExplodeAtBlockFaces()))
    {
        if (!mHitObject)
        {
            hitPosition.y += Convert::MapUnitsToMeters(1.0f);
        }

        Explosion* explosion = gGameObjectsManager.CreateExplosion(mShooter, hitPosition);
        debug_assert(explosion);
    }

    if (mWeaponInfo->mProjectileHitEffect > GameObjectType_Null)
    {
        GameObjectInfo& objectInfo = gGameMap.mStyleData.mObjects[mWeaponInfo->mProjectileHitEffect];
        Decoration* hitEffect = gGameObjectsManager.CreateDecoration(hitPosition, cxx::angle_t(), &objectInfo);
        debug_assert(hitEffect);

        if (hitEffect)
        {
            hitEffect->SetDrawOrder(eSpriteDrawOrder_Projectiles);
            hitEffect->SetLifeDuration(1);
        }
    }

    if (mWeaponInfo->mProjectileHitObjectSound != -1)
    {
        StartGameObjectSound(0, eSfxSampleType_Level, mWeaponInfo->mProjectileHitObjectSound, SfxFlags_RandomPitch);
    }
    MarkForDeletion();
}

void Projectile::DebugDraw(DebugRenderer& debugRender)
{   
    if (mWeaponInfo)
    {
        cxx::bounding_sphere_t bsphere (mPhysicsBody->GetPosition(), mWeaponInfo->mProjectileSize);
        debugRender.DrawSphere(bsphere, Color32_Orange, false);
    }
}

void Projectile::ClearCurrentHit()
{
    mHitObject.reset();
    mHitSomething = false;
}
