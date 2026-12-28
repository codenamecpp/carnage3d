#include "stdafx.h"
#include "Weapon.h"
#include "GameMapManager.h"
#include "TimeManager.h"
#include "AiManager.h"
#include "GameObjectsManager.h"
#include "PhysicsManager.h"
#include "AudioManager.h"
#include "GameObjectHelpers.h"

static const int PunchBoxHalfSize = 6; // pixels
static const int PunchTargetHalfSize = 2; // pixels
static const int PunchCycleTicks = 12;
static const int PunchBackTick = 10;

void Weapon::Setup(eWeaponID weaponID, int ammunition)
{
    mWeaponID = weaponID;
    mLastFireTime = 0.0f;
    mShotsCounter = 0;
    mIsUnlimited = false;
    mWeaponState = eWeaponState_ReadyToFire;
    SetAmmunition(ammunition);
}

void Weapon::UpdateFrame()
{
    // update reloading state
    if (mWeaponState == eWeaponState_Reloading)
    {
        if (!IsReloadingTime())
        {
            mWeaponState = eWeaponState_ReadyToFire;
        }
    }
}

bool Weapon::Fire(Pedestrian* shooter)
{
    if (!IsReadyToFire())
        return false;

    debug_assert(shooter);
    glm::vec3 currPosition = shooter->mTransform.mPosition;
    ++mShotsCounter;

    WeaponInfo* weaponInfo = GetWeaponInfo();
    if (weaponInfo->IsMelee())
    {
        Punch(shooter);
    }
    else if (weaponInfo->IsRange())
    {   
        glm::vec3 projectilePos = currPosition;
        glm::vec2 offset;
        if (weaponInfo->GetProjectileOffsetForAnimation(shooter->GetCurrentAnimationID(), offset))
        {
            offset = shooter->mTransform.GetPoint2(offset, eTransformSpace_World);
            projectilePos.x = offset.x;
            projectilePos.z = offset.y;
        }
        else
        {
            float defaultOffsetLength = gGameParams.mPedestrianBoundsSphereRadius + weaponInfo->mProjectileSize;
            offset = shooter->mTransform.GetDirectionVector() * defaultOffsetLength;
            projectilePos.x += offset.x; 
            projectilePos.z += offset.y;
        }

        debug_assert(weaponInfo->mProjectileTypeID < eProjectileType_COUNT);
        Projectile* projectile = gGameObjectsManager.CreateProjectile(projectilePos, shooter->mTransform.mOrientation, weaponInfo, shooter);
        debug_assert(projectile);

        if (weaponInfo->mShotSound != -1)
        {
            shooter->StartGameObjectSound(ePedSfxChannelIndex_Weapon, eSfxSampleType_Level, weaponInfo->mShotSound, SfxFlags_RandomPitch);
        }

        gAiManager.ScarePedestrians(currPosition, shooter);
    }
    else
    {
        debug_assert(false);
    }

    mLastFireTime = gTimeManager.mGameTime;
    if (IsUsesAmmunition())
    {
        if (mShotsCounter >= weaponInfo->mShotsPerClip)
        {
            DecAmmunition(1);
            ClearShotsCounter();
        }
    }

    if (!IsOutOfAmmunition())
    {
        mWeaponState = eWeaponState_Reloading;
    }
    return true;
}

void Weapon::Punch(Pedestrian* attacker)
{
    const glm::vec2 punchPosition = attacker->mTransform.GetPosition2() + attacker->mTransform.GetDirectionVector() * GetWeaponInfo()->mBaseHitRange;
    const glm::vec3 boxCenter (punchPosition.x, attacker->mTransform.mPosition.y, punchPosition.y);

    PhysicsQueryResult queryResults;
    gPhysics.QueryObjectsWithinBox(boxCenter, glm::vec2(Convert::PixelsToMeters(PunchBoxHalfSize)), queryResults, CollisionGroup_Obstacle);
    for (int icurr = 0; icurr < queryResults.mElementsCount; ++icurr)
    {
        if (Crate* crate = ToCrate(queryResults.mElements[icurr].mPhysicsObject->mGameObject))
        {
            crate->Break();
        }
    }

    const float maxDistance = Convert::PixelsToMeters(PunchBoxHalfSize + PunchTargetHalfSize);
    gPhysics.QueryObjectsWithinBox(boxCenter, glm::vec2(maxDistance), queryResults, CollisionGroup_Pedestrian);
    for (int icurr = 0; icurr < queryResults.mElementsCount; ++icurr)
    {
        Pedestrian* target = ToPedestrian(queryResults.mElements[icurr].mPhysicsObject->mGameObject);
        const glm::vec2 distance = glm::abs(target->mTransform.GetPosition2() - punchPosition);
        if ((target == attacker) || !target->CanBePunched() || (std::max(distance.x, distance.y) > maxDistance))
            continue;

        // at one tick of this cycle target is faster
        if (mShotsCounter > PunchCycleTicks)
        {
            ClearShotsCounter();
        }
        if (mShotsCounter < PunchBackTick)
        {
            DamageInfo damageInfo;
            damageInfo.SetPunchDamage(attacker);
            target->ReceiveDamage(damageInfo);
        }
        else if (mShotsCounter == PunchBackTick)
        {
            ClearShotsCounter();
            target->PunchBack(attacker);
        }
        return;
    }
}

WeaponInfo* Weapon::GetWeaponInfo() const
{
    debug_assert(mWeaponID < eWeapon_COUNT);

    return &gGameMap.mStyleData.mWeaponTypes[mWeaponID];
}

bool Weapon::IsOutOfAmmunition() const
{
    return mWeaponState == eWeaponState_OutOfAmmunition;
}

bool Weapon::IsReadyToFire() const
{
    return mWeaponState == eWeaponState_ReadyToFire;
}

void Weapon::SetAmmunition(int ammunition)
{
    if (!IsUsesAmmunition())
        return;

    WeaponInfo* weaponInfo = GetWeaponInfo();
    mAmmunition = glm::clamp(ammunition, 0, weaponInfo->mBaseMaxAmmo);
    // update current out of ammunition state
    if ((mWeaponState == eWeaponState_OutOfAmmunition) && (mAmmunition > 0))
    {
        mWeaponState = IsReloadingTime() ? 
            eWeaponState_Reloading : 
            eWeaponState_ReadyToFire;
    }
    else if (mAmmunition == 0)
    {
        mWeaponState = eWeaponState_OutOfAmmunition;
    }
}

void Weapon::AddAmmunition(int ammunition)
{
    SetAmmunition(mAmmunition + ammunition);
}

void Weapon::DecAmmunition(int ammunition)
{
    SetAmmunition(mAmmunition - ammunition);
}

void Weapon::SetUnlimited()
{
    SetAmmunition(1); // empty weapon cannot fire
    mIsUnlimited = true;
}

void Weapon::ClearShotsCounter()
{
    mShotsCounter = 0;
}

bool Weapon::IsReloadingTime() const
{
    if (mLastFireTime > 0.0f)
    {
        WeaponInfo* weaponInfo = GetWeaponInfo();
        float nextFireTime = mLastFireTime + (1.0f / weaponInfo->mBaseFireRate);
        if (nextFireTime > gTimeManager.mGameTime)
            return true;
    }
    return false;
}

bool Weapon::IsUsesAmmunition() const
{
    WeaponInfo* weaponInfo = GetWeaponInfo();
    return !mIsUnlimited && (weaponInfo->mBaseMaxAmmo > 0);
}

bool Weapon::IsAmmunitionFull() const
{
    return mAmmunition >= GetWeaponInfo()->mBaseMaxAmmo;
}
