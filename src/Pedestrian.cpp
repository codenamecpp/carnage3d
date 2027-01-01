#include "stdafx.h"
#include "Pedestrian.h"
#include "PhysicsManager.h"
#include "GameMapManager.h"
#include "SpriteBatch.h"
#include "SpriteManager.h"
#include "RenderingManager.h"
#include "PedestrianStates.h"
#include "Vehicle.h"
#include "TimeManager.h"
#include "GameObjectsManager.h"
#include "CarnageGame.h"
#include "Collision.h"
#include "GameObjectHelpers.h"
#include "Trains.h"
#include "GameCheatsWindow.h"

static const int UniformSpriteSet = 1;
static const int UniformElectrocutedShift = 73; // frames, uniform set has electrocuted frames earlier
static const int UniformMachinegunShift = 48; // frames, uniform set has standing machine gun frames earlier
static const float RunSpeedGainPerTick = 1.0f; // pixels per tick
static const int PulledRiderSortOffset = 8; // pixels, above ground
static const int CarDoorBoxHalfSize = 4; // pixels
static const int CarDoorFenceBoxHalfSize = 8; // pixels

Pedestrian::Pedestrian(GameObjectID id, ePedestrianType typeIdentifier)
    : GameObject(eGameObjectClass_Pedestrian, id)
    , mPedestrianTypeID(typeIdentifier)
    , mController()
    , mCurrentAnimID(ePedestrianAnim_Null)
    , mStatesManager(this)
    , mRemapIndex(NO_REMAP)
{
    debug_assert(mPedestrianTypeID < ePedestrianType_COUNT);
    mCurrentAnimState.SetListener(this);
    ClearItems();
}

Pedestrian::~Pedestrian()
{
    if (mController)
    {
        mController->AssignCharacter(nullptr);
    }
}

void Pedestrian::HandleSpawn()
{
    debug_assert(mPedestrianTypeID < ePedestrianType_COUNT);
    PedestrianInfo& pedestrianInfo = gGameMap.mStyleData.mPedestrianTypes[mPedestrianTypeID];

    mFearFlags = pedestrianInfo.mFearFlags;

    SetRemap(pedestrianInfo.mRemapIndex);

    // police and medics wear uniforms
    const bool isUniformed = (mPedestrianTypeID == ePedestrianType_Police) || (mPedestrianTypeID == ePedestrianType_Medical);
    mSpriteSet = isUniformed ? UniformSpriteSet : 0;

    mCurrentStateTime = 0.0f;

    mBurnStartTime = 0.0f;
    mStandingOnRailwaysTimer = 0.0f;
    mRunSpeed = gGameParams.mPedestrianRunSpeed;

    // create physical body
    CollisionShape collisionShape;
    collisionShape.SetAsCircle(gGameParams.mPedestrianBoundsSphereRadius);
    PhysicsMaterial physicsMaterial;
    physicsMaterial.mDensity = 0.3f; // todo: magic numbers
    PhysicsBody* physicsBody = gPhysics.CreateBody(this, collisionShape, physicsMaterial,
        CollisionGroup_Pedestrian, CollisionGroup_All,
        ColliderFlags_None,
        PhysicsBodyFlags_FixRotation);
    debug_assert(physicsBody);
    SetPhysics(physicsBody);

    mDeathReason = ePedestrianDeathReason_null;
    mCurrentAnimID = ePedestrianAnim_Null;

    PedestrianStateEvent evData { ePedestrianStateEvent_Spawn };
    mStatesManager.ChangeState(ePedestrianState_StandingStill, evData); // force idle state
}

void Pedestrian::HandleDespawn()
{
    SetBurnEffectActive(false);
    SetCarExited();

    GameObject::HandleDespawn();
}

bool Pedestrian::ShouldCollide(GameObject* otherObject) const
{
    return false;
}

void Pedestrian::HandleFallingStarts()
{
    debug_assert(mPhysicsBody);

    glm::vec2 direction = mPhysicsBody->GetLinearVelocity();
    if (glm::length2(direction) > 0.0f)
    {
        direction = glm::normalize(direction);
        debug_assert(!glm::isnan(direction.x) && !glm::isnan(direction.y));
    }
    else
    {
        direction = mTransform.GetDirectionVector();
    }
    mPhysicsBody->ClearForces();
    mPhysicsBody->SetLinearVelocity(direction * gGameParams.mPedestrianFallMoveSpeed);

    // notify
    PedestrianStateEvent evData { ePedestrianStateEvent_FallFromHeightStart };
    mStatesManager.ProcessEvent(evData);
}

void Pedestrian::HandleFallsOnGround(float fallDistance)
{
    debug_assert(mPhysicsBody);

    // notify
    PedestrianStateEvent evData { ePedestrianStateEvent_FallFromHeightEnd };
    mStatesManager.ProcessEvent(evData);

    // damage
    if (fallDistance > 0.0f)
    {
        DamageInfo damageInfo;
        damageInfo.SetFallDamage(fallDistance);
        ReceiveDamage(damageInfo);
    }
}

void Pedestrian::HandleFallsOnWater(float fallDistance)
{
    debug_assert(mPhysicsBody);

    SetBurnEffectActive(false);
    if (IsDead() || IsDies())
    {
        HideInWater();
        return;
    }

    PedestrianStateEvent evData { ePedestrianStateEvent_WaterContact };
    mStatesManager.ProcessEvent(evData);
}

void Pedestrian::UpdateFrame()
{
    if (mController)
    {
        mController->OnCharacterUpdateFrame();
    }

    float deltaTime = gTimeManager.mGameFrameDelta;
    if (mCurrentAnimState.UpdateFrame(deltaTime))
    {
        SetAnimationSprite();
    }

    // update weapons state
    for (Weapon& currWeapon: mWeapons)
    {
        currWeapon.UpdateFrame();
    }

    // change weapon
    if (mCurrentWeapon != mChangeWeapon)
    {
        if (GetWeapon().IsOutOfAmmunition() || GetWeapon().IsReadyToFire())
        {
            mCurrentWeapon = mChangeWeapon;
            // notify current state
            PedestrianStateEvent evData { ePedestrianStateEvent_WeaponChange };
            mStatesManager.ProcessEvent(evData);
        }
    }

    mCurrentStateTime += deltaTime;
    if (mCurrentCar == nullptr)
    {
        mSpeedUpTime = std::max(mSpeedUpTime - deltaTime, 0.0f);
    }
    UpdateRunSpeed();

    UpdateDamageFromRailways();

    // update current state logic
    mStatesManager.ProcessFrame();

    UpdateBurnEffect();
    UpdateDrawOrder();
}

void Pedestrian::SimulationStep()
{
    mStatesManager.ProcessSimulationFrame();

    // car hits ped when cars cover 2x2 pixel boxes 1 pixel ahead and 2 pixels behind ped
    const glm::vec2 direction = mPhysicsBody->GetSignVector();
    const glm::vec2 aheadBoxCenter = mTransform.GetPosition2() + direction * Convert::PixelsToMeters(1);
    const glm::vec2 behindBoxCenter = mTransform.GetPosition2() - direction * Convert::PixelsToMeters(2);
    const glm::vec2 boxExtents (Convert::PixelsToMeters(1));
    bool isCoveredAhead = false;
    Vehicle* hitCarObject = nullptr;

    // inspect current contacts
    for (const Contact& currContact: mObjectsContacts)
    {
        if (Powerup* powerup = ToPowerup(currContact.mThatObject))
        {
            if (!mCurrentCar && !IsDead())
            {
                powerup->PickUp(this);
            }
            continue;
        }

        // check car hit
        Vehicle* contactCar = ToVehicle(currContact.mThatObject);
        if (contactCar && (mThroughCar != contactCar) && !contactCar->IsModelCar())
        {
            if (IsSlidingOverCar())
            {
                mSlideOverCarSortHeight = std::max(mSlideOverCarSortHeight, contactCar->GetSortHeight() + Convert::PixelsToMeters(1));
            }
            isCoveredAhead = isCoveredAhead || contactCar->IsChassisOverlappingBox(aheadBoxCenter, boxExtents);
            if ((hitCarObject == nullptr) && contactCar->IsChassisOverlappingBox(behindBoxCenter, boxExtents))
            {
                hitCarObject = contactCar;
            }
        }
    }

    if (isCoveredAhead && hitCarObject)
    {
        DamageInfo damageInfo;
        damageInfo.SetCarHitDamage(hitCarObject);
        ReceiveDamage(damageInfo);
    }

    UpdateRotation();
    UpdateLocomotion();
}

void Pedestrian::UpdateDrawOrder()
{
    eSpriteDrawOrder newDrawOrder = eSpriteDrawOrder_Pedestrian;

    if (mCurrentCar && !IsDead())
    {
        newDrawOrder = eSpriteDrawOrder_CarPassenger;
        if (mCurrentCar->IsWheelieWarning())
        {
            // Use the same sort height so the bike covers the rider on slopes too.
            mDrawSprite.mSortHeight = mCurrentCar->GetSortHeight();
        }
        else if (mStatesManager.IsBesideBike())
        {
            newDrawOrder = eSpriteDrawOrder_Pedestrian;
        }
        else if (!mCurrentCar->HasHardTop())
        {
            newDrawOrder = eSpriteDrawOrder_ConvetibleCarPassenger;
        }
    }
    else
    {
        if (GetCurrentStateID() == ePedestrianState_SlideOnCar)
        {
            newDrawOrder = eSpriteDrawOrder_JumpingPedestrian;
        }

        if (IsStunned() || IsDead())
        {
            newDrawOrder = eSpriteDrawOrder_Corpse;
        }
    }

    const bool isAboveBike = mStatesManager.IsPulledOverBike();
    SetMinSortHeight(isAboveBike ? (mTransform.mPosition.y + Convert::PixelsToMeters(PulledRiderSortOffset)) : 0.0f);

    if (mFireEffect)
    {
        mFireEffect->SetDrawOrder(newDrawOrder);
    }

    mDrawSprite.mDrawOrder = newDrawOrder;
}

void Pedestrian::UpdateLocomotion()
{
    debug_assert(mPhysicsBody);

    float walkingSpeed = 0.0f;

    bool isSlideOverCar = (ePedestrianState_SlideOnCar == GetCurrentStateID());
    bool isSlideUnderCar = (ePedestrianState_SlideUnderCar == GetCurrentStateID());

    if (isSlideOverCar)
    {
        walkingSpeed = gGameParams.mPedestrianSlideOnCarSpeed;
    }
    else if (isSlideUnderCar)
    {
        walkingSpeed = mSlideUnderCarMoveSpeed + gGameParams.mPedestrianSlideUnderCarSpeed;
    }
    else if (IsStunned() || IsDies())
    {
        walkingSpeed = Convert::PixelsPerTickToMetersPerSecond((float) mFallSlideSpeed);
    }
    else if (IsIdle() || IsDrowning())
    {
        walkingSpeed = GetMoveSpeed();
    }
    else if (IsEnteringOrExitingTrain())
    {
        walkingSpeed = (mCurrentAnimID == ePedestrianAnim_Run) ? gGameParams.mPedestrianRunSpeed : gGameParams.mPedestrianWalkSpeed;
    }

    glm::vec2 desiredVelocity (0.0f, 0.0f);
    if (walkingSpeed)
    {
        desiredVelocity = mPhysicsBody->GetSignVector() * walkingSpeed;

        if (IsIdle() || IsDrowning())
        {
            // prevent walking through cars
            for (const Contact& currContact: mObjectsContacts)
            {
                if (!currContact.mThatObject->IsVehicleClass() || (mThroughCar == currContact.mThatObject))
                    continue;

                const ContactPoint& cp = currContact.mContactPoints[0];
                if (glm::dot(-cp.mNormal, desiredVelocity) > 0.0f)
                {
                    desiredVelocity = glm::vec2(0.0f, 0.0f);
                }
            }

            if (gTrains.IsTrainAhead(this))
            {
                desiredVelocity = glm::vec2(0.0f, 0.0f);
            }
        }
    }

    mPhysicsBody->SetLinearVelocity(desiredVelocity);
}

float Pedestrian::GetRunSpeed() const
{
    return (mMaxMoveSpeed > 0) ? std::min(mRunSpeed, Convert::PixelsPerTickToMetersPerSecond((float) mMaxMoveSpeed)) : mRunSpeed;
}

float Pedestrian::GetMoveSpeed() const
{
    const PedestrianCtlState& ctlState = GetCtlState();
    if ((ctlState.mMoveSpeed > 0.0f) && (ctlState.mWalkForward || ctlState.mRun))
        return ctlState.mMoveSpeed;

    if (ctlState.mRun)
        return GetRunSpeed();

    if (ctlState.mWalkBackward)
        return -gGameParams.mPedestrianWalkSpeed;

    if (ctlState.mWalkForward)
        return gGameParams.mPedestrianWalkSpeed;

    return 0.0f;
}

void Pedestrian::UpdateRotation()
{
    cxx::angle_t angularVelocity;

    bool isSlideOverCar = (ePedestrianState_SlideOnCar == GetCurrentStateID());
    bool isSlideUnderCar = (ePedestrianState_SlideUnderCar == GetCurrentStateID());
    if (isSlideOverCar || isSlideUnderCar || IsDrowning() || IsIdle())
    {
        const PedestrianCtlState& ctlState = GetCtlState();
        if ((ctlState.mTurnDirection != 0.0f) || ctlState.mRotateToDesiredAngle)
        {
            if (ctlState.mRotateToDesiredAngle)
            {
                static const float instantTurnSpeed = 360.0f * 10.0f;

                float turnSpeed = instantTurnSpeed;

                const float angleDelta = cxx::wrap_angle_neg_180((ctlState.mDesiredRotationAngle - mPhysicsBody->GetOrientation()).to_degrees());
                const float desiredSpeedPerTurn = gPhysics.GetSimulationStepTime() * turnSpeed;
                if (angleDelta < desiredSpeedPerTurn)
                {
                    turnSpeed = angleDelta / gPhysics.GetSimulationStepTime();
                }

                if (::fabs(turnSpeed) > 1.0f)
                {
                    angularVelocity.set_angle(turnSpeed, cxx::angle_t::units::degrees);
                }
            }
            else
            {
                float turnSpeed = isSlideOverCar ?
                    gGameParams.mPedestrianTurnSpeedSlideOnCar :
                    gGameParams.mPedestrianTurnSpeed;

                angularVelocity = cxx::angle_t::from_degrees(turnSpeed * ctlState.mTurnDirection);
            }
        }
    }

    mPhysicsBody->SetAngularVelocity(angularVelocity);
}

void Pedestrian::DebugDraw(DebugRenderer& debugRender)
{
    if (mCurrentCar == nullptr)
    {
        glm::vec3 position = mPhysicsBody->GetPosition();

        WeaponInfo& meleeWeapon = gGameMap.mStyleData.mWeaponTypes[eWeaponFireType_Melee];

        glm::vec2 signVector = mPhysicsBody->GetSignVector();
        debugRender.DrawLine(position, position +
            glm::vec3(signVector.x * meleeWeapon.mBaseHitRange, 0.0f, signVector.y * meleeWeapon.mBaseHitRange), Color32_White, false);

        cxx::bounding_sphere_t bsphere (mPhysicsBody->GetPosition(), gGameParams.mPedestrianBoundsSphereRadius);
        debugRender.DrawSphere(bsphere, Color32_Orange, false);
    }
}

Weapon& Pedestrian::GetWeapon()
{
    return mWeapons[mCurrentWeapon];
}

Weapon& Pedestrian::GetWeapon(eWeaponID weapon)
{
    debug_assert(weapon < eWeapon_COUNT);
    return mWeapons[weapon];
}

void Pedestrian::ChangeWeapon(eWeaponID weapon)
{
    mChangeWeapon = weapon;
}

void Pedestrian::ChangeToPolice()
{
    mPedestrianTypeID = ePedestrianType_Police;
    mSpriteSet = UniformSpriteSet;
    SetRemap(NO_REMAP);
    SetAnimationSprite();
}

void Pedestrian::EnterCar(Vehicle* targetCar, eCarSeat targetSeat)
{
    debug_assert(targetSeat != eCarSeat_Any);
    debug_assert(targetCar);

    if (targetCar->IsWrecked())
        return;

    float currentSpeed = targetCar->GetCurrentSpeed();
    if ((currentSpeed >= gGameParams.mCarSpeedPassengerCanEnter) || targetCar->IsFlying())
        return;

    if (IsBurn()) // cannot enter vehicle while burn
        return;

    if (IsIdle())
    {
        PedestrianStateEvent evData { ePedestrianStateEvent_EnterCar };
        evData.mTargetCar = targetCar;
        evData.mTargetSeat = targetSeat;
        mStatesManager.ChangeState(ePedestrianState_EnteringCar, evData);
    }
}

void Pedestrian::LeaveCar()
{
    if (IsCarPassenger())
    {
        const float maxSpeed = IsHumanPlayerCharacter() ? gGameParams.mCarSpeedPlayerCanExit : gGameParams.mCarSpeedPassengerCanEnter;
        if ((std::fabs(mCurrentCar->GetCurrentSpeed()) >= maxSpeed) || mCurrentCar->IsFlying())
            return;

        if (IsCarDriver() && IsHumanPlayerCharacter())
        {
            mCurrentCar->SetSirenOn(false); // police officer leaves it on
        }

        // ped goes out over front of car when its door is blocked
        glm::vec2 doorPosition;
        const bool hasDoor = mCurrentCar->GetDoorPos(mCurrentCar->GetDoorIndexForSeat(mCurrentSeat), doorPosition);
        const bool isDoorFree = !hasDoor || IsCarDoorFree(mCurrentCar, doorPosition);

        PedestrianStateEvent evData { ePedestrianStateEvent_ExitCar };
        mStatesManager.ChangeState(isDoorFree ? ePedestrianState_ExitingCar : ePedestrianState_SlideOnCar, evData);
    }
}

bool Pedestrian::Arrest()
{
    if (!IsIdle() && !IsCarPassenger())
        return false;

    PedestrianStateEvent evData { ePedestrianStateEvent_None };
    mStatesManager.ChangeState(ePedestrianState_Arrested, evData);
    if (HumanPlayer* player = GetHumanPlayer())
    {
        player->OnArrested();
    }
    return true;
}

bool Pedestrian::ReceiveDamage(const DamageInfo& damageInfo)
{
    PedestrianStateEvent evData { ePedestrianStateEvent_ReceiveDamage };
    evData.mDamageInfo = damageInfo;
    return mStatesManager.ProcessEvent(evData);
}

bool Pedestrian::CanBePunched() const
{
    const bool isPunching = (GetCurrentStateID() == ePedestrianState_PunchesBack);
    return (mPedestrianTypeID != ePedestrianType_Police) && (IsIdle() || IsStunned() || isPunching);
}

void Pedestrian::PunchBack(Pedestrian* attacker)
{
    PedestrianStateEvent evData { ePedestrianStateEvent_None };
    mStatesManager.ChangeState(ePedestrianState_PunchesBack, evData);
    SetOrientation(attacker->mTransform.mOrientation + cxx::angle_t::from_degrees(180.0f));

    DamageInfo damageInfo;
    damageInfo.SetPunchDamage(this);
    attacker->ReceiveDamage(damageInfo);
}

void Pedestrian::SetAnimation(ePedestrianAnimID animation, eSpriteAnimLoop loopMode)
{
    if (mCurrentAnimID == animation)
    {
        if (mCurrentAnimState.IsActive())
        {
            mCurrentAnimState.SetCurrentLoop(loopMode);
            return;
        }
    }
    else
    {
        mCurrentAnimState.Clear();
        if (!gGameMap.mStyleData.GetPedestrianAnimation(animation, mCurrentAnimState.mAnimDesc))
        {
            debug_assert(false);
        }
        mCurrentAnimID = animation;
    }

    mCurrentAnimState.PlayAnimation(loopMode);
    SetAnimationSprite();
}

void Pedestrian::SetAnimationSprite()
{
    const StyleData& styleData = gGameMap.mStyleData;
    int spriteIndex = mCurrentAnimState.GetSpriteIndex();
    if (mSpriteSet == UniformSpriteSet)
    {
        if ((mCurrentAnimID == ePedestrianAnim_Electrocuted) || (mCurrentAnimID == ePedestrianAnim_LiesOnFloorBones))
        {
            spriteIndex -= UniformElectrocutedShift;
        }
        if (mCurrentAnimID == ePedestrianAnim_ShootMachinegunWhileStanding)
        {
            spriteIndex -= UniformMachinegunShift;
        }
    }

    // uniform set has fewer sprites, a frame that it does not have uses civilian sprite
    const int setSpriteIndex = spriteIndex + (mSpriteSet * PED_SPRITE_SET_SIZE);
    const int pedSpritesEnd = styleData.GetSpriteIndex(eSpriteType_Ped, styleData.GetNumSprites(eSpriteType_Ped));
    SetSprite((setSpriteIndex < pedSpritesEnd) ? setSpriteIndex : spriteIndex);
}

ePedestrianState Pedestrian::GetCurrentStateID() const
{
    return mStatesManager.GetCurrentStateID();
}

Vehicle* Pedestrian::GetControlledCar() const
{
    if (mRemoteCar)
        return mRemoteCar;

    return mCurrentCar;
}

bool Pedestrian::IsCarPassenger() const
{
    ePedestrianState currState = GetCurrentStateID();
    if (currState == ePedestrianState_DrivingCar)
    {
        return true; // includes driver
    }
    return false;
}

bool Pedestrian::IsCarDriver() const
{
    ePedestrianState currState = GetCurrentStateID();
    if (currState == ePedestrianState_DrivingCar)
    {
        // other ped can sit down at this place soon
        return (mCurrentSeat == eCarSeat_Driver) && (mCurrentCar->GetCarDriver() == this);
    }
    return false;
}

bool Pedestrian::IsEnteringOrExitingCar() const
{
    ePedestrianState currState = GetCurrentStateID();
    if (currState == ePedestrianState_EnteringCar || currState == ePedestrianState_ExitingCar)
    {
        return true;
    }
    return false;
}

void Pedestrian::EnterTrain(Decoration* carriage)
{
    debug_assert(carriage);

    if (IsIdle() && !IsBurn())
    {
        PedestrianStateEvent evData { ePedestrianStateEvent_None };
        evData.mTargetCarriage = carriage;
        mStatesManager.ChangeState(ePedestrianState_EnteringTrain, evData);
    }
}

void Pedestrian::LeaveTrain(Decoration* carriage, const glm::vec3& position)
{
    debug_assert(carriage);

    if (IsTrainPassenger())
    {
        PedestrianStateEvent evData { ePedestrianStateEvent_None };
        evData.mTargetCarriage = carriage;
        mStatesManager.ChangeState(ePedestrianState_ExitingTrain, evData);
        SetPosition(position);
    }
}

bool Pedestrian::IsTrainPassenger() const
{
    return GetCurrentStateID() == ePedestrianState_RidingTrain;
}

bool Pedestrian::IsEnteringOrExitingTrain() const
{
    const ePedestrianState currState = GetCurrentStateID();
    return (currState == ePedestrianState_EnteringTrain) || (currState == ePedestrianState_ExitingTrain);
}

bool Pedestrian::IsIdle() const
{
    return IsStanding() || IsWalking();
}

bool Pedestrian::IsStanding() const
{
    ePedestrianState currState = GetCurrentStateID();
    return (currState == ePedestrianState_StandingStill);
}

bool Pedestrian::IsWalking() const
{
    ePedestrianState currState = GetCurrentStateID();
    return (currState == ePedestrianState_Walks || currState == ePedestrianState_Runs);
}

bool Pedestrian::IsRunning() const
{
    ePedestrianState currState = GetCurrentStateID();
    return (currState == ePedestrianState_Runs);
}

bool Pedestrian::IsDrowning() const
{
    return (GetCurrentStateID() == ePedestrianState_Drowning);
}

bool Pedestrian::IsSlidingOverCar() const
{
    return (GetCurrentStateID() == ePedestrianState_SlideOnCar);
}

bool Pedestrian::IsStunned() const
{
    ePedestrianState currState = GetCurrentStateID();
    return currState == ePedestrianState_Stunned;
}

bool Pedestrian::IsArrested() const
{
    return GetCurrentStateID() == ePedestrianState_Arrested;
}

bool Pedestrian::IsDead() const
{
    ePedestrianState currState = GetCurrentStateID();
    return currState == ePedestrianState_Dead;
}

bool Pedestrian::IsDies() const
{
    ePedestrianState currState = GetCurrentStateID();
    return (currState == ePedestrianState_Electrocuted) || (currState == ePedestrianState_Shot);
}

bool Pedestrian::IsFalling() const
{
    return GetCurrentStateID() == ePedestrianState_Falling;
}

void Pedestrian::SetCarEntered(Vehicle* targetCar, eCarSeat targetSeat)
{
    debug_assert(mCurrentCar == nullptr);
    debug_assert(targetCar && targetSeat != eCarSeat_Any);

    mCurrentCar = targetCar;
    mCurrentSeat = targetSeat;
    mPhysicsBody->ClearForces();
    mCurrentCar->RegisterPassenger(this, mCurrentSeat);
}

void Pedestrian::SetCarExited()
{
    if (mCurrentCar == nullptr)
        return;

    mCurrentCar->UnregisterPassenger(this);
    mCurrentCar = nullptr;
}

void Pedestrian::SetDead(ePedestrianDeathReason deathReason)
{
    debug_assert(mDeathReason == ePedestrianDeathReason_null);
    debug_assert(deathReason != ePedestrianDeathReason_null);
    mDeathReason = deathReason;
    mArmorHitPoints = 0;
    mSpeedUpTime = 0.0f;
}

void Pedestrian::Revive()
{
    debug_assert(IsDead());
    mDeathReason = ePedestrianDeathReason_null;
    mIsAmbulanceCalled = false;

    PedestrianStateEvent evData { ePedestrianStateEvent_None };
    mStatesManager.ChangeState(ePedestrianState_StandingStill, evData);
}

void Pedestrian::DieFromDamage(const DamageInfo& damageInfo)
{
    // death that started before cheat was enabled must end
    if (IsInvincible() && !IsDies())
        return;

    PedestrianStateEvent evData { ePedestrianStateEvent_Die };
    evData.mDeathReason = ePedestrianDeathReason_Unknown;
    evData.mDamageInfo = damageInfo;

    switch (damageInfo.mDamageCause)
    {
        case eDamageCause_Gravity:
            evData.mDeathReason = ePedestrianDeathReason_FallFromHeight;
        break;
        case eDamageCause_Electricity:
            evData.mDeathReason = ePedestrianDeathReason_Electrocuted;
        break;
        case eDamageCause_Flame:
            evData.mDeathReason = ePedestrianDeathReason_Fried;
        break;
        case eDamageCause_Water:
            evData.mDeathReason = ePedestrianDeathReason_Drowned;
        break;
        case eDamageCause_CarHit:
            evData.mDeathReason = ePedestrianDeathReason_Smashed;
        break;
        case eDamageCause_Explosion:
            evData.mDeathReason = ePedestrianDeathReason_BlownUp;
        break;
        case eDamageCause_Bullet:
            evData.mDeathReason = ePedestrianDeathReason_Shot;
        break;
        case eDamageCause_Punch:
            evData.mDeathReason = ePedestrianDeathReason_Beaten;
        break;
        default:
        break;
    }

    mStatesManager.ChangeState(ePedestrianState_Dead, evData);
}

void Pedestrian::SetBurnEffectActive(bool activate)
{
    if (activate == IsBurn())
        return;

    if (activate)
    {
        debug_assert(mFireEffect == nullptr);
        GameObjectInfo& objectInfo = gGameMap.mStyleData.mObjects[GameObjectType_LFire];

        mFireEffect = gGameObjectsManager.CreateDecoration(mTransform.mPosition, mTransform.mOrientation, &objectInfo);
        debug_assert(mFireEffect);
        if (mFireEffect)
        {
            mFireEffect->SetLifeDuration(0);
            AttachObject(mFireEffect);
        }
        mBurnStartTime = gTimeManager.mGameTime;
    }
    else
    {
        debug_assert(mFireEffect);
        if (mFireEffect)
        {
            DetachObject(mFireEffect);
        }
        mFireEffect->MarkForDeletion();
        mFireEffect = nullptr;
    }
}

void Pedestrian::UpdateBurnEffect()
{
    if (mFireEffect == nullptr)
        return;

    if (IsDead() || !IsOnTheGround())
        return;

    if (IsInvincible())
    {
        SetBurnEffectActive(false);
        return;
    }

    if (gTimeManager.mGameTime > (mBurnStartTime + gGameParams.mPedestrianBurnDuration))
    {
        DamageInfo damageInfo;
        damageInfo.SetFireDamage(nullptr);
        DieFromDamage(damageInfo);
        return;
    }
}

bool Pedestrian::IsBurn() const
{
    return (mFireEffect != nullptr);
}

bool Pedestrian::IsOnTheGround() const
{
    return !mPhysicsBody->mFalling;
}

bool Pedestrian::IsInvincible() const
{
    return gGameCheatsWindow.mEnableInvinciblePlayer && IsHumanPlayerCharacter();
}

bool Pedestrian::IsInWater() const
{
    return mPhysicsBody->mWaterContact;
}

void Pedestrian::FallOffBike()
{
    PedestrianStateEvent evData { ePedestrianStateEvent_FallOffBike };
    mStatesManager.ProcessEvent(evData);
}

void Pedestrian::HideInWater()
{
    mObjectFlags = (mObjectFlags | GameObjectFlags_Invisible);
    mPhysicsBody->mWaterContact = true;
}

void Pedestrian::PutInsideCar(Vehicle* car, eCarSeat carSeat)
{
    debug_assert(car);
    debug_assert(carSeat < eCarSeat_Any);

    if ((car == nullptr) || (mCurrentCar == car))
        return;

    if (mCurrentCar)
    {
        SetCarExited();
    }

    SetCarEntered(car, carSeat);

    if (!IsDead())
    {
        PedestrianStateEvent evData { ePedestrianStateEvent_None };
        mStatesManager.ChangeState(ePedestrianState_DrivingCar, evData);
    }
}

void Pedestrian::PutOnFoot()
{
    if ((mCurrentCar == nullptr) && (mTrainCarriage == nullptr))
        return;

    if (!IsDead())
    {
        PedestrianStateEvent evData { ePedestrianStateEvent_None };
        mStatesManager.ChangeState(ePedestrianState_StandingStill, evData);
    }
    SetCarExited();
}

bool Pedestrian::IsHumanPlayerCharacter() const
{
    return mController && mController->IsControllerTypeHuman();
}

bool Pedestrian::IsTeammate(const Pedestrian* otherPedestrian) const
{
    if ((mPedestrianTypeID == ePedestrianType_Police) && (otherPedestrian->mPedestrianTypeID == ePedestrianType_Police))
        return true;

    const ePedestrianTeam otherTeam = otherPedestrian->IsHumanPlayerCharacter() ? ePedestrianTeam_Friends : otherPedestrian->mTeam;
    return (mTeam != ePedestrianTeam_None) && (mTeam == otherTeam);
}

HumanPlayer* Pedestrian::GetHumanPlayer() const
{
    return IsHumanPlayerCharacter() ? static_cast<HumanPlayer*>(mController) : nullptr;
}

void Pedestrian::IncArmorMax()
{
    mArmorHitPoints = gGameParams.mPedestrianMaxArmor;
}

void Pedestrian::DecArmor()
{
    mArmorHitPoints = std::max(mArmorHitPoints - 1, 0);
}

void Pedestrian::ClearItems()
{
    for (int currWeapon = 0; currWeapon < eWeapon_COUNT; ++currWeapon)
    {
        mWeapons[currWeapon].Setup((eWeaponID) currWeapon, 0);
    }
    mCurrentWeapon = eWeapon_Fists;
    mChangeWeapon = eWeapon_Fists;
    mArmorHitPoints = 0;
    mSpeedUpTime = 0.0f;
}

void Pedestrian::StartSpeedUp()
{
    mSpeedUpTime = gGameParams.mPedestrianSpeedUpTime;
}

void Pedestrian::SlowDownAtBump()
{
    mRunSpeed = gGameParams.mPedestrianBumpRunSpeed;
}

void Pedestrian::UpdateRunSpeed()
{
    const float maxRunSpeed = IsSpeedUp() ? gGameParams.mPedestrianSpeedUpRunSpeed : gGameParams.mPedestrianRunSpeed;
    const float speedGain = Convert::PixelsPerTickToMetersPerSecond(RunSpeedGainPerTick) * GTA_TICKS_PER_SECOND * gTimeManager.mGameFrameDelta;
    mRunSpeed = std::min(mRunSpeed + speedGain, maxRunSpeed);
}

void Pedestrian::UpdateDamageFromRailways()
{
    if (IsDead() || IsDies())
        return;

    if (mTrainCarriage || !gTrains.IsElectricRailway(mTransform.mPosition))
    {
        mStandingOnRailwaysTimer = 0.0f;
        return;
    }

    // rails do not hurt other characters that stand still
    if (!IsHumanPlayerCharacter() && (mPhysicsBody->GetLinearVelocity() == glm::vec2()))
        return;

    mStandingOnRailwaysTimer += gTimeManager.mGameFrameDelta;
    if (mStandingOnRailwaysTimer > gGameParams.mGameRailwaysDeathDelay)
    {
        DamageInfo damageInfo;
        damageInfo.SetElectricityDamage();
        ReceiveDamage(damageInfo);
    }
}

bool Pedestrian::OnAnimFrameAction(SpriteAnimation* animation, int frameIndex, eSpriteAnimAction actionID)
{
    debug_assert(&mCurrentAnimState == animation);

    ePedestrianState stateID = GetCurrentStateID();
    if ((actionID == eSpriteAnimAction_Footstep) && IsHumanPlayerCharacter())
    {
        if ((stateID == ePedestrianState_Runs) || (stateID == ePedestrianState_Walks))
        {
            SfxSampleIndex sfxIndex = (stateID == ePedestrianState_Runs) ? SfxLevel_FootStep2 : SfxLevel_FootStep1;
            StartGameObjectSound(ePedSfxChannelIndex_Misc, eSfxSampleType_Level, sfxIndex, SfxFlags_RandomPitch);
        }
    }

    // ped opens car door
    if ((actionID == eSpriteAnimAction_CarDoors) && mCurrentCar)
    {
        mCurrentCar->StartDoorSound(true);
    }

    if (actionID == eSpriteAnimAction_Punch)
    {
        StartGameObjectSound(ePedSfxChannelIndex_Voice, eSfxSampleType_Level, SfxLevel_Punch, SfxFlags_RandomPitch);
    }

    return true;
}

ePedestrianAnimID Pedestrian::GetCurrentAnimationID() const
{
    return mCurrentAnimID;
}

bool Pedestrian::CanRun() const
{
    return mRunSpeed >= gGameParams.mPedestrianRunSpeed;
}

void Pedestrian::SetRemap(int remapIndex)
{
    mRemapIndex = remapIndex;
    mRemapClut = (mRemapIndex == NO_REMAP) ? NO_REMAP : (gGameMap.mStyleData.GetPedestrianRemapsBaseIndex() + mRemapIndex);
}

const PedestrianCtlState& Pedestrian::GetCtlState() const
{
    static const PedestrianCtlState dummyCtlState;
    if (mController)
        return mController->mCtlState;

    return dummyCtlState;
}

Vehicle* Pedestrian::GetCarInBox(const glm::vec2& boxCenter, const glm::vec2& boxExtents, const Vehicle* ignoreCar) const
{
    PhysicsQueryResult queryResult;
    gPhysics.QueryObjectsWithinBox(glm::vec3(boxCenter.x, mPhysicsBody->mPositionY, boxCenter.y), boxExtents, queryResult, CollisionGroup_Car);

    for (int icurr = 0; icurr < queryResult.mElementsCount; ++icurr)
    {
        Vehicle* carObject = ToVehicle(queryResult.mElements[icurr].mPhysicsObject->mGameObject);
        if (carObject && (carObject != ignoreCar) && (mThroughCar != carObject) && !carObject->IsModelCar())
            return carObject;
    }
    return nullptr;
}

bool Pedestrian::IsCarDoorFree(const Vehicle* car, const glm::vec2& doorPosition) const
{
    const glm::vec2 boxExtents (Convert::PixelsToMeters(CarDoorBoxHalfSize));
    if (GetCarInBox(doorPosition, boxExtents, car))
        return false;

    const int layer = GameMapManager::GetLayerAtPosition(car->mTransform.mPosition);
    return !gGameMap.IsBuildingInBox(doorPosition, boxExtents, layer) &&
        !gGameMap.IsFenceInBox(doorPosition, glm::vec2(Convert::PixelsToMeters(CarDoorFenceBoxHalfSize)), layer);
}
