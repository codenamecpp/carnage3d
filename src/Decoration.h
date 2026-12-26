#pragma once

#include "GameObject.h"

class Decoration final: public GameObject
{
    friend class GameObjectsManager;

public:
    Decoration(GameObjectID id, GameObjectInfo* desc);

    // override GameObject
    void UpdateFrame() override;
    void DebugDraw(DebugRenderer& debugRender) override;
    void HandleSpawn() override;

    // Setup current position and rotation
    void SetScale(float scale);
    void SetLifeDuration(int numAnimationCycles);

    // Show animation frame, animation continues from it
    void SetAnimationFrame(int frameIndex);

    // Stop animation and show animation frame
    void ShowFrame(int frameIndex);

    // Play animation one time and keep last frame
    void PlayOnce();

    void SetAnimationPaused(bool isPaused);

    // Get position in current animation cycle, from 0 to 1
    float GetAnimationCycleProgress() const;

    // Set decoration move in direction
    // @param moveVelocity: Move velocity, meters per second
    void SetMoveVelocity(const glm::vec3& moveVelocity);

    // Change current draw order for decoration object
    void SetDrawOrder(eSpriteDrawOrder drawOrder);

    // Set pedestrian that decoration belongs to, for example blood
    void SetOwner(Pedestrian* owner);

    int GetObjectType() const;
    bool IsSkidMark() const;

private:
    // Fire scares pedestrians near it, fire that is not on other object burns what touches it
    void UpdateFire();
    bool IsFire() const;

    // Blood on ground stays for some time after its body is gone
    void UpdateBlood();

private:
    SpriteAnimation mAnimationState;
    glm::vec3 mMoveVelocity;
    int mLifeDuration = 0; // number of animation cycles before decoration will be deleted, or 0 for endless lifetime
    int mObjectType = GameObjectType_Null;
    GameTicksCounter mFireTicks;
    PedestrianHandle mOwner; // optional
    float mTimeWithoutBody = 0.0f; // for blood, seconds
};