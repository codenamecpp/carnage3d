#pragma once

#include "GameObject.h"

class Explosion final: public GameObject
{
    friend class GameObjectsManager;

public:
    // readonly
    PedestrianHandle mExplosionCauser;
  
public:
    // ctor
    // @param causer: Pedestrian causing explosion
    Explosion(Pedestrian* causer);

    // override GameObject
    void UpdateFrame() override;
    void DebugDraw(DebugRenderer& debugRender) override;
    void HandleSpawn() override;

private:
    void DamagePedsNearby();
    void PushObjectsNearby();
    void BreakCratesNearby();
    void DamageCarsNearby();

    // Get offset from explosion center, fixed point
    glm::ivec2 GetOffsetTo(const glm::vec2& position) const;

private:
    SpriteAnimation mAnimationState;
    int mUpdatesCounter = 0;
    glm::ivec2 mCenter; // fixed point
    int mCenterLayer = 0;
};