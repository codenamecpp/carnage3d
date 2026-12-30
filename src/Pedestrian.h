#pragma once

#include "GameDefs.h"
#include "PhysicsDefs.h"
#include "CharacterController.h"
#include "GameObject.h"
#include "Sprite2D.h"
#include "PedestrianStates.h"
#include "Weapon.h"
#include "PedestrianInfo.h"

// defines generic city pedestrian
class Pedestrian final: public GameObject, public SpriteAnimListener
{
    friend class GameObjectsManager;
    friend class PedestrianStatesManager;
    friend class GameCheatsWindow;

public:
    // public for convenience, should not be modified directly
    ePedestrianType mPedestrianTypeID = ePedestrianType_Civilian;

    CharacterController* mController; // controls pedestrian actions

    ePedestrianDeathReason mDeathReason = ePedestrianDeathReason_null; // has meaning only in 'dead state'

    // in car
    Vehicle* mCurrentCar = nullptr;
    Decoration* mTrainCarriage = nullptr; // where pedestrian gets on, rides or gets off
    eCarSeat mCurrentSeat;
    VehicleHandle mRemoteCar;
    VehicleHandle mThroughCar; // pedestrian on foot walks through this car

    int mMaxMoveSpeed = 0; // pixels per tick, zero means no limit
    int mOffscreenTicks = 0; // ticks outside all player views
    bool mIsAmbulanceCalled = false; // for dead pedestrian

    ePedestrianTeam mTeam = ePedestrianTeam_None;
    eScoreEvent mKillScoreEvent = eScoreEvent_KillPedestrian; // set for mission pedestrians
    GameObjectID mKillerID = GAMEOBJECT_ID_NULL;

    // properties
    PedestrianFearFlags mFearFlags = PedestrianFearFlags_None;

    // inventory
    eWeaponID mCurrentWeapon = eWeapon_Fists;
    eWeaponID mChangeWeapon = eWeapon_Fists;
    Weapon mWeapons[eWeapon_COUNT];

    int mArmorHitPoints = 0;

    float mSlideOverCarSortHeight = 0.0f; // car sort height plus one pixel while sliding over car

public:
    // @param id: Unique object identifier, constant
    // @param typeIdentifier: Pedestrian type identifier
    Pedestrian(GameObjectID id, ePedestrianType typeIdentifier);
    ~Pedestrian();

    // override GameObject
    void UpdateFrame() override;
    void SimulationStep() override;
    void DebugDraw(DebugRenderer& debugRender) override;
    void HandleSpawn() override;
    void HandleDespawn() override;
    bool ShouldCollide(GameObject* otherObject) const override;
    void HandleFallingStarts() override;
    void HandleFallsOnGround(float fallDistance) override;
    void HandleFallsOnWater(float fallDistance) override;
    bool ReceiveDamage(const DamageInfo& damageInfo) override;

    // set next weapon type
    void ChangeWeapon(eWeaponID weapon);
    void ChangeToPolice();
    void SetRemap(int remapIndex);

    // Get current weapon state
    // @param weapon: Weapon identifier
    Weapon& GetWeapon();
    Weapon& GetWeapon(eWeaponID weapon);

    void IncArmorMax();
    void DecArmor();
    // Remove weapons, armor and speed-up
    void ClearItems();

    // Run faster for some time, time in car does not count
    void StartSpeedUp();
    bool IsSpeedUp() const { return mSpeedUpTime > 0.0f; }

    // Run slower for short time after bump into other pedestrian
    void SlowDownAtBump();

    // Instant kill, pedestrian will remain in dead state until respawn, does nothing when pedestrian is invincible
    void DieFromDamage(const DamageInfo& damageInfo);
    // Dead pedestrian stands up again
    void Revive();

    // Police cannot be punched
    bool CanBePunched() const;
    // Turn to attacker and knock it down
    void PunchBack(Pedestrian* attacker);

    // Gracefully enter or exit car
    // @param targetCar: Cannot be null
    // @param targetSeat: Cannot be 'any'
    void EnterCar(Vehicle* targetCar, eCarSeat targetSeat);
    void LeaveCar();

    // Force put pedestrian into vehicle or put on the ground
    void PutInsideCar(Vehicle* car, eCarSeat carSeat);
    void PutOnFoot();

    void FallOffBike();

    // Police catches pedestrian, player loses control until respawn
    // @returns false when pedestrian does something that cannot stop now
    bool Arrest();

    // Get RC car when pedestrian controls it, otherwise current car, null when on foot
    Vehicle* GetControlledCar() const;

    // check if pedestrian entering/exiting or driving car at this moment
    bool IsCarPassenger() const;
    bool IsCarDriver() const;
    bool IsEnteringOrExitingCar() const;

    // Walk to train carriage and get on
    void EnterTrain(Decoration* carriage);
    // Appear beside train carriage and walk away from it
    void LeaveTrain(Decoration* carriage, const glm::vec3& position);

    bool IsTrainPassenger() const;
    bool IsEnteringOrExitingTrain() const;

    // check if pedestrian is in specific state
    bool IsIdle() const; // standing, shooting, walking
    bool IsStanding() const;
    bool IsShooting() const;
    bool IsWalking() const;
    bool IsRunning() const;
    // Get top speed on foot, meters per second
    float GetRunSpeed() const;
    bool IsStunned() const;
    bool IsDrowning() const;
    bool IsSlidingOverCar() const;
    bool IsDead() const;
    bool IsArrested() const;
    bool IsDeadOrArrested() const { return IsDead() || IsArrested(); }
    bool IsDies() const;
    bool IsFalling() const;
    bool IsBurn() const;
    bool IsOnTheGround() const;
    bool IsInvincible() const;

    // Whether pedestrian is fall in water
    bool IsInWater() const;

    // Drowned pedestrian leaves no body
    void HideInWater();

    // Whether pedestrian is under human player control
    bool IsHumanPlayerCharacter() const;
    bool IsTeammate(const Pedestrian* otherPedestrian) const;
    // @returns null when pedestrian is not under human player control
    HumanPlayer* GetHumanPlayer() const;

    // Whether pedestrian has specific fears
    bool HasFear_Players() const
    {
        return (mFearFlags & PedestrianFearFlags_Players) > 0;
    }
    bool HasFear_Police() const
    {
        return (mFearFlags & PedestrianFearFlags_Police) > 0;
    }
    bool HasFear_GunShots() const
    {
        return (mFearFlags & PedestrianFearFlags_GunShots) > 0;
    }
    bool HasFear_Explosions() const
    {
        return (mFearFlags & PedestrianFearFlags_Explosions) > 0;
    }
    bool HasFear_DeadPeds() const
    {
        return (mFearFlags & PedestrianFearFlags_DeadPeds) > 0;
    }
    bool HasFear_CarsOnPavement() const
    {
        return (mFearFlags & PedestrianFearFlags_CarsOnPavement) > 0;
    }

    ePedestrianAnimID GetCurrentAnimationID() const;

    // Get current pedestrian control state
    const PedestrianCtlState& GetCtlState() const;

    // Get car that overlaps box, model cars and cars one block or more above or below are ignored
    Vehicle* GetCarInBox(const glm::vec2& boxCenter, const glm::vec2& boxExtents, const Vehicle* ignoreCar = nullptr) const;

    // Speed that controls ask for in meters per second, negative when pedestrian walks backward
    float GetMoveSpeed() const;

    // No other car, building or fence is at the car door
    bool IsCarDoorFree(const Vehicle* car, const glm::vec2& doorPosition) const;

private:
    // override SpriteAnimListener
    bool OnAnimFrameAction(SpriteAnimation* animation, int frameIndex, eSpriteAnimAction actionID) override;

    bool CanRun() const;

    void SetAnimation(ePedestrianAnimID animation, eSpriteAnimLoop loopMode);
    void SetAnimationSprite(); // sprite of current animation frame from ped sprite set
    void SetDead(ePedestrianDeathReason deathReason);
    void SetCarEntered(Vehicle* targetCar, eCarSeat targetSeat);
    void SetCarExited();
    void SetBurnEffectActive(bool isActive);

    void UpdateBurnEffect();
    void UpdateDamageFromRailways();
    void UpdateDrawOrder();

    void UpdateLocomotion();
    void UpdateRunSpeed();
    void UpdateRotation();

    // Detects identifier of current pedestrian state
    ePedestrianState GetCurrentStateID() const;

private:
    ePedestrianAnimID mCurrentAnimID;
    SpriteAnimation mCurrentAnimState;
    PedestrianStatesManager mStatesManager;

    float mCurrentStateTime = 0.0f; // time since current state has started
    float mBurnStartTime = 0.0f;
    float mStandingOnRailwaysTimer = 0.0f; // how long standing on tracks, seconds
    float mSpeedUpTime = 0.0f; // seconds left
    float mRunSpeed = 0.0f; // meters per second
    float mSlideUnderCarMoveSpeed = 0.0f; // move speed when slide under car starts
    int mFallSlideSpeed = 0; // pixels per tick

    int mRemapIndex;
    int mSpriteSet = 0;

    // active effects
    Decoration* mFireEffect = nullptr;
};
