#pragma once

#include "GameObject.h"

class Obstacle final: public GameObject
{
    friend class GameObjectsManager;

public:
    Obstacle(GameObjectID id, GameObjectInfo* desc);

    // override GameObject
    void UpdateFrame() override;
    void DebugDraw(DebugRenderer& debugRender) override;
    void HandleSpawn() override;
    bool ShouldCollide(GameObject* otherObject) const override;

    // Push object, it slides away and stops by itself
    // @param speed: Pixels per tick
    // @param direction: Fix16 angle
    void Kick(int speed, int direction);

    // Process one game tick of pushed object
    void UpdateMovement();

    int GetObjectType() const;
    bool IsSolid() const;
    bool IsMoving() const;
    bool IsStanding() const;
    void LieDown();
    void SetFrame(int frame);

private:
    void UpdateSprite();
    void SyncTransform();
    void StartSinking();
    Pedestrian* FindPedestrian(const glm::ivec2& position) const;

private:
    SpriteAnimation mAnimationState;
    GameObjectInfo* mGameObjectDesc = nullptr;

    // fixed point pixels, z goes down from top of map
    glm::ivec2 mPosition;
    int mPositionZ = 0;
    int mRotation = 0;
    int mDirection = 0;
    int mSpeed = 0; // pixels per tick
    int mState = 0; // tumble state, it also selects sprite frame
    int mTickCounter = 0;
    bool mIsMoving = false;
};