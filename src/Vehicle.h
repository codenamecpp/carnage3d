#pragma once

#include "GameDefs.h"
#include "PhysicsDefs.h"
#include "GameObject.h"
#include "Sprite2D.h"

//////////////////////////////////////////////////////////////////////////

enum eCarTire
{
    eCarTire_Front,
    eCarTire_Rear,
    eCarTire_COUNT
};

//////////////////////////////////////////////////////////////////////////

// defines vehicle instance
class Vehicle final: public GameObject
{
    friend class AiTrafficDriver;
    friend class FireTruckManager;
    friend class GameObjectsManager;
    friend class GameCheatsWindow;
    friend class MissionCrane;
    friend class MissionDoors;
    friend class MissionHelicopter;
    friend class MissionObjects;
    friend class MissionScript;
    friend class PhysicsManager;
    friend class PoliceManager;

public:
    // public for convenience, should not be modified directly
    VehicleInfo* mCarInfo; // cannot be null
    std::vector<Pedestrian*> mPassengers;
    PedestrianHandle mTrafficDriver; // first driver of this car, optional
    float mWaterJetLength = 0.0f; // meters, 0 is usual length
    Pedestrian* mRemoteDriver = nullptr; // drives this RC car from other car
    int mGroundClearancePixels = 3; // sort height above ground

public:
    // @param id: Unique object identifier, constant
    Vehicle(GameObjectID id);

    // override GameObject
    void UpdateFrame() override;
    void SimulationStep() override;
    void DebugDraw(DebugRenderer& debugRender) override;
    void HandleSpawn() override;
    void HandleDespawn() override;
    void HandleCollision(const Collision& collision) override;
    void HandleCollisionWithMap(const MapCollision& collision) override;
    void HandleFallingStarts() override;
    void HandleFallsOnWater(float fallDistance) override;
    void HandleFallsOnGround(float fallDistance) override;
    bool ReceiveDamage(const DamageInfo& damageInfo) override;
    bool ShouldCollide(GameObject* otherObject) const override;

    // adds or removes car passenger
    // @param pedestrian: Pedestrian, cannot be null
    // @param carSeat: Target seat, does not do check if seat is already occupied, cannot be 'any'
    void RegisterPassenger(Pedestrian* pedestrian, eCarSeat carSeat);
    void UnregisterPassenger(Pedestrian* pedestrian);

    bool HasPassengers() const;

    // get car passengers
    Pedestrian* GetCarDriver() const;
    Pedestrian* GetFirstPassenger(eCarSeat carSeat) const;
    bool IsDrivenByPlayer() const;
    
    // Repair vehicle but only if it not wrecked
    void Repair();

    // Bike stands on its stand when rider gets off
    void ParkBike();

    // Rider gets on parked or fallen bike
    void PickUpBike();

    // Offset of the rider sprite from the seat during a wheelie, in metres
    glm::vec2 GetRiderDrawOffset() const;
    bool IsWheelieWarning() const;

    // Show door sprite, 0 is closed door
    void SetDoorFrame(int doorIndex, int frameIndex);
    void StartDoorSound(bool isOpening);

    bool HasHardTop() const;

    // RC car collides only with RC cars and trains
    bool IsModelCar() const;

    // Police car, ambulance or fire truck
    bool IsEmergencyCar() const;

    // Train or tram
    bool IsRailCar() const;
    bool IsTrain() const; // not wrecked, cars cannot push it

    // Moving train pushes car away from hit point
    void HandleTrainHit(const glm::vec2& hitPoint);

    // Bus type (bus, coach, fire truck, tanker), juggernaut cab, train or tram
    bool IsLongVehicle() const;

    // Long car that AI drives to some place
    bool IsLongCarOnRoute() const;

    bool IsLocked() const { return mIsLocked; }
    void SetLocked(bool isLocked) { mIsLocked = isLocked; }

    // Static car does not move and gets no damage from hits
    void SetStatic(bool isStatic);

    // Siren and its lights, only police car, ambulance and fire truck have them
    bool IsSirenOn() const { return mIsSirenOn; }
    void SetSirenOn(bool isSirenOn);
    // First press starts siren, next ones turn on horn until key is released
    void PressSirenKey();
    // Second siren sound, for police car that chases player
    void SetSirenHorn(bool isSirenHorn) { mIsSirenHorn = isSirenHorn; }

    // Alarm starts only one time, it has no effect on cars without alarm
    void StartAlarm();
    void StopAlarm();
    bool IsAlarmActive() const { return mIsAlarmActive; }

    // get door index for specific seat
    // @param carSeat: Seat identifier, 'any' treated as driver
    int GetDoorIndexForSeat(eCarSeat carSeat) const;

    // get position of specific door in local or world coords
    // local coords is relative to car center
    // @param doorIndex: Door
    // @param out: Position in meters
    bool GetDoorPosLocal(int doorIndex, glm::vec2& out) const;
    bool GetDoorPos(int doorIndex, glm::vec2& out) const;
    // Get place where pedestrian gets in through the door for the specific seat
    glm::vec2 GetEnterPosition(eCarSeat carSeat) const;

    // get position of specific seat in local or world coords
    // local coords is relative to car center
    // @param carSeat: Seat
    // @param out: Position in meters
    bool GetSeatPosLocal(eCarSeat carSeat, glm::vec2& out) const;
    bool GetSeatPos(eCarSeat carSeat, glm::vec2& out) const;
    
    bool IsSeatPresent(eCarSeat carSeat) const;

    // Test whether vehicle is wrecked
    bool IsWrecked() const;
    bool IsBurn() const;
    bool IsCriticalDamageState() const;

    // Whether vehicle is fall in water
    bool IsInWater() const;

    // Get current vehicle damage level
    int GetCurrentDamage() const;

    // Get vehicle damage level at which vehicle explodes
    int GetMaxDamage() const;

    bool HasInvinciblePassenger() const;

    void IncThrust();

    bool IsInAir() const;

    // Helicopter is above ground and its driver controls its height
    bool IsFlying() const;

    // Get current vehicle speed in meters per hour
    float GetCurrentSpeed() const;

    // Get speed, pixels per tick
    int GetSpeedPixels() const;

    // Get collision box corners in local space
    void GetChassisCornersLocal(glm::vec2 corners[4]) const;

    // Whether collision box overlaps axis aligned box
    bool IsChassisOverlappingBox(const glm::vec2& boxCenter, const glm::vec2& boxExtents) const;

    // Whether car that moves on pavement scares pedestrian at position
    // @param position: Pedestrian position, meters
    bool IsScaringPedestrianAt(const glm::vec3& position) const;

    // Car is out of control after hit with car or wall, it moves only with physics forces and ai driver does not move it
    bool IsOutOfControl() const;

    // Ai driver moves car, car does not steer or get tyre forces
    bool IsDrivenByAi() const;

    // New bomb also repairs car
    void SetBomb(eCarBomb bombType);
    // Driver starts timer of bomb or explodes it at once
    void ArmBomb();

    // Car moves slower than rest speed on each axis
    bool IsAtRest() const;

    // Moving tank drives through other cars and train wrecks, but not through tanks and trains
    bool DrivesThrough(const Vehicle* otherCar) const;

    // Process one game tick of hits with map objects
    void UpdateHits();

private:
    void SetWrecked();
    void Explode();
    void SetupMassData();

    // Get driver that sends control inputs, null when driver controls RC car
    Pedestrian* GetControllingDriver() const;
    void SetupDeltaAnimations();
    void UpdateDeltaAnimations();
    void UpdateEngineSound();
    void UpdateSkidSound(int speed);
    void UpdateMusicSound();
    void UpdateTruckSounds(int speed);
    void UpdateDamagedEngineSound(int speed);
    void UpdateBurningSound();
    void UpdateSkidMarks();
    void CreateSkidMark(const glm::vec2& localPosition, cxx::angle_t heading, int& bloodSkidMarks);
    void UpdateHorn();
    void UpdateAlarm();
    void StartBombTimer();
    void UpdateBomb();
    void CreateLandingSparks(); // one spark at each corner
    void ExplodeBomb();
    void PlayHornSound(eCarSfxChannelIndex channel);
    void PlayLoopSound(eCarSfxChannelIndex channel, SfxSampleIndex sfxIndex, float pitch);

    void SetRemap(int remapIndex);
    // Color changes only on screen and for cranes, scripts and shops still find old color
    void SetDrawnRemap(int remapIndex);
    void SetBurnEffectActive(bool isActive);
    void UpdateBurnEffect();
    void CreateTurret(cxx::angle_t turretAngle);
    void DestroyTurret();
    void UpdateTurret();
    void SetTurretAngle(cxx::angle_t turretAngle);
    // Turn turret to point, @returns true when it aims at point
    bool AimTurret(const glm::vec2& point, float maxRotationDegrees);
    glm::vec2 GetTurretMuzzlePosition() const;
    void SetWaterJetActive(bool isActive);
    void SetWaterJetLength(float jetLength);
    void UpdateWaterJet(bool isActive);
    void FireTankGun(Pedestrian* carDriver);
    // Horn key turns turret of tank and moves helicopter up, so they have no horn
    // Fire truck has no horn while player turns its hose
    bool IsHornOn() const;
    void CreateRotorBlades();
    void DestroyRotorBlades();
    // Special key moves helicopter up, fire key moves it down
    void UpdateFlight();
    void UpdateRotorSpeed(bool isFaster, float ticks);
    // Helicopter wreck on ground does not block cars and pedestrians, they go over its pieces
    void BreakIntoDebris();
    void UpdateDamageFromRailways();
    void UpdateMapContactDamage();
    void UpdateFallDamage();

    // Update height of car in air, one simulation step
    // @param groundHeight: Ground height under car center, meters
    // @returns true when car lands
    bool UpdateFallHeight(float groundHeight);

    // Hold car in air while one of its corners is on ledge, slow car is pushed off it
    // @returns false when car can fall
    bool HoldOnLedge();

    // Move car back from side of ledge that is too high for it
    void BounceFromLedge();

    // @param hitPoint: Hit car corner and direction from wall to car
    void BounceFromWall(const ContactPoint& hitPoint);

    // Car stays at wall in game tick of hit
    void UpdateWallHit();

    // Car that still drives into wall after hit stays in place, until wall pushes it away
    void StopAtWall(const ContactPoint& hitPoint, bool isFence);

    // Get velocity of last simulation step without effect of wall
    glm::vec2 GetDriveVelocity() const;

    // @param wallNormal: Direction from wall to car
    // @returns false when car only touches wall
    bool IsDrivingInto(const glm::vec2& wallNormal) const;

    // Get reversed velocity without part that car loses at hit
    glm::vec2 GetBounceVelocity(const glm::vec2& hitVelocity) const;

    // Get number of chassis corners that go into building wall in next moment
    int GetCornersInWallCount() const;

    void UpdateOutOfControl();

    // Bike falls on side and its driver falls off
    void KnockOverBike();
    void UpdateWheelie();
    bool IsStandingBike() const;
    void SetBikeSprite(int spriteOffset);

    // Add damage, it stops at max damage
    void AddDamage(int damage);
    // Damage from hit or fall, static or damage proof car does not get it
    void AddCollisionDamage(int damage);

    // Car of invincible player does not get more damage
    void SetCurrentDamage(int damage);

    int ComputeCollisionDamage(const Vehicle* otherCar) const;

    // Get damage and crash score from hit with other car, both cars are on ground
    // @param hitPoint: Position, meters
    void ReceiveCarHit(Vehicle* otherCar, const glm::vec2& hitPoint);

    // Hit other car and stop at it
    // @param hitPoint: Position and direction from other car to this car
    void HandleCarCollision(Vehicle* otherCar, const ContactPoint& hitPoint);

    // Keep car in place after hit, it loses speed until hit car moves away
    void WaitForHitCar();

    // Damage other car and push it away
    // @param hitPoint: Position, meters, center of tank that drives over car
    void HitCar(Vehicle* otherCar, const glm::vec2& hitPoint);

    // Get crash sound by speed before last simulation step
    SfxSampleIndex GetCrashSound() const;

    // Get speed before last simulation step, pixels per tick
    int GetHitSpeedPixels() const;

    void HandleObstacleHit(Obstacle* obstacle);
    void HandleCrateHit(Crate* crate);
    void HandlePowerupHit(Powerup* powerup);

    // Play one shot level sound at car position on shared channels
    void StartPositionalSound(SfxSampleIndex sfxIndex);

    // Break car part that is near the point
    // @param worldPoint: Position, meters
    void SetDamageDeltaAtPoint(const glm::vec2& worldPoint);

    // Whether ground under some chassis corner is slope
    bool HasCornerOnSlope() const;

    SpriteDeltaBits GetSpriteDeltas() const;

    // physics stuff

    void GetChassisCorners(glm::vec2 corners[4]) const;
    void GetTireCorners(eCarTire tireID, glm::vec2 corners[4]) const;

    struct DriveCtlState
    {
        float mSteerDirection = 0.0f;
        float mDriveDirection = 0.0f;
        bool mHandBrake = false;
    };

    void UpdateSteer(const DriveCtlState& currCtlState);
    void UpdateTyreForces(const DriveCtlState& currCtlState);

    // Apply tyre friction and drive force at tyre position
    // @returns Lateral force
    float ApplyTyreForce(eCarTire tireID, float forwardFriction, float lateralFriction, float driveForce);

    // Get tire velocities
    glm::vec2 GetTireLateralVelocity(eCarTire tireID) const;
    glm::vec2 GetTireForwardVelocity(eCarTire tireID) const;

    // Get tire forward direction and position in world space
    glm::vec2 GetTirePosition(eCarTire tireID) const;
    glm::vec2 GetTireForward(eCarTire tireID) const;
    glm::vec2 GetTireLateral(eCarTire tireID) const;

    glm::vec2 GetTireLocalPos(eCarTire tireID) const;
    glm::vec2 GetTireLocalForward(eCarTire tireID) const;
    glm::vec2 GetTireLocalLateral(eCarTire tireID) const;

private:
    SpriteAnimation mDoorsAnims[MAX_CAR_DOORS];
    SpriteAnimation mEmergLightsAnim;
    SpriteAnimation mDrivingDeltaAnim;
    SpriteDeltaBits mDamageDeltaBits;
    SpriteDeltaBits mPrevDeltaBits;

    Decoration* mTurret = nullptr;
    Decoration* mTurretBarrel = nullptr;
    cxx::angle_t mTurretAngle;
    glm::vec3 mTurretMountPosition; // turret pivot point, local space
    float mTurretPivotOffset = 0.0f; // distance from the pivot point to the turret sprite center
    float mTurretMuzzleOffset = 0.0f; // distance from the turret sprite center to the muzzle
    std::vector<Decoration*> mWaterJetParts;
    Decoration* mRotorBlades = nullptr;
    float mTankGunLastFireTime = 0.0f;

    // active effects
    Decoration* mFireEffect = nullptr;
    float mBurnStartTime = 0.0f;
    GameTicksCounter mRailwaysTicks;
    float mExplosionWaitTime = 0.0f;
    float mFallDamagePixels = 0.0f; // fall pixels not counted as damage yet
    float mFallPrevHeight = 0.0f;
    float mLedgeHoldTime = 0.0f; // seconds in this fall
    bool mMapContact = false; // touched map in last simulation step
    bool mObstacleCollision = false; // touched solid object or car on last game tick
    bool mCarCollision = false; // hit other car since last game tick
    VehicleHandle mHitCar; // optional, car waits until hit car moves away
    glm::vec2 mHitCarPosition; // at hit, meters
    glm::vec2 mCarHitNormal; // direction from hit car to this car
    float mCarHitTicks = 0.0f; // game ticks after hit
    SfxSampleIndex mHitSound = SfxLevel_COUNT; // level sound of hit since last game tick, SfxLevel_COUNT is no hit
    bool mPrevMapContact = false;
    glm::vec2 mStepStartVelocity; // velocity before last simulation step, meters per second
    cxx::angle_t mStepStartOrientation;
    float mWallHitTicks = 0.0f; // game ticks until car moves away from wall
    glm::vec2 mWallBounceVelocity; // car gets it when it moves away from wall, meters per second
    float mWallStopTicks = 0.0f; // game ticks that car drives into wall without move

    int mRemapIndex = NO_REMAP;
    int mDrawnRemapIndex = NO_REMAP;
    bool mIsMissionCar = false; // mission file created this car
    bool mIsLocked = false; // player cannot get in
    eCarBomb mBombType = eCarBomb_None;
    bool mExplodesAtTarget = false; // for car that hunts pedestrian
    float mBombTimeLeft = 0.0f; // seconds
    int mSpriteIndex = 0;
    int mCurrentDamage = 0;
    bool mIsDamageProof = false; // no damage from hits and falls, until someone enters this car or player leaves it
    PedestrianHandle mDestroyedBy; // who destroyed this car, optional
    PedestrianHandle mShooter; // who shot or burned this car last, optional
    VehicleHandle mEscortLeader; // optional
    bool mIsEscortGuard = false; // hunts player that attacks escort
    float mCurrentThrust = 0.0f; // engine force, damage makes it lower
    eCarAlarm mAlarmType = eCarAlarm_COUNT; // eCarAlarm_COUNT is no alarm
    bool mIsAlarmActive = false;
    bool mIsSirenOn = false;
    bool mIsSirenHorn = false; // siren was on at last press of horn key, or police car has obstacle ahead

    bool mCarWrecked = false;
    bool mStatic = false;
    bool mBikeFallen = false;
    float mWheelieTime = 0.0f; // effective lift time in seconds, decreases when the rider releases either control
    int mWheelieEndSpriteOffset = 0; // bike frame before the wheelie
    bool mIsOutOfControl = false;
    bool mIsFlying = false;
    float mRotorSampleRate = 0.0f; // rotor sound gets faster while helicopter climbs or accelerates
    bool mIsHeld = false; // car stays in place and loses speed
    Transform mHeldTransform;

    // physics params
    float mFrontTireOffset = 0.0f; // steer
    float mRearTireOffset = 0.0f; // drive
    float mSteeringAngleRadians = 0.0f;
    float mSteeringAngleWorld = 0.0f; // front tyres direction in world space, radians
    float mSkidValue = 0.0f; // sum of tyres lateral forces
    int mAirBrakeSpeed = 0; // top speed since last stop, pixels per tick
    float mDriveForce = 0.0f; // engine force on last simulation step
    float mSkidMarkTime = 0.0f; // time to next skid mark, seconds
    int mBloodSkidMarks[2] = {}; // blood skid marks left for each rear tyre
    DriveCtlState mCtlState;
};