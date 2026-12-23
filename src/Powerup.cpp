#include "stdafx.h"
#include "Powerup.h"
#include "AudioManager.h"
#include "CarnageGame.h"
#include "GameMapManager.h"
#include "Pedestrian.h"
#include "PhysicsManager.h"
#include "TimeManager.h"
#include "Vehicle.h"

struct PowerupInfo
{
    ePowerupType mPowerupType;
    int mObjectType;
    SfxSampleIndex mPickupSound;
    const char* mNameTextID; // key in game text file, info sign has no name
};

static const PowerupInfo Powerups[] =
{
    { ePowerupType_Pistol, GameObjectType_PowerupPistol, SfxLevel_Pickup1, "pistol" },
    { ePowerupType_MachineGun, GameObjectType_PowerupMachineGun, SfxLevel_Pickup1, "machine-gun" },
    { ePowerupType_RocketLauncher, GameObjectType_PowerupRocketLauncher, SfxLevel_Pickup1, "rocket" },
    { ePowerupType_Flamethrower, GameObjectType_PowerupFlamethrower, SfxLevel_Pickup1, "flame" },
    { ePowerupType_SpeedUp, GameObjectType_PowerupLightning, SfxLevel_Pickup3, "speed+" },
    { ePowerupType_Bribe, GameObjectType_PowerupCoin, SfxLevel_Pickup2, "bribe" },
    { ePowerupType_Armor, GameObjectType_PowerupShield, SfxLevel_Pickup3, "armour" },
    { ePowerupType_Multiplier, GameObjectType_PowerupExtra, SfxLevel_Pickup2, "multiplier+" },
    { ePowerupType_JailCard, GameObjectType_PowerupKey, SfxLevel_Pickup3, "jail-free" },
    { ePowerupType_ExtraLife, GameObjectType_PowerupHeart, SfxLevel_Pickup2, "life+" },
    { ePowerupType_InfoSign, GameObjectType_PowerupInfo, SfxLevel_Pickup3, nullptr },
    { ePowerupType_MissionPrize, GameObjectType_PowerupHeart, SfxLevel_Pickup2, "life+" },
};

static const PowerupInfo& GetPowerupInfo(ePowerupType powerupType)
{
    for (const PowerupInfo& currInfo: Powerups)
    {
        if (currInfo.mPowerupType == powerupType)
            return currInfo;
    }
    debug_assert(false);
    return Powerups[0];
}

Powerup::Powerup(GameObjectID id, ePowerupType powerupType, int amount)
    : GameObject(eGameObjectClass_Powerup, id)
    , mPowerupType(powerupType)
    , mAmount(amount)
{
}

void Powerup::UpdateFrame()
{
    if (mAnimationState.UpdateFrame(gTimeManager.mGameFrameDelta))
    {
        SetSprite(mAnimationState.GetSpriteIndex(), 0);
    }
}

void Powerup::HandleSpawn()
{
    const GameObjectInfo& objectInfo = gGameMap.mStyleData.mObjects[GetPowerupInfo(mPowerupType).mObjectType];
    mRemapClut = 0;
    mDrawSprite.mDrawOrder = objectInfo.mDrawOrder;

    mAnimationState.Clear();
    mAnimationState.mAnimDesc = objectInfo.mAnimationData;
    mAnimationState.PlayAnimation(eSpriteAnimLoop_FromStart);
    SetSprite(mAnimationState.GetSpriteIndex(), 0);

    CollisionShape shapeData;
    shapeData.SetAsBox(objectInfo.GetHalfExtents());
    SetPhysics(gPhysics.CreateBody(this, shapeData, PhysicsMaterial(), CollisionGroup_Obstacle,
        CollisionGroup_Car | CollisionGroup_Pedestrian, ColliderFlags_None, PhysicsBodyFlags_Static));
}

bool Powerup::ShouldCollide(GameObject* otherObject) const
{
    return false;
}

void Powerup::PickUp(Pedestrian* pedestrian)
{
    const int playerIndex = gCarnageGame.GetHumanPlayerIndex(pedestrian);
    if (IsMarkedForDeletion() || (playerIndex < 0))
        return;

    HumanPlayer* player = gCarnageGame.mHumanPlayers[playerIndex];
    if (!ApplyEffect(player))
        return;

    const PowerupInfo& powerupInfo = GetPowerupInfo(mPowerupType);
    const bool isCarSpeedUp = (mPowerupType == ePowerupType_SpeedUp) && pedestrian->GetControlledCar();
    if (powerupInfo.mNameTextID)
    {
        player->mHUD.ShowPickupMessage(isCarSpeedUp ? "car-speed+" : powerupInfo.mNameTextID);
    }
    gAudioManager.StartPositionalSound(eSfxSampleType_Level, powerupInfo.mPickupSound, SfxFlags_None, mTransform.mPosition);
    MarkForDeletion();
}

bool Powerup::ApplyEffect(HumanPlayer* player)
{
    Pedestrian* pedestrian = player->mCharacter;
    switch (mPowerupType)
    {
        case ePowerupType_Pistol: return GiveWeapon(player, eWeapon_Pistol, 20);
        case ePowerupType_MachineGun: return GiveWeapon(player, eWeapon_Machinegun, 20);
        case ePowerupType_RocketLauncher: return GiveWeapon(player, eWeapon_RocketLauncher, 5);
        case ePowerupType_Flamethrower: return GiveWeapon(player, eWeapon_Flamethrower, 10);

        case ePowerupType_SpeedUp:
            if (Vehicle* car = pedestrian->GetControlledCar())
            {
                car->IncThrust();
            }
            else
            {
                pedestrian->StartSpeedUp();
            }
            return true;

        case ePowerupType_Bribe:
            player->SetWantedLevel(0);
            return true;

        case ePowerupType_Armor:
            if (pedestrian->mArmorHitPoints >= gGameParams.mPedestrianMaxArmor)
                return false;
            pedestrian->IncArmorMax();
            return true;

        case ePowerupType_Multiplier:
            player->IncScoreMultiplier();
            return true;

        case ePowerupType_JailCard:
            if (player->HasJailCard())
                return false;
            player->GiveJailCard();
            return true;

        case ePowerupType_ExtraLife:
            player->AddLife();
            return true;

        case ePowerupType_InfoSign:
            player->mHUD.PushHelpMessage(cxx::va("help%d", mAmount));
            return true;

        case ePowerupType_MissionPrize:
            player->AddLife();
            player->PlayVoice(SfxVoice_PrizeTaken);
            return true;
    }
    debug_assert(false);
    return false;
}

bool Powerup::GiveWeapon(HumanPlayer* player, eWeaponID weaponID, int defaultAmount)
{
    const bool isKillFrenzy = player->IsKillFrenzy();
    if (mAmount >= 100)
    {
        if (player->IsAnyKillFrenzy())
            return false;

        player->StartKillFrenzy(weaponID, mAmount - 100);
        return true;
    }

    Weapon& weapon = player->mCharacter->GetWeapon(weaponID);
    if (weapon.IsAmmunitionFull())
        return false;

    weapon.AddAmmunition((mAmount > 0) ? mAmount : defaultAmount);
    weapon.ClearShotsCounter();
    if (!isKillFrenzy)
    {
        player->mCharacter->ChangeWeapon(weaponID);
    }
    return true;
}
