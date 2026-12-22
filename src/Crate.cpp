#include "stdafx.h"
#include "Crate.h"
#include "AudioManager.h"
#include "GameMapManager.h"
#include "GameObjectsManager.h"
#include "PhysicsManager.h"

Crate::Crate(GameObjectID id, ePowerupType powerupType, int powerupAmount)
    : GameObject(eGameObjectClass_Crate, id)
    , mPowerupType(powerupType)
    , mPowerupAmount(powerupAmount)
{
}

void Crate::HandleSpawn()
{
    const GameObjectInfo& objectInfo = gGameMap.mStyleData.mObjects[GameObjectType_Crate];
    mRemapClut = 0;
    mDrawSprite.mDrawOrder = objectInfo.mDrawOrder;
    SetSprite(objectInfo.mBaseSprite, 0);

    CollisionShape shapeData;
    shapeData.SetAsBox(objectInfo.GetHalfExtents());
    SetPhysics(gPhysics.CreateBody(this, shapeData, PhysicsMaterial(), CollisionGroup_Obstacle,
        CollisionGroup_Car | CollisionGroup_Projectile, ColliderFlags_None, PhysicsBodyFlags_Static));
}

bool Crate::ShouldCollide(GameObject* otherObject) const
{
    return false;
}

bool Crate::ReceiveDamage(const DamageInfo& damageInfo)
{
    Break();
    return true;
}

void Crate::Break()
{
    if (IsMarkedForDeletion())
        return;

    MarkForDeletion();
    gAudioManager.StartPositionalSound(eSfxSampleType_Level, SfxLevel_CrateBreak, SfxFlags_RandomPitch, mTransform.mPosition);

    glm::vec3 position = mTransform.mPosition;
    position.y += Convert::PixelsToMeters(1);
    GameObjectInfo& objectInfo = gGameMap.mStyleData.mObjects[GameObjectType_CrateExploding];
    Decoration* brokenCrate = gGameObjectsManager.CreateDecoration(position, mTransform.mOrientation, &objectInfo);
    if (brokenCrate)
    {
        brokenCrate->SetLifeDuration(1);
    }
    gGameObjectsManager.CreatePowerup(mTransform.mPosition, mPowerupType, mPowerupAmount);
}
