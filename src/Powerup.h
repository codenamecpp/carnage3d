#pragma once

#include "GameObject.h"

class Powerup final: public GameObject
{
    friend class GameObjectsManager;

public:
    // @param amount: Ammunition for weapons, 0 gives default amount
    Powerup(GameObjectID id, ePowerupType powerupType, int amount);

    // override GameObject
    void UpdateFrame() override;
    void HandleSpawn() override;
    bool ShouldCollide(GameObject* otherObject) const override;

    // Only players can pick up, powerup stays on map when ammunition or armor is full
    void PickUp(Pedestrian* pedestrian);

private:
    bool ApplyEffect(HumanPlayer* player);
    bool GiveWeapon(Pedestrian* pedestrian, eWeaponID weaponID, int defaultAmount);

private:
    SpriteAnimation mAnimationState;
    ePowerupType mPowerupType;
    int mAmount = 0;
};
