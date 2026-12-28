#pragma once

#include "PhysicsDefs.h"
#include "GameDefs.h"

// note that the physics only works with meter units (Mt) not map units

// this class manages physics and collision detections for map and objects
class PhysicsManager final: private b2ContactListener
{
    friend class PhysicsBody;

public:
    PhysicsManager();

    void EnterWorld();
    void ClearWorld();
    void UpdateFrame();

    // Block changed, update walls near this block
    void UpdateMapCollisionShape(int coordx, int coordy);

    float GetSimulationStepTime() const;
    bool IsSimulationStepInProgress() const;

    // Create physical body for game object
    // @param object: Reference object, cannot be null
    PhysicsBody* CreateBody(GameObject* gameObject, PhysicsBodyFlags flags);
    PhysicsBody* CreateBody(GameObject* gameObject, const CollisionShape& shapeData, const PhysicsMaterial& shapeMaterial,
        CollisionGroup collisionGroup,
        CollisionGroup collidesWith, ColliderFlags colliderFlags, PhysicsBodyFlags bodyFlags);

    void DestroyBody(PhysicsBody* physicsBody);

    // query physics objects
    // @param pointA, pointB: Line of intersect points
    // @param height: Height of line, objects on other levels are skipped
    // @param aaboxCenter, aabboxExtents: AABBox area of intersections, all levels
    // @param outputResult: Output objects
    void QueryObjectsLinecast(const glm::vec2& pointA, const glm::vec2& pointB, float height, PhysicsQueryResult& outputResult, CollisionGroup collisionMask) const;
    void QueryObjectsWithinBox(const glm::vec2& center, const glm::vec2& extents, PhysicsQueryResult& outputResult, CollisionGroup collisionMask) const;

    // Same but skips objects on levels above or below center, and cars with chassis outside of box
    void QueryObjectsWithinBox(const glm::vec3& center, const glm::vec2& extents, PhysicsQueryResult& outputResult, CollisionGroup collisionMask) const;

    // Get objects that touch body, also those without collision response
    void QueryObjectsTouching(PhysicsBody* physicsBody, PhysicsQueryResult& outputResult) const;

    // Get ground height under point, search starts above object as in original game
    // @param position: Point on map, meters
    // @param height: Object height, meters
    float GetGroundHeightUnder(const glm::vec2& position, float height) const;

    // Get map layers of ground under highest and lowest corner of box
    // @param corners: Points on map, meters
    // @param height: Object height, meters
    void GetCornersMapLayers(const glm::vec2 (&corners)[4], float height, int& topLayer, int& bottomLayer) const;

private:
    // override b2ContactListener
    void BeginContact(b2Contact* contact) override;
    void EndContact(b2Contact* contact) override;
    void PreSolve(b2Contact* contact, const b2Manifold* oldManifold) override;
    void PostSolve(b2Contact* contact, const b2ContactImpulse* impulse) override;

    bool ShouldCollide_ObjectWithMap(b2Contact* contact, b2Fixture* objectFixture, b2Fixture* mapFixture) const;
    bool ShouldCollide_Objects(b2Contact* contact, b2Fixture* fixtureA, b2Fixture* fixtureB) const;

    void HandleCollision_ObjectWithMap(b2Fixture* objectFixture, b2Fixture* mapFixture, b2Contact* contact, const b2ContactImpulse* impulse);
    void HandleCollision_Objects(b2Fixture* fixtureA, b2Fixture* fixtureB, b2Contact* contact, const b2ContactImpulse* impulse);

    // collision handlers
    void HandleCollision_CarVsCar(Vehicle* carA, Vehicle* carB, b2Contact* contact, const b2ContactImpulse* impulse);
    void HandleCollision_CarVsMap(Vehicle* car, b2Contact* contact, const b2ContactImpulse* impulse);

    // add walls to level map body, used internally
    // @param mapArea: Area on map, blocks
    void CreateMapCollisionShape(const Rect& mapArea);

    void ProcessInterpolation();
    void ProcessSimulationStep();
    void UpdateHeightPosition(PhysicsBody* physicsBody);
    void CheckPedestrianStep(PhysicsBody* physicsBody);

    // Get map layers of ground under highest and lowest corner of pedestrian or car
    // @param margin: Corners move out from object center by this distance, meters
    // @param offset: Corners move by this vector, meters
    void GetCornersMapLayers(GameObject* gameObject, float margin, const glm::vec2& offset, int& topLayer, int& bottomLayer) const;

    // Get map layer at which object collides with buildings
    int GetObjectMapLayer(GameObject* gameObject) const;

    void DispatchCollisionEvents();

    // Get speed at which two colliders move to each other
    float ComputeContactImpactSpeed(b2Contact* contact) const;
    float GetContactImpactSpeed(b2Contact* contact) const;

    void HandleFallingStarts(PhysicsBody* physicsBody);
    void HandleFallsOnGround(PhysicsBody* physicsBody);
    void HandleFallsOnWater(PhysicsBody* physicsBody);

private:

    struct CollisionEvent
    {
    public:
        CollisionEvent() = default;

        // object vs map
        const MapBlockInfo* mMapBlockInfo = nullptr;
        // object vs object
        b2Fixture* mBox2FixtureA = nullptr;
        b2Fixture* mBox2FixtureB = nullptr;
        // common
        b2Contact* mBox2Contact = nullptr;
        float mImpactSpeed = 0.0f; // meters per second
    };

private:

    b2Body* mBox2MapBody;
    b2World* mBox2World;

    float mSimulationTimeAccumulator;
    float mSimulationStepTime;

    float mGravity; // meters per second
    std::vector<PhysicsBody*> mBodiesList;

    std::vector<CollisionEvent> mObjectsCollisionList;

    // speed at which colliders move to each other before collision is resolved, meters per second
    // it is written in PreSolve and read in PostSolve during same simulation step
    std::vector<std::pair<b2Contact*, float>> mContactsImpactSpeed;
};

extern PhysicsManager gPhysics;