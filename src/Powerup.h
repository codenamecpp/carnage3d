#pragma once

#include "GameObject.h"

class Powerup final: public GameObject
{
    friend class GameObjectsManager;

public:
    // @param amount: Ammunition for weapons, 0 gives default amount, from 100 is kill frenzy for (amount - 100) ticks.
    // Info sign uses it as help text number
    Powerup(GameObjectID id, ePowerupType powerupType, int amount);

    // override GameObject
    void UpdateFrame() override;
    void HandleSpawn() override;
    bool ShouldCollide(GameObject* otherObject) const override;

    // Only players can pick up, powerup that player cannot take stays on map
    void PickUp(Pedestrian* pedestrian);

private:
    bool ApplyEffect(HumanPlayer* player);
    bool GiveWeapon(HumanPlayer* player, eWeaponID weaponID, int defaultAmount);

private:
    SpriteAnimation mAnimationState;
    ePowerupType mPowerupType;
    int mAmount = 0;
};
