#pragma once

#include "GameObject.h"

class Crate final: public GameObject
{
    friend class GameObjectsManager;

public:
    Crate(GameObjectID id, ePowerupType powerupType, int powerupAmount);

    // override GameObject
    void HandleSpawn() override;
    bool ShouldCollide(GameObject* otherObject) const override;
    bool ReceiveDamage(const DamageInfo& damageInfo) override;

    void Break();

private:
    ePowerupType mPowerupType;
    int mPowerupAmount = 0;
};
