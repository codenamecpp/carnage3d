#pragma once

#include "PhysicsDefs.h"

class Collider final: public cxx::noncopyable
{
    friend class PhysicsManager;
    friend class PhysicsBody;

public:
    // readonly
    GameObject* mGameObject; // owner game object
    PhysicsBody* mPhysicsBody; // owner physics body
    CollisionShape mShapeData;

public:
    Collider(PhysicsBody* physicsBody, const CollisionShape& shapeData, const PhysicsMaterial& shapeMaterial,
        CollisionGroup shapeCollisionGroup,
        CollisionGroup shapeCollidesWith, ColliderFlags shapeFlags);

private:
    void DestroyFixture();

private:
    b2Fixture* mBox2Fixture = nullptr;
};