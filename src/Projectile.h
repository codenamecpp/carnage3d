#pragma once

#include "WeaponInfo.h"
#include "GameObject.h"
#include "PhysicsBody.h"

class Projectile final: public GameObject
{
    friend class GameObjectsManager;

public:
    // readonly
    WeaponInfo* mWeaponInfo = nullptr;
    PedestrianHandle mShooter;
    float mSpeed = 0.0f; // meters per second

public:
    Projectile(WeaponInfo* weaponInfo, Pedestrian* shooter);

    // override GameObject
    void UpdateFrame() override;
    void SimulationStep() override;
    void DebugDraw(DebugRenderer& debugRender) override;
    void HandleSpawn() override;
    bool ShouldCollide(GameObject* otherObject) const override;

private:
    void ClearCurrentHit();
    void CheckWalls();

    // explode at walls of hit map block, false when block has no walls
    bool ExplodeAtBlockFaces();

private:
    SpriteAnimation mAnimationState;
    glm::vec3 mStartPosition;

    bool mHitSomething = false;
    GameObjectHandle mHitObject; // null if hit wall
    ContactPoint mHitPoint;
    glm::ivec3 mHitBlock; // map block of hit wall, x, y and layer
};