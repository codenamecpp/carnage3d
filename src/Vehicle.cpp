#include "stdafx.h"
#include "Vehicle.h"
#include "FireTruckManager.h"
#include "PhysicsManager.h"
#include "PhysicsBody.h"
#include "GameMapManager.h"
#include "SpriteBatch.h"
#include "RenderingManager.h"
#include "SpriteManager.h"
#include "Pedestrian.h"
#include "TimeManager.h"
#include "GameObjectsManager.h"
#include "AudioManager.h"
#include "Collider.h"
#include "GameObjectHelpers.h"
#include "GameCheatsWindow.h"
#include "CarnageGame.h"
#include "TrafficManager.h"
#include "GameTextsManager.h"
#include "Trains.h"
#include "cvars.h"
#include "AiCharacterController.h"
#include "AiManager.h"

// original game physics constants
static const float CarMassScale = 60.0f; // style data mass to kilograms
static const int BikeSeatDistance = 6; // pixels, behind center of bike
static const float CarImpulseScale = CarMassScale * Convert::PixelsPerTickToMetersPerSecond(1.0f); // mass * pixels per tick to newton seconds
static const float CarForceScale = CarImpulseScale * GTA_TICKS_PER_SECOND; // mass * pixels per tick squared to newtons
static const float CarRearTyreCoef = 1.5f;
static const float CoachRearTyreCoef = 3.0f;
static const float CarHandBrakeLateralCoef = 0.6f;
static const float CarSteeringLockAngle = 0.873f; // radians
static const float CarSteeringCenterAngle = 0.139f; // radians
static const float CarSteeringRecenterSpeed = 3.24f; // radians per second, 0.139 per tick
static const float CarRoadAssistSpeed = 0.65f; // radians per second, 0.0278 per tick
static const float CarRampRiseSpeed = Convert::PixelsPerTickToMetersPerSecond(4.0f); // meters per second
static const float CarRoadAssistAngle = glm::radians(11.25f);
static const float CarRoadAssistLockAngle = glm::pi<float>() / FIX16_FULL_TURN;
static const int DriverExitMaxSpeed = 8; // pixels per tick
static const int ShotDriverExitChance = 69; // percent
static const int BikeFallenSpriteOffset = 7;
static const int BikeParkedSpriteOffset = 9;
static const int WheelieLiftSpriteOffset = 10;
static const int WheelieBalanceSpriteOffset = 11;
static const int WheelieWarningSpriteOffset = 12;
static const float WheelieLiftTime = 4.0f / GTA_TICKS_PER_SECOND;
static const float WheelieBalanceTime = 1.5f;
static const float WheelieWarningTime = 0.4f;
static const float WheelieRecoveryRate = 4.0f;
static const float WheelieMinInput = 0.5f;
static const float WheelieMinSpeed = Convert::PixelsPerTickToMetersPerSecond(3.0f);
static const float WheelieSteerScale = 0.5f;
static const float CarBarrierHitSpeedScale = 1.0f / 1.1f; // each game tick
static const float CarMusicGain = 0.8f;
static const int CarCrash2MinSpeed = 7; // pixels per tick
static const int CarCrash3MinSpeed = 17; // pixels per tick
static const int TrainHitDamage = 20;
static const int TrainHitBikeDamage = 90;
static const int TankRocketDamage = 25;
static const int TankExplosionDamage = 4;
static const int TankExplosionMaxDamage = 97; // tank gets explosion damage only below this
static const float CarPushMaxMass = 20.0f;
static const float CarPushScale = 1.0f / 42.0f;
static const float CarHitStopMaxMass = 15.0f;
static const float CarHeldSpeedScale = 0.5f; // each game tick
static const int SirenHornValue = 127;
static const float PlayerHornGain = 80.0f / 127.0f;
static const float AiHornGain = 0.4f;
static const float SirenGain = 0.5f; // siren, its horn and alarm
static const float PlayerEngineGain = 0.8f;
static const float OtherCarGain = 0.6f; // engine and skid
static const float RotorGain = 0.7f;
static const int RotorMinSampleRate = 16000;
static const int RotorMaxSampleRate = 22000;
static const int RotorSampleRateStep = 100; // each game tick
static const int TruckEngine = 6;
static const int AirBrakeMinSpeed = 4; // pixels per tick
static const int DamagedEngineMinDamage = 50;
static const int CarHitShoutMinSpeed = 10; // pixels per tick
static const int CarHitShoutChance = 49; // percent
static const int CarLedgePushMaxSpeed = 4; // pixels per tick
static const float CarLedgeMaxHoldTime = 2.0f; // seconds
static const int CarEngineSampleRates[] = { 18000, 33000, 41000, 48000, 53000, 58000, 62000, 66000, 69500, 72000, 74000, 76500, 77000 };

// engine and skid sounds get louder with speed
static float GetCarSoundGain(int speed, bool isPlayerCar)
{
    const float volume = std::min(std::max(speed, 0) * 1.5f + 40.0f, 100.0f);
    return isPlayerCar ? (volume / 127.0f) : (volume / 100.0f * OtherCarGain);
}

// gear changes every 10 pixels per tick
static int GetGearsSampleRate(int speed)
{
    if (speed < 0)
        return CarEngineSampleRates[std::min(-speed, 12)];

    return CarEngineSampleRates[std::min(speed / 10 + speed % 10 + (speed > 0 ? 1 : 0), 12)];
}

static int GetCarEngineSampleRate(const VehicleInfo* carInfo, SfxSampleIndex sfxIndex, int speed)
{
    switch (carInfo->mSoundFunction)
    {
        case 0:
        {
            int sampleRate = GetGearsSampleRate(speed);
            if (sfxIndex == SfxLevel_FirstCarEngineSound + 9)
                return sampleRate * 2;

            return sampleRate;
        }
        case 1: return GetGearsSampleRate(speed) / 2;
        case 2: return 22050 + ((speed < 0) ? -speed * 400 : speed * 1400);
        case 3: return (22050 + ((speed < 0) ? -speed * 400 : speed * 1400)) * 3;
        case 4: return (std::abs(speed) + 2) * 2000;
        case 5:
        {
            if (speed < 0) return (12 - speed) * 500;
            if (speed < 8) return speed * 333 + 6000;
            if (speed < 12) return speed * 750;
            if (speed < 18) return speed * 500;
            return speed * 333;
        }
    }
    return 0;
}

static const int SkidMarkAreaSize = 2; // blocks

struct SkidMarkArea
{
    int mSkidMarksCount = 0;
    bool mIsBloodNear = false;
};

static SkidMarkArea ScanSkidMarkArea(const glm::vec3& position)
{
    const float maxBloodDistance = Convert::PixelsToMeters(8);

    SkidMarkArea area;
    for (GameObject* gameObject: gGameObjectsManager.mAllObjects)
    {
        bool isBlood = false;
        if (gameObject->IsDecorationClass())
        {
            Decoration* decoration = static_cast<Decoration*>(gameObject);
            int objectType = decoration->GetObjectType();
            isBlood = (objectType == GameObjectType_Blood) || (objectType == GameObjectType_FirstBlood) || (objectType == GameObjectType_BloodPool);

            if (decoration->IsSkidMark() && !decoration->IsMarkedForDeletion() && GameMapManager::IsSameMapCell(decoration->mTransform.mPosition, position, SkidMarkAreaSize))
            {
                ++area.mSkidMarksCount;
            }
        }
        else if (gameObject->IsPedestrianClass())
        {
            isBlood = static_cast<Pedestrian*>(gameObject)->IsDead();
        }

        if (isBlood && !area.mIsBloodNear)
        {
            glm::vec3 distance = glm::abs(gameObject->mTransform.mPosition - position);
            area.mIsBloodNear = (distance.x < maxBloodDistance) && (distance.y < maxBloodDistance) && (distance.z < maxBloodDistance);
        }
    }
    return area;
}

static bool IsDirtSkidMarkLid(int lid)
{
    const GameCityInfo* cityInfo = gCarnageGame.GetCurrentCity();
    return cityInfo && cxx::contains(cityInfo->mDirtLids, lid);
}

static void SetCarSoundSampleRate(SfxEmitter* sfxEmitter, int ichannel, SfxSampleIndex sfxIndex, int sampleRate)
{
    SfxSample* sfxSample = gAudioManager.GetSound(eSfxSampleType_Level, sfxIndex);
    if (sfxSample && (sfxSample->GetSampleRate() > 0))
    {
        sfxEmitter->SetPitch(ichannel, (1.0f * sampleRate) / sfxSample->GetSampleRate());
    }
}

Vehicle::Vehicle(GameObjectID id) : GameObject(eGameObjectClass_Car, id)
    , mCarInfo()
    , mDrivingDeltaAnim()
    , mDamageDeltaBits()
    , mCarWrecked()
{
}

static void AddPlayerScore(Pedestrian* pedestrian, int points, const GameObject* target)
{
    HumanPlayer* player = pedestrian ? pedestrian->GetHumanPlayer() : nullptr;
    if (player)
    {
        player->AddScorePoints(points, target->mTransform.mPosition);
    }
}

static void AddPlayerCrime(Pedestrian* pedestrian, eCrime crime)
{
    HumanPlayer* player = pedestrian ? pedestrian->GetHumanPlayer() : nullptr;
    if (player)
    {
        player->AddCrime(crime);
    }
}

void Vehicle::HandleSpawn()
{
    mRailwaysTicks.Reset();

    debug_assert(mCarInfo);

    mRearTireOffset = Convert::PixelsToMeters(mCarInfo->mDriveWheelOffset);
    mFrontTireOffset = Convert::PixelsToMeters(mCarInfo->mSteeringWheelOffset);
    mSteeringAngleRadians = 0.0f;

    glm::vec3 halfExtents {
        mCarInfo->mDimensions.z * 0.5f,
        mCarInfo->mDimensions.y * 0.5f,
        mCarInfo->mDimensions.x * 0.5f }; // swap z and x

    CollisionShape shapeData;
    shapeData.SetAsBox(halfExtents);

    PhysicsMaterial materialData;
    materialData.mDensity = 80.0f; // todo: magic numbers
    materialData.mFriction = 0.0f;
    materialData.mRestitution = 0.0f;

    PhysicsBody* physicsBody = gPhysics.CreateBody(this, shapeData, materialData, CollisionGroup_Car, CollisionGroup_All, ColliderFlags_None, PhysicsBodyFlags_None);
    debug_assert(physicsBody);
    SetPhysics(physicsBody);
    SetupMassData();

    mSteeringAngleWorld = physicsBody->GetOrientation().to_radians();
    mSkidValue = 0.0f;
    mAirBrakeSpeed = 0;
    mSkidMarkTime = 0.0f;
    mBloodSkidMarks[0] = mBloodSkidMarks[1] = 0;
    mCtlState = DriveCtlState();
    mStepStartVelocity = glm::vec2();
    mFallDamagePixels = 0.0f;
    mFallPrevHeight = 0.0f;
    mMapContact = false;
    mPrevMapContact = false;

    mCarWrecked = false;
    mStatic = false;
    mRemoteDriver = nullptr;
    mGroundClearancePixels = IsModelCar() ? 2 : (mCarInfo->mModelID == eVehicle_Tank) ? 4 : 3;
    mBikeFallen = false;
    mWheelieTime = 0.0f;
    mIsOutOfControl = false;
    mIsFlying = false;
    mRotorSampleRate = RotorMinSampleRate;
    mIsDamageProof = false;
    mBombType = eCarBomb_None;
    mExplodesAtTarget = false;
    mCurrentDamage = 0;
    mCurrentThrust = mCarInfo->mThrust;
    mDamageDeltaBits = 0;
    mPrevDeltaBits = 0;
    mSpriteIndex = mCarInfo->mSpriteIndex;

    SetupDeltaAnimations();

    mDrawSprite.mDrawOrder = eSpriteDrawOrder_Car;
    SetRemap(NO_REMAP);

    CreateTurret(cxx::angle_t());
    CreateRotorBlades();
}

void Vehicle::SetupMassData()
{
    // style data has center of mass and moment of inertia in pixels
    glm::vec2 centerOfMass = Convert::PixelsToMeters(glm::ivec2(mCarInfo->mCy, mCarInfo->mCx));
    float rotationalInertia = mCarInfo->mMoment * MAP_SPRITE_SCALE * MAP_SPRITE_SCALE;
    mPhysicsBody->SetMassData(mCarInfo->mMass * CarMassScale, centerOfMass, rotationalInertia * CarMassScale);
}

void Vehicle::HandleDespawn()
{
    SetBurnEffectActive(false);
    DestroyTurret();
    DestroyRotorBlades();

    // eject passengers
    if (HasPassengers())
    {
        std::vector<Pedestrian*> passengers = mPassengers;
        for (Pedestrian* currPassenger: passengers)
        {
            if (currPassenger->IsMarkedForDeletion())
                continue;

            currPassenger->PutOnFoot();
        }
        mPassengers.clear();
    }

    // force stop sounds
    StopGameObjectSounds();

    gSpriteManager.FlushSpritesCache(mObjectID);

    GameObject::HandleDespawn();
}

void Vehicle::UpdateFrame()
{
    UpdateBurnEffect();
    UpdateTurret();
    UpdateDamageFromRailways();
    UpdateEngineSound();
    UpdateHorn();
    UpdateAlarm();
    if (mRotorBlades)
    {
        mRotorBlades->SetAnimationPaused(!mIsFlying && (GetControllingDriver() == nullptr));
    }
    UpdateBomb(); // also explodes on wrecked car
    if (IsWrecked())
        return;

    // check if car destroyed
    if (IsCriticalDamageState())
    {
        if (mExplosionWaitTime > 0.0f)
        {
            mExplosionWaitTime -= gTimeManager.mGameFrameDelta;
            if (mExplosionWaitTime > 0.0f)
                return;
        }
        if (IsDrivenByAi())
        {
            mPhysicsBody->SetLinearVelocity(glm::vec2(0.0f)); // other cars slide after explosion
        }
        SetWrecked();
        Explode();
        return;
    }

    UpdateDeltaAnimations();
}

void Vehicle::SimulationStep()
{
    // bike at 99 damage falls and breaks
    if (gGameCheatsWindow.mEnableBikeFall && (mCurrentDamage == 99) && IsStandingBike() && !IsInAir())
    {
        KnockOverBike();
        SetCurrentDamage(GetMaxDamage());
    }

    if (mCarInfo->mModelID == eVehicle_Superbike)
    {
        UpdateWheelie();
    }

    DriveCtlState currCtlState;

    if (Pedestrian* carDriver = GetControllingDriver())
    {
        const PedestrianCtlState& ctlState = carDriver->GetCtlState();
        currCtlState.mDriveDirection = ctlState.mAcceleration;
        bool isTurretControl = (mTurret != nullptr) && ctlState.mHorn;
        currCtlState.mSteerDirection = isTurretControl ? 0.0f : ctlState.mSteerDirection;
        currCtlState.mHandBrake = ctlState.mHandBrake;
    }
    if (mCarInfo->mModelID == eVehicle_Helicopter)
    {
        UpdateFlight();
        if (!mIsFlying)
        {
            currCtlState = DriveCtlState();
        }
    }
    mCtlState = currCtlState;

    UpdateMapContactDamage();
    UpdateFallDamage();
    UpdateWallHit();
    UpdateOutOfControl();
    mDriveForce = 0.0f;
    // ai driver moves car by itself until car is out of control (hit)
    if (!IsDrivenByAi() && (mWallHitTicks <= 0.0f))
    {
        UpdateSteer(currCtlState);
        UpdateTyreForces(currCtlState);
    }
    UpdateSkidMarks();

    if (mIsHeld)
    {
        glm::vec3 position(mHeldTransform.mPosition.x, mPhysicsBody->mPositionY, mHeldTransform.mPosition.z);
        mPhysicsBody->SetTransform(position, mHeldTransform.mOrientation);
    }

    WaitForHitCar();

    mStepStartVelocity = mPhysicsBody->GetLinearVelocity();
    mStepStartOrientation = mPhysicsBody->GetOrientation();
}

void Vehicle::DebugDraw(DebugRenderer& debugRender)
{
    glm::vec3 position = mPhysicsBody->GetPosition();

    glm::vec2 corners[4];
    GetChassisCorners(corners);

    float drawHeight = mPhysicsBody->mPositionY;

    glm::vec3 points[4];
    for (int i = 0; i < 4; ++i)
    {
        points[i].x = corners[i].x;
        points[i].z = corners[i].y;
        points[i].y = drawHeight;
    }
    for (int i = 0; i < 4; ++i)
    {
        debugRender.DrawLine(points[i], points[(i + 1) % 4], Color32_Red, false);
    }

    // draw doors
    for (int idoor = 0; idoor < mCarInfo->mDoorsCount; ++idoor)
    {
        glm::vec2 rotated_pos;
        GetDoorPos(idoor, rotated_pos);
        debugRender.DrawCube(glm::vec3(rotated_pos.x, position.y + 0.15f, rotated_pos.y), glm::vec3(0.15f, 0.15f, 0.15f), Color32_Yellow, false);
    }

    if (mCarInfo->mDoorsCount > 0)
    {
        glm::vec2 seatpos;
        GetSeatPos(eCarSeat_Driver, seatpos);
        debugRender.DrawCube(glm::vec3(seatpos.x, position.y + 0.15f, seatpos.y), glm::vec3(0.15f, 0.15f, 0.15f), Color32_Green, false);
    }

    // draw body velocity
    glm::vec2 bodyLinearVelocity = mPhysicsBody->GetLinearVelocity();
    debugRender.DrawLine(
        glm::vec3 {position.x, drawHeight, position.z},
        glm::vec3 {position.x + bodyLinearVelocity.x, drawHeight, position.z + bodyLinearVelocity.y}, Color32_Cyan, false);

    // draw wheels
    for (eCarTire currID: {eCarTire_Rear, eCarTire_Front})
    {
        GetTireCorners(currID, corners);

        for (int i = 0; i < 4; ++i)
        {
            points[i].x = corners[i].x;
            points[i].z = corners[i].y;
            points[i].y = drawHeight;
        }
        for (int i = 0; i < 4; ++i)
        {
            debugRender.DrawLine(points[i], points[(i + 1) % 4], Color32_Yellow, false);
        }

        glm::vec2 forwardVelocity = GetTireForwardVelocity(currID);
        glm::vec2 lateralVelocity = GetTireLateralVelocity(currID);
        glm::vec2 wheelPosition = GetTirePosition(currID);

        debugRender.DrawLine(
            glm::vec3 {wheelPosition.x, drawHeight, wheelPosition.y},
            glm::vec3 {wheelPosition.x + forwardVelocity.x, drawHeight, wheelPosition.y + forwardVelocity.y}, Color32_Green, false);
        debugRender.DrawLine(
            glm::vec3 {wheelPosition.x, drawHeight, wheelPosition.y},
            glm::vec3 {wheelPosition.x + lateralVelocity.x, drawHeight, wheelPosition.y + lateralVelocity.y}, Color32_Red, false);

        glm::vec2 signDirection = GetTireForward(currID);
        debugRender.DrawLine(
            glm::vec3 {wheelPosition.x, drawHeight, wheelPosition.y},
            glm::vec3 {wheelPosition.x + signDirection.x, drawHeight, wheelPosition.y + signDirection.y}, Color32_Yellow, false);
    }
}

SpriteDeltaBits Vehicle::GetSpriteDeltas() const
{
    SpriteDeltaBits deltaBits = mDamageDeltaBits;

    // add doors
    for (int idoor = 0; idoor < MAX_CAR_DOORS; ++idoor)
    {
        if (!mDoorsAnims[idoor].IsNull())
        {
            unsigned int deltaBit = mDoorsAnims[idoor].GetSpriteIndex();
            deltaBits |= deltaBit;
        }
    }

    // add emergency lights
    if (mEmergLightsAnim.IsActive())
    {
        unsigned int deltaBit = mEmergLightsAnim.GetSpriteIndex();
        deltaBits |= deltaBit;
    }

    if (mDrivingDeltaAnim.IsActive())
    {
        unsigned int deltaBit = mDrivingDeltaAnim.GetSpriteIndex();
        deltaBits |= deltaBit;
    }

    return deltaBits;
}

void Vehicle::SetupDeltaAnimations()
{
    SpriteInfo& spriteInfo = gGameMap.mStyleData.mSprites[mSpriteIndex];
    SpriteDeltaBits deltaBits = spriteInfo.GetDeltaBits();

    mEmergLightsAnim.Clear();
    mDrivingDeltaAnim.Clear();
    for (int idoor = 0; idoor < MAX_CAR_DOORS; ++idoor)
    {
        mDoorsAnims[idoor].Clear();
    }

    if (deltaBits == 0)
        return;

    SpriteDeltaBits maskBits = BIT(CAR_LIGHTING_SPRITE_DELTA_0) | BIT(CAR_LIGHTING_SPRITE_DELTA_1);
    if ((deltaBits & maskBits) == maskBits)
    {
        mEmergLightsAnim.mAnimDesc.mFrameRate = CAR_DELTA_ANIMS_SPEED;
        mEmergLightsAnim.mAnimDesc.SetFrames(
        {
            BIT(CAR_LIGHTING_SPRITE_DELTA_0), BIT(CAR_LIGHTING_SPRITE_DELTA_0), BIT(CAR_LIGHTING_SPRITE_DELTA_0),
            BIT(CAR_LIGHTING_SPRITE_DELTA_1), BIT(CAR_LIGHTING_SPRITE_DELTA_1), BIT(CAR_LIGHTING_SPRITE_DELTA_1),
        });
    }

    if (mCarInfo->mExtraDrivingAnim)
    {
        debug_assert(spriteInfo.mDeltaCount > CAR_DRIVE_SPRITE_DELTA);
        mDrivingDeltaAnim.mAnimDesc.mFrameRate = CAR_DELTA_DRIVING_ANIM_SPEED;
        mDrivingDeltaAnim.mAnimDesc.SetFrames(
        {
            0, BIT(CAR_DRIVE_SPRITE_DELTA),
            0, BIT(CAR_DRIVE_SPRITE_DELTA),
        });
    }

    // doors
    if (mCarInfo->mDoorsCount >= 1)
    {
        mDoorsAnims[0].mAnimDesc.SetFrames(
        {
            0,
            BIT(CAR_DOOR1_SPRITE_DELTA_0), BIT(CAR_DOOR1_SPRITE_DELTA_1),
            BIT(CAR_DOOR1_SPRITE_DELTA_2), BIT(CAR_DOOR1_SPRITE_DELTA_3)
        });
    }

    if (mCarInfo->mDoorsCount >= 2)
    {
        mDoorsAnims[1].mAnimDesc.SetFrames(
        {
            0,
            BIT(CAR_DOOR2_SPRITE_DELTA_0), BIT(CAR_DOOR2_SPRITE_DELTA_1),
            BIT(CAR_DOOR2_SPRITE_DELTA_2), BIT(CAR_DOOR2_SPRITE_DELTA_3)
        });
    }
}

void Vehicle::UpdateDeltaAnimations()
{
    float deltaTime = gTimeManager.mGameFrameDelta;
    if (mEmergLightsAnim.IsActive())
    {
        mEmergLightsAnim.UpdateFrame(deltaTime);
    }

    if (mCarInfo->mExtraDrivingAnim)
    {
        bool shouldEnable = fabs(GetCurrentSpeed()) > 0.5f; // todo: magic numbers
        if (mDrivingDeltaAnim.IsActive())
        {
            if (!shouldEnable)
            {
                mDrivingDeltaAnim.StopAnimation();
            }
            else
            {
                mDrivingDeltaAnim.UpdateFrame(deltaTime);
            }
        }
        else if (shouldEnable)
        {
            mDrivingDeltaAnim.PlayAnimation(eSpriteAnimLoop_FromStart);
        }
    }

    SpriteDeltaBits currDeltaBits = GetSpriteDeltas();
    if (mPrevDeltaBits != currDeltaBits)
    {
        mPrevDeltaBits = currDeltaBits;
        SetSprite(mSpriteIndex, currDeltaBits);
    }
}

void Vehicle::SetDoorFrame(int doorIndex, int frameIndex)
{
    debug_assert(doorIndex < MAX_CAR_DOORS);
    if (!mDoorsAnims[doorIndex].IsNull())
    {
        mDoorsAnims[doorIndex].mFrameCursor = frameIndex;
    }
}

void Vehicle::StartDoorSound(bool isOpening)
{
    StartGameObjectSound(eCarSfxChannelIndex_Doors, eSfxSampleType_Level, isOpening ? SfxLevel_CarDoorOpen : SfxLevel_CarDoorClose, SfxFlags_RandomPitch);
}

void Vehicle::SetSirenOn(bool isSirenOn)
{
    if ((isSirenOn == mIsSirenOn) || !IsEmergencyCar())
        return;

    mIsSirenOn = isSirenOn;
    mIsSirenHorn = false;
    // fire truck has no lights
    if (mEmergLightsAnim.IsNull())
        return;

    if (isSirenOn)
    {
        mEmergLightsAnim.PlayAnimation(eSpriteAnimLoop_FromStart);
    }
    else
    {
        mEmergLightsAnim.StopAnimation();
        mEmergLightsAnim.RewindToStart();
    }
}

void Vehicle::PressSirenKey()
{
    mIsSirenHorn = mIsSirenOn;
    SetSirenOn(true);
}

int Vehicle::GetDoorIndexForSeat(eCarSeat carSeat) const
{
    int doorIndex = 0;
    switch (carSeat)
    {
        case eCarSeat_Driver: doorIndex = 0; break;
        case eCarSeat_Passenger: doorIndex = 1; break;
        case eCarSeat_PassengerExtra: doorIndex = 2; break;
        default: debug_assert(false); break;
    }
    // some door entries have no door object and are not reachable, use driver door
    if ((doorIndex < mCarInfo->mDoorsCount) && (mCarInfo->mDoors[doorIndex].mObject == 0))
        return 0;

    return doorIndex;
}

bool Vehicle::GetDoorPosLocal(int doorIndex, glm::vec2& out) const
{
    if (doorIndex > -1 && doorIndex < mCarInfo->mDoorsCount)
    {
        out.x = Convert::PixelsToMeters(mCarInfo->mDoors[doorIndex].mRpy);
        out.y = -Convert::PixelsToMeters(mCarInfo->mDoors[doorIndex].mRpx);
        return true;
    }

    debug_assert(false);
    return false;
}

bool Vehicle::GetDoorPos(int doorIndex, glm::vec2& out) const
{
    if (GetDoorPosLocal(doorIndex, out))
    {
        out = mPhysicsBody->GetWorldPoint(out);
        return true;
    }

    debug_assert(false);
    return false;
}

glm::vec2 Vehicle::GetEnterPosition(eCarSeat carSeat) const
{
    glm::vec2 doorPosition;
    GetDoorPosLocal(GetDoorIndexForSeat(carSeat), doorPosition);
    return mPhysicsBody->GetWorldPoint(doorPosition);
}

bool Vehicle::GetSeatPosLocal(eCarSeat carSeat, glm::vec2& out) const
{
    if (mCarInfo->mDoorsCount == 0)
    {
        out = glm::vec2(0.0f);
        return true;
    }

    int doorIndex = GetDoorIndexForSeat(carSeat);

    glm::vec2 doorLocalPos;
    if (GetDoorPosLocal(doorIndex, doorLocalPos))
    {
        bool isBike = (mCarInfo->mClassID == eVehicleClass_Motorcycle);
        if (isBike)
        {
            out.x = -Convert::PixelsToMeters(BikeSeatDistance);
            out.y = 0.0f; // dead center
        }
        else
        {
            out.x = doorLocalPos.x;
            out.y = -mCarInfo->mDimensions.x * 0.25f * -glm::sign(doorLocalPos.y);
        }
        return true;
    }
    return false;
}

bool Vehicle::GetSeatPos(eCarSeat carSeat, glm::vec2& out) const
{
    if (GetSeatPosLocal(carSeat, out))
    {
        out = mPhysicsBody->GetWorldPoint(out);
        return true;
    }

    debug_assert(false);
    return false;
}

bool Vehicle::IsSeatPresent(eCarSeat carSeat) const
{
    int doorIndex = GetDoorIndexForSeat(carSeat);
    return (doorIndex < mCarInfo->mDoorsCount && doorIndex > -1);
}

void Vehicle::RegisterPassenger(Pedestrian* pedestrian, eCarSeat carSeat)
{
    if (pedestrian == nullptr || carSeat == eCarSeat_Any)
    {
        debug_assert(false);
        return;
    }

    if (pedestrian->IsAttachedToObject(this)) // already attached
    {
        debug_assert(false);
        return;
    }

    AttachObject(pedestrian);
    // new driver takes control before old driver is out of car
    mPassengers.insert(mPassengers.begin(), pedestrian);
    // car that ped enters is normal again
    SetStatic(false);
    mIsDamageProof = false;
    if (carSeat == eCarSeat_Driver)
    {
        mCurrentThrust = mCarInfo->mThrust; // new driver gets full engine force, also in damaged car
    }
}

void Vehicle::UnregisterPassenger(Pedestrian* pedestrian)
{
    if (pedestrian->IsAttachedToObject(this))
    {
        DetachObject(pedestrian);
    }

    cxx::erase_elements(mPassengers, pedestrian);
    if (pedestrian->IsHumanPlayerCharacter())
    {
        mIsDamageProof = false;
        mIsSirenHorn = false;
    }
}

Pedestrian* Vehicle::GetCarDriver() const
{
    if (mRemoteDriver)
        return mRemoteDriver;

    for (Pedestrian* currPassenger: mPassengers)
    {
        if (currPassenger->mCurrentSeat == eCarSeat_Driver)
            return currPassenger;
    }
    return nullptr;
}

Pedestrian* Vehicle::GetFirstPassenger(eCarSeat carSeat) const
{
    for (Pedestrian* currPassenger: mPassengers)
    {
        if (currPassenger->mCurrentSeat == carSeat)
            return currPassenger;
    }
    return nullptr;
}

bool Vehicle::IsDrivenByPlayer() const
{
    const Pedestrian* carDriver = GetCarDriver();
    return carDriver && carDriver->IsHumanPlayerCharacter();
}

void Vehicle::Explode()
{
    glm::vec3 explosionPos = mPhysicsBody->GetPosition();
    explosionPos.y = mDrawSprite.mHeight;

    mSpriteIndex = gGameMap.mStyleData.GetWreckedVehicleSpriteIndex(*mCarInfo);
    SetRemap(NO_REMAP);
    if (mTurret)
    {
        DestroyTurret();
        CreateTurret(cxx::angle_t());
    }
    // helicopter wreck is only red pieces
    DestroyRotorBlades();

    Explosion* explosion = gGameObjectsManager.CreateExplosion(mDestroyedBy, explosionPos);
    debug_assert(explosion);

    SetBurnEffectActive(true);

    // kill passengers inside
    DamageInfo damageInfo;
    damageInfo.SetExplosionDamage(mDestroyedBy);
    for (Pedestrian* currentPed: mPassengers)
    {
        if (IsModelCar())
        {
            currentPed->MarkForDeletion(); // hidden driver
            continue;
        }

        currentPed->DieFromDamage(damageInfo);
        if (!HasHardTop() && currentPed->IsDead() && currentPed->IsAttachedToObject(this))
        {
            if (mCarInfo->mConvertible)
            {
                currentPed->SetPosition2(glm::vec2(0.0f, 0.0f)); // under centre of wreck
            }
            DetachObject(currentPed); // body stays there when wreck moves
        }
    }
    mExplosionWaitTime = 0.0f;

    HumanPlayer* player = mDestroyedBy ? mDestroyedBy->GetHumanPlayer() : nullptr;
    if (player && !IsModelCar() && (mCarInfo->mModelID != eVehicle_Tank))
    {
        player->OnDestroyCar(this);
    }
}

bool Vehicle::HasHardTop() const
{
    return !mCarInfo->mConvertible && (mCarInfo->mClassID != eVehicleClass_Motorcycle);
}

bool Vehicle::IsModelCar() const
{
    return mCarInfo->mModelID == eVehicle_ModelCar;
}

bool Vehicle::IsEmergencyCar() const
{
    const eVehicleModel carModel = mCarInfo->mModelID;
    return (carModel == eVehicle_Police) || (carModel == eVehicle_Ambulance) || (carModel == eVehicle_FireTruck);
}

bool Vehicle::IsRailCar() const
{
    return (mCarInfo->mClassID == eVehicleClass_Train) || (mCarInfo->mClassID == eVehicleClass_Tram);
}

bool Vehicle::IsTrain() const
{
    return IsRailCar() && !IsWrecked();
}

bool Vehicle::IsLongVehicle() const
{
    const eVehicleClass carClass = mCarInfo->mClassID;
    return (carClass == eVehicleClass_Bus) || (carClass == eVehicleClass_FrontOfJuggernaut) || IsRailCar();
}

bool Vehicle::IsLongCarOnRoute() const
{
    if (!IsLongVehicle() || IsOutOfControl())
        return false;

    const AiCharacterController* controller = AiManager::GetAiController(GetCarDriver());
    return controller && controller->IsOnRoute();
}

void Vehicle::SetStatic(bool isStatic)
{
    if (mStatic == isStatic)
        return;

    mStatic = isStatic;
    if (isStatic)
    {
        mPhysicsBody->ChangeFlags(PhysicsBodyFlags_Static, PhysicsBodyFlags_None);
    }
    else
    {
        mPhysicsBody->ChangeFlags(PhysicsBodyFlags_None, PhysicsBodyFlags_Static);
        SetupMassData(); // body type change resets mass
    }
}

bool Vehicle::IsWrecked() const
{
    return mCarWrecked;
}

bool Vehicle::ReceiveDamage(const DamageInfo& damageInfo)
{
    if (IsWrecked())
        return false;

    if (damageInfo.mDamageCause == eDamageCause_Electricity)
    {
        if (IsRailCar())
            return false;

        SetCurrentDamage(std::min(mCurrentDamage + gGameParams.mGameRailwaysCarDamage, 100));
        return true;
    }

    if (damageInfo.mDamageCause == eDamageCause_Gravity)
    {
        // landing doubles current damage, but not on slope
        if (!HasCornerOnSlope())
        {
            AddCollisionDamage(mCurrentDamage);
        }
        if ((mCurrentDamage > 50) && !IsCriticalDamageState() && !HasInvinciblePassenger())
        {
            mDamageDeltaBits = CAR_DAMAGE_SPRITE_DELTA_MASK; // set all damages
            if (mCarInfo->mModelID == eVehicle_Tanker)
            {
                mDamageDeltaBits &= ~BIT(CAR_WINDSHIELD_CRACK_SPRITE_DELTA); // tanker has open door on this sprite
            }
        }
        StartPositionalSound(SfxLevel_CarLanding);
        return true;
    }

    Pedestrian* attacker = damageInfo.GetDamageCauser();
    if ((damageInfo.mDamageCause == eDamageCause_Explosion) ||
        (damageInfo.mDamageCause == eDamageCause_ExplosionChain))
    {
        if (IsCriticalDamageState() || HasInvinciblePassenger())
            return false; // ignore explosions

        if (mCarInfo->mModelID == eVehicle_Tank)
        {
            if (damageInfo.mDamageCause == eDamageCause_Explosion) // rocket hit
            {
                AddDamage(TankRocketDamage);
                if (IsCriticalDamageState())
                {
                    mDestroyedBy = attacker;
                }
                else
                {
                    AddPlayerScore(attacker, gGameParams.mScoreForRocketHitTank, damageInfo.mSourceObject);
                }
            }
            else if (mCurrentDamage < TankExplosionMaxDamage)
            {
                AddDamage(TankExplosionDamage);
            }
            return true;
        }

        if (damageInfo.mDamageCause == eDamageCause_ExplosionChain) // delayed explosion
        {
            mExplosionWaitTime = gGameParams.mCarExplosionChainDelayTime;
        }
        SetCurrentDamage(GetMaxDamage()); // force max damage
        mDestroyedBy = attacker;
        if (!IsModelCar())
        {
            AddPlayerCrime(attacker, eCrime_HitCar);
        }
        return true;
    }

    if (damageInfo.mDamageCause == eDamageCause_Water)
    {
        SetWrecked();
        // kill passengers inside
        for (Pedestrian* currentPed: mPassengers)
        {
            currentPed->DieFromDamage(damageInfo);
        }
        return true;
    }

    if ((damageInfo.mDamageCause == eDamageCause_Bullet) ||
        (damageInfo.mDamageCause == eDamageCause_Flame))
    {
        if (IsCriticalDamageState())
            return false;

        const bool isBullet = (damageInfo.mDamageCause == eDamageCause_Bullet);
        if (isBullet && (mCurrentDamage >= gGameParams.mCarBulletWreckDamage))
        {
            AddDamage(GetMaxDamage());
            mDestroyedBy = attacker;
            AddPlayerScore(attacker, gGameParams.mScoreForShootDamagedCar, this);
            AddPlayerCrime(attacker, eCrime_HitCar);
            return true;
        }

        const eVehicleClass carClass = mCarInfo->mClassID;
        const bool isDurable = (carClass == eVehicleClass_Bus) || (carClass == eVehicleClass_FrontOfJuggernaut) ||
            (carClass == eVehicleClass_BackOfJuggernaut) || (mCarInfo->mModelID == eVehicle_Jugular);
        AddDamage(isDurable ? damageInfo.mVehicleDamageDurable : damageInfo.mVehicleDamage);
        mShooter = attacker;
        if (IsCriticalDamageState())
        {
            mDestroyedBy = attacker;
        }
        AddPlayerScore(attacker, gGameParams.mScoreForShootCar, isBullet ? this : damageInfo.mSourceObject);
        HumanPlayer* player = attacker ? attacker->GetHumanPlayer() : nullptr;
        if (player && isBullet)
        {
            if ((mCarInfo->mModelID == eVehicle_Police) && (player->GetWantedLevel() == 0))
            {
                player->SetWantedLevel(1);
            }
            player->AddCrime(eCrime_HitCar);
        }

        Pedestrian* carDriver = GetCarDriver();
        if (carDriver && !carDriver->IsHumanPlayerCharacter())
        {
            // police and mission drivers stay in shot car
            const bool shouldLeaveShotCar = isBullet && IsTrafficFlag() && (GetSpeedPixels() < 1) &&
                gCarnageGame.mGameRand.random_chance(ShotDriverExitChance);
            const bool shouldLeaveBurningCar = (damageInfo.mDamageCause == eDamageCause_Flame) && damageInfo.mSourceObject && (mCarInfo->mModelID != eVehicle_Police) &&
                (GetSpeedPixels() <= DriverExitMaxSpeed);
            if (shouldLeaveShotCar && carDriver->mController)
            {
                carDriver->mController->OnCarShot(attacker);
            }
            if (shouldLeaveShotCar || shouldLeaveBurningCar)
            {
                carDriver->LeaveCar();
            }
        }
        return true;
    }

    return false;
}

void Vehicle::ReceiveCarHit(Vehicle* otherCar, const glm::vec2& hitPoint)
{
    mIsOutOfControl = true;

    const Pedestrian* driver = GetCarDriver();
    HumanPlayer* player = driver ? driver->GetHumanPlayer() : nullptr;
    if (player && (GetHitSpeedPixels() >= gGameParams.mCrashScoreMinSpeed) && !IsWrecked() && !IsModelCar())
    {
        player->OnCrashCar(otherCar);
    }

    // bike gets damage at hit, fast hit knocks it over
    if (IsStandingBike())
    {
        int hitSpeed = std::max(GetHitSpeedPixels(), otherCar->GetHitSpeedPixels());
        if (hitSpeed > 6)
        {
            if (hitSpeed > 12)
            {
                KnockOverBike();
            }
            AddCollisionDamage(1);
        }
    }

    if ((mCarInfo->mModelID != eVehicle_ModelCar) && ((std::max(GetSpeedPixels(), otherCar->GetSpeedPixels()) / 2) > 6))
    {
        SetDamageDeltaAtPoint(hitPoint);
    }

    int collisionDamage = ComputeCollisionDamage(otherCar);
    if (collisionDamage < 1)
        return;

    AddCollisionDamage(collisionDamage);
    if (IsCriticalDamageState())
    {
        mDestroyedBy = otherCar->GetCarDriver();
    }
}

void Vehicle::SetDamageDeltaAtPoint(const glm::vec2& worldPoint)
{
    if (HasInvinciblePassenger())
        return;

    glm::vec2 localPoint = mPhysicsBody->GetLocalPoint(worldPoint);

    // clockwise from top left corner
    glm::vec2 chassisCorners[4];
    GetChassisCornersLocal(chassisCorners);

    float maxx = chassisCorners[1].x;

    /*
                            Left
                     _______________________
                    |  |        |        |  |
                    |  |        |        |  |
            Rear    | --------- O --------- |    Front
                    |  |        |        |  |
                    |__|________|________|__|

                            Right
    */

    float fr_bias = (maxx / 3.0f); // front-rear offset from corners

    if (maxx - fabs(localPoint.x) < fr_bias)
    {
        if (localPoint.x > 0.0f)
        {
            // front left
            if (localPoint.y < 0.0f)
            {
                mDamageDeltaBits |= BIT(CAR_DAMAGE_SPRITE_DELTA_FL);
            }
            // front right
            else
            {
                mDamageDeltaBits |= BIT(CAR_DAMAGE_SPRITE_DELTA_FR);
            }
        }
        else
        {
            // rear left
            if (localPoint.y < 0.0f)
            {
                mDamageDeltaBits |= BIT(CAR_DAMAGE_SPRITE_DELTA_BL);
            }
            // rear right
            else
            {
                mDamageDeltaBits |= BIT(CAR_DAMAGE_SPRITE_DELTA_BR);
            }
        }
    }
    else
    {
        // middle left
        if (localPoint.y < 0.0f)
        {
            mDamageDeltaBits |= BIT(CAR_DAMAGE_SPRITE_DELTA_ML);
        }
        // middle right
        else
        {
            mDamageDeltaBits |= BIT(CAR_DAMAGE_SPRITE_DELTA_MR);
        }
    }
}

bool Vehicle::ShouldCollide(GameObject* otherObject) const
{
    if (const Vehicle* otherCar = ToVehicle(otherObject))
    {
        if (IsModelCar() != otherCar->IsModelCar())
            return IsRailCar() || otherCar->IsRailCar();

        return !DrivesThrough(otherCar) && !otherCar->DrivesThrough(this);
    }

    return otherObject->IsObstacleClass();
}

void Vehicle::HandleCollision(const Collision& collision)
{
    GameObject* otherObject = collision.mContactInfo.mThatObject;
    if (collision.GetImpactSpeed() > 0)
    {
        // game tick plays hit sound
        if (otherObject->IsObstacleClass() && (GetHitSpeedPixels() > 1))
        {
            mHitSound = SfxLevel_CarCrash4;
        }
    }

    Vehicle* otherCar = ToVehicle(otherObject);
    if (otherCar && collision.mContactInfo.HasContactPoints())
    {
        HandleCarCollision(otherCar, collision.mContactInfo.mContactPoints[0]);
    }
}

void Vehicle::HandleCarCollision(Vehicle* otherCar, const ContactPoint& hitPoint)
{
    // train stops car like wall
    if (IsTrain() || otherCar->IsTrain())
    {
        mCarCollision = true;
        mIsOutOfControl = true;
        return;
    }

    // only car that drives into other car hits it
    if (glm::dot(mPhysicsBody->GetLinearVelocityFromWorldPoint(hitPoint.mPosition), hitPoint.mNormal) >= 0.0f)
        return;

    // car that only touches other car does not hit it
    if (!mHitCar && (GetHitSpeedPixels() > 0))
    {
        HitCar(otherCar, hitPoint.mPosition);
        ReceiveCarHit(otherCar, hitPoint.mPosition);
        // heavy car loses no speed at first
        if (mCarInfo->mMass < CarHitStopMaxMass)
        {
            mPhysicsBody->SetLinearVelocity(mPhysicsBody->GetLinearVelocity() * gGameParams.mCarWallStopSpeed);
        }
        mHitCar = otherCar;
        mHitCarPosition = otherCar->mTransform.GetPosition2();
        mCarHitNormal = hitPoint.mNormal;
        mCarHitTicks = 0.0f;
    }
    if (!IsAtRest())
    {
        mCarCollision = true;
        mIsOutOfControl = true;
    }

    // car goes back to position before simulation step
    const glm::vec2 position = mTransform.GetPosition2() + hitPoint.mNormal * std::max(-hitPoint.mSeparation, 0.0f);
    mPhysicsBody->SetTransform(glm::vec3(position.x, mPhysicsBody->mPositionY, position.y), mTransform.mOrientation);
    mPhysicsBody->SetAngularVelocity(cxx::angle_t());
}

void Vehicle::WaitForHitCar()
{
    if (!mHitCar)
        return;

    const float stepTime = gPhysics.GetSimulationStepTime();
    const float stepTicks = stepTime * GTA_TICKS_PER_SECOND;
    mCarHitTicks += stepTicks;

    // car moves again when other car is one move away
    glm::vec2 velocity = mPhysicsBody->GetLinearVelocity();
    const float hitMove = -glm::dot(velocity, mCarHitNormal) / GTA_TICKS_PER_SECOND;
    const float otherMove = glm::distance(mHitCar->mTransform.GetPosition2(), mHitCarPosition);
    const bool isHitTick = mCarHitTicks < 1.0f;
    if (IsAtRest() || (hitMove <= 0.0f) || (!isHitTick && (otherMove >= hitMove)))
    {
        mHitCar = nullptr;
        return;
    }
    mCarCollision = true;

    // next simulation step moves car to same position
    if (!isHitTick)
    {
        velocity *= std::pow(gGameParams.mCarWallStopSpeed, stepTicks);
    }
    const glm::vec2 moveBack = velocity * stepTime;
    mPhysicsBody->SetTransform(mPhysicsBody->GetPosition() - glm::vec3(moveBack.x, 0.0f, moveBack.y));
    mPhysicsBody->SetLinearVelocity(velocity);
    mPhysicsBody->SetAngularVelocity(cxx::angle_t());
}

void Vehicle::HitCar(Vehicle* otherCar, const glm::vec2& hitPoint)
{
    // cars explode when they hit each other in air
    if (IsInAir() || otherCar->IsInAir())
    {
        AddCollisionDamage(GetMaxDamage());
        otherCar->AddCollisionDamage(GetMaxDamage());
    }
    else
    {
        Vehicle* fastCar = this;
        Vehicle* slowCar = otherCar;
        if (otherCar->GetHitSpeedPixels() > GetHitSpeedPixels())
        {
            std::swap(fastCar, slowCar);
        }
        fastCar->StartPositionalSound(fastCar->GetCrashSound());
        slowCar->StartAlarm();

        if ((GetHitSpeedPixels() > CarHitShoutMinSpeed) && gCarnageGame.mGameRand.random_chance(CarHitShoutChance))
        {
            gTrafficManager.TryShout(eShoutType_Angry, mTransform.mPosition);
        }
        otherCar->ReceiveCarHit(this, hitPoint);
    }

    // push other car away from this car and along its move
    const glm::vec2 move = mPhysicsBody->GetLinearVelocity() / Convert::PixelsPerTickToMetersPerSecond(1.0f);
    const glm::vec2 offset = Convert::MetersToPixels(otherCar->mTransform.GetPosition2() - mTransform.GetPosition2());
    const glm::vec2 push = ((move + offset) * std::min(mCarInfo->mMass, CarPushMaxMass) + mDriveForce) * CarPushScale;
    otherCar->mPhysicsBody->ApplyLinearImpulse(push * CarImpulseScale, (hitPoint + otherCar->mTransform.GetPosition2()) * 0.5f);
}

void Vehicle::HandleCollisionWithMap(const MapCollision& collision)
{
    // car can drive along wall that it only touches
    if (collision.HasContactPoints() && !IsDrivingInto(collision.mContactPoints[0].mNormal))
        return;

    if (!mMapContact && collision.HasContactPoints())
    {
        if (mPrevMapContact || collision.mIsFence)
        {
            StopAtWall(collision.mContactPoints[0], collision.mIsFence);
        }
        else
        {
            BounceFromWall(collision.mContactPoints[0]);
        }
    }

    if (!mMapContact && !mPrevMapContact && !IsWrecked() && (glm::length(mStepStartVelocity) > gGameParams.mCarMinImpactSpeed) && collision.HasContactPoints())
    {
        SetDamageDeltaAtPoint(collision.mContactPoints[0].mPosition);
        StartPositionalSound(SfxLevel_CarCrash4);
    }
    mMapContact = true;

    // car that only touches wall stays in control
    if (GetHitSpeedPixels() > 0)
    {
        mIsOutOfControl = true;
    }

    // car cannot turn while it touches wall
    mPhysicsBody->SetOrientation(mStepStartOrientation);
    mPhysicsBody->SetAngularVelocity(cxx::angle_t());
}

void Vehicle::HandleFallingStarts()
{
    // faster car stays in air longer, slow car falls at once
    const int hoverTicks = std::max(GetSpeedPixels() / 4 - 2, 0);
    mPhysicsBody->mFallHoverTime = hoverTicks / GTA_TICKS_PER_SECOND;

    // car jumps up from ramp
    if (HasCornerOnSlope())
    {
        mPhysicsBody->mPositionY += Convert::PixelsToMeters(16);
    }
    mFallPrevHeight = mPhysicsBody->mPositionY;
    mFallDamagePixels = 0.0f;
    mLedgeHoldTime = 0.0f;
}

void Vehicle::HandleFallsOnWater(float fallDistance)
{
    mPhysicsBody->ClearForces();

    // boats aren't receive damage from water
    if (mCarInfo->mClassID == eVehicleClass_Boat)
        return;

    SetBurnEffectActive(false);
    SetWrecked();

    DamageInfo damageInfo;
    damageInfo.SetWaterDamage();
    const std::vector<Pedestrian*> passengers = mPassengers;
    for (Pedestrian* currentPed: passengers)
    {
        // player swims, car sinks
        if (currentPed->IsInvincible())
        {
            currentPed->PutOnFoot();
            continue;
        }

        if (!currentPed->IsDead())
        {
            currentPed->DieFromDamage(damageInfo);
        }
        currentPed->HideInWater();
    }
    MarkForDeletion();
}

void Vehicle::HandleFallsOnGround(float fallDistance)
{
    DamageInfo damageInfo;
    damageInfo.SetFallDamage(fallDistance);
    ReceiveDamage(damageInfo);
    CreateLandingSparks();
}

void Vehicle::CreateLandingSparks()
{
    glm::vec2 corners[4];
    GetChassisCorners(corners);
    for (const glm::vec2& corner: corners)
    {
        const glm::vec3 position (corner.x, mTransform.mPosition.y, corner.y);
        const cxx::angle_t heading = cxx::angle_t::from_degrees(gCarnageGame.mGameRand.generate_float(0.0f, 360.0f));
        Decoration* spark = gGameObjectsManager.CreateDecoration(position, heading, &gGameMap.mStyleData.mObjects[GameObjectType_Spark]);
        spark->SetDrawOrder(eSpriteDrawOrder_CarRoof);
        spark->SetLifeDuration(1);
    }
}

bool Vehicle::IsBurn() const
{
    return mFireEffect != nullptr;
}

void Vehicle::SetBurnEffectActive(bool activate)
{
    if (activate == IsBurn())
        return;

    if (activate)
    {
        debug_assert(mFireEffect == nullptr);
        GameObjectInfo& objectInfo = gGameMap.mStyleData.mObjects[GameObjectType_Fire1];
        mFireEffect = gGameObjectsManager.CreateDecoration(mTransform.mPosition, mTransform.mOrientation, &objectInfo);
        debug_assert(mFireEffect);
        if (mFireEffect)
        {
            mFireEffect->SetLifeDuration(0);
            mFireEffect->SetDrawOrder(eSpriteDrawOrder_CarRoof);
            AttachObject(mFireEffect);
        }
        mBurnStartTime = gTimeManager.mGameTime;
        gFireTrucks.CallFireTruck(mFireEffect);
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

static Decoration* CreateCarPart(int objectType, const Transform& transform, eSpriteDrawOrder drawOrder)
{
    GameObjectInfo objectInfo = gGameMap.mStyleData.mObjects[objectType];
    objectInfo.mClassID = eGameObjectClass_Decoration;

    Decoration* carPart = gGameObjectsManager.CreateDecoration(transform.mPosition, transform.mOrientation, &objectInfo);
    debug_assert(carPart);
    carPart->SetDrawOrder(drawOrder);
    return carPart;
}

static float GetCarPartLength(int objectType)
{
    const GameObjectInfo& objectInfo = gGameMap.mStyleData.mObjects[objectType];
    int spriteIndex = objectInfo.mAnimationData.mFrames[0].mSprite;
    return Convert::PixelsToMeters(gGameMap.mStyleData.mSprites[spriteIndex].mHeight);
}

void Vehicle::CreateTurret(cxx::angle_t turretAngle)
{
    const int FireHoseMountOffset = 30; // pixels behind the car center
    const int FireHosePivotOffset = 6; // pixels from the hose pivot to the hose sprite center
    const int TankShellOffset = 60; // pixels from the turret center to the new shell

    debug_assert(mTurret == nullptr);

    int turretObjectType = GameObjectType_Null;
    int barrelObjectType = GameObjectType_Null;
    mTurretMountPosition = glm::vec3();
    mTurretPivotOffset = 0.0f;

    if (mCarInfo->mClassID == eVehicleClass_Tank)
    {
        turretObjectType = IsWrecked() ? GameObjectType_TankGunWrecked : GameObjectType_TankGun;
        barrelObjectType = IsWrecked() ? GameObjectType_TankGunBarrelWrecked : GameObjectType_TankGunBarrel;
    }
    else if ((mCarInfo->mModelID == eVehicle_FireTruck) && !IsWrecked())
    {
        turretObjectType = GameObjectType_FireHose;
        mTurretMountPosition.x = -Convert::PixelsToMeters(FireHoseMountOffset);
        mTurretPivotOffset = Convert::PixelsToMeters(FireHosePivotOffset);
    }

    if (turretObjectType == GameObjectType_Null)
        return;

    mTurret = CreateCarPart(turretObjectType, mTransform, eSpriteDrawOrder_CarRoof);
    AttachObject(mTurret);
    mTurretMuzzleOffset = GetCarPartLength(turretObjectType) * 0.5f;

    if (barrelObjectType != GameObjectType_Null)
    {
        mTurretBarrel = CreateCarPart(barrelObjectType, mTransform, eSpriteDrawOrder_ConvetibleCarPassenger);
        mTurret->AttachObject(mTurretBarrel);

        float barrelOffset = GetCarPartLength(barrelObjectType) * 0.5f;
        mTurretBarrel->SetTransform(glm::vec3(barrelOffset, 0.0f, 0.0f), cxx::angle_t(), eTransformSpace_Local);
        mTurretMuzzleOffset = Convert::PixelsToMeters(TankShellOffset);
    }

    SetTurretAngle(turretAngle);
}

void Vehicle::DestroyTurret()
{
    if (mTurret == nullptr)
        return;

    SetWaterJetActive(false);

    if (mTurretBarrel)
    {
        mTurret->DetachObject(mTurretBarrel);
        mTurretBarrel->MarkForDeletion();
        mTurretBarrel = nullptr;
    }

    DetachObject(mTurret);
    mTurret->MarkForDeletion();
    mTurret = nullptr;
}

void Vehicle::SetTurretAngle(cxx::angle_t turretAngle)
{
    debug_assert(mTurret);

    mTurretAngle = turretAngle;

    float sinAngle, cosAngle;
    turretAngle.get_sin_cos(sinAngle, cosAngle);

    glm::vec3 turretPosition = mTurretMountPosition;
    turretPosition.x += cosAngle * mTurretPivotOffset;
    turretPosition.z += sinAngle * mTurretPivotOffset;
    mTurret->SetTransform(turretPosition, turretAngle, eTransformSpace_Local);
}

void Vehicle::UpdateTurret()
{
    Pedestrian* carDriver = GetControllingDriver();
    if ((mTurret == nullptr) || (carDriver == nullptr))
    {
        SetWaterJetActive(false);
        return;
    }

    const bool isTank = (mCarInfo->mClassID == eVehicleClass_Tank);
    const PedestrianCtlState& ctlState = carDriver->GetCtlState();
    const float turretDirection = ctlState.mHorn ? ctlState.mSteerDirection : ctlState.mTurretDirection;
    if ((turretDirection != 0.0f) && !IsInAir())
    {
        float rotationSpeed = isTank ? gGameParams.mTankTurretRotationSpeed : gGameParams.mFireHoseRotationSpeed;
        float rotationDegrees = turretDirection * rotationSpeed * gTimeManager.mGameFrameDelta;
        SetTurretAngle(mTurretAngle + cxx::angle_t::from_degrees(rotationDegrees));
    }

    if (isTank)
    {
        if (ctlState.mShoot)
        {
            FireTankGun(carDriver);
        }
    }
    else
    {
        UpdateWaterJet(ctlState.mShoot);
    }
}

bool Vehicle::AimTurret(const glm::vec2& point, float maxRotationDegrees)
{
    if (mTurret == nullptr)
        return false;

    const glm::vec2 pivot = mTransform.GetPoint2(glm::vec2(mTurretMountPosition.x, mTurretMountPosition.z), eTransformSpace_World);
    const glm::vec2 direction = point - pivot;
    const cxx::angle_t targetAngle = cxx::angle_t::from_radians(std::atan2(direction.y, direction.x)) - mTransform.mOrientation;
    const float rotation = (targetAngle - mTurretAngle).to_degrees_normalize_180();
    if (std::fabs(rotation) <= maxRotationDegrees)
    {
        SetTurretAngle(targetAngle);
        return true;
    }

    SetTurretAngle(mTurretAngle + cxx::angle_t::from_degrees((rotation > 0.0f) ? maxRotationDegrees : -maxRotationDegrees));
    return false;
}

glm::vec2 Vehicle::GetTurretMuzzlePosition() const
{
    debug_assert(mTurret);

    return mTurret->mTransform.GetPoint2(glm::vec2(mTurretMuzzleOffset, 0.0f), eTransformSpace_World);
}

void Vehicle::SetWaterJetActive(bool isActive)
{
    if (isActive == !mWaterJetParts.empty())
        return;

    if (isActive)
    {
        debug_assert(mTurret);

        int segmentsCount = 4;
        if (mWaterJetLength > 0.0f)
        {
            segmentsCount = (int) std::ceil(mWaterJetLength / GetCarPartLength(GameObjectType_WaterJet));
        }
        for (int isegment = 0; isegment < segmentsCount; ++isegment)
        {
            Decoration* jetSegment = CreateCarPart(GameObjectType_WaterJet, mTurret->mTransform, eSpriteDrawOrder_Projectiles);
            mTurret->AttachObject(jetSegment);
            mWaterJetParts.push_back(jetSegment);
        }

        Decoration* jetEnd = CreateCarPart(GameObjectType_WaterJetEnd, mTurret->mTransform, eSpriteDrawOrder_Projectiles);
        mTurret->AttachObject(jetEnd);
        mWaterJetParts.push_back(jetEnd);
    }
    else
    {
        for (Decoration* currPart: mWaterJetParts)
        {
            mTurret->DetachObject(currPart);
            currPart->MarkForDeletion();
        }
        mWaterJetParts.clear();
        mWaterJetLength = 0.0f;
    }
}

void Vehicle::SetWaterJetLength(float jetLength)
{
    debug_assert(!mWaterJetParts.empty());

    float segmentLength = GetCarPartLength(GameObjectType_WaterJet);
    float segmentsLength = jetLength - GetCarPartLength(GameObjectType_WaterJetEnd) * 0.5f;

    Decoration* jetEnd = mWaterJetParts.back();
    jetEnd->SetTransform(glm::vec3(mTurretMuzzleOffset + jetLength, 0.0f, 0.0f), cxx::angle_t(), eTransformSpace_Local);

    for (size_t isegment = 0; (isegment + 1) < mWaterJetParts.size(); ++isegment)
    {
        Decoration* jetSegment = mWaterJetParts[isegment];

        float segmentStart = segmentLength * isegment;
        if (segmentStart < segmentsLength)
        {
            jetSegment->mObjectFlags = (jetSegment->mObjectFlags & ~GameObjectFlags_Invisible);
        }
        else
        {
            jetSegment->mObjectFlags = (jetSegment->mObjectFlags | GameObjectFlags_Invisible);
        }

        // the last visible segment moves back to end at the splash
        segmentStart = glm::max(glm::min(segmentStart, segmentsLength - segmentLength), 0.0f);
        jetSegment->SetTransform(glm::vec3(mTurretMuzzleOffset + segmentStart + segmentLength * 0.5f, 0.0f, 0.0f), cxx::angle_t(), eTransformSpace_Local);
    }
}

void Vehicle::UpdateWaterJet(bool isActive)
{
    SetWaterJetActive(isActive);
    if (!isActive)
        return;

    int jetSegmentsCount = (int) mWaterJetParts.size() - 1;
    float jetMaxLength = GetCarPartLength(GameObjectType_WaterJet) * jetSegmentsCount + GetCarPartLength(GameObjectType_WaterJetEnd) * 0.5f;
    if (mWaterJetLength > 0.0f)
    {
        jetMaxLength = mWaterJetLength;
    }

    glm::vec2 jetStart = GetTurretMuzzlePosition();
    glm::vec2 jetEnd = jetStart + mTurret->mTransform.GetDirectionVector() * jetMaxLength;

    glm::vec2 wallPoint;
    if (gGameMap.TraceSegment2D(Convert::MetersToMapUnits(jetStart), Convert::MetersToMapUnits(jetEnd), Convert::MetersToMapUnits(mTransform.mPosition.y), wallPoint))
    {
        jetEnd = Convert::MapUnitsToMeters(wallPoint);
    }

    PhysicsQueryResult queryResults;
    gPhysics.QueryObjectsLinecast(jetStart, jetEnd, mTransform.mPosition.y, queryResults, CollisionGroup_Car | CollisionGroup_Pedestrian);

    Vehicle* hitCar = nullptr;
    for (int icurr = 0; icurr < queryResults.mElementsCount; ++icurr)
    {
        const PhysicsQueryElement& currElement = queryResults.mElements[icurr];
        Vehicle* car = ToVehicle(currElement.mPhysicsObject->mGameObject);
        if ((car == nullptr) || (car == this))
            continue;

        if (glm::distance(jetStart, currElement.mIntersectionPoint) < glm::distance(jetStart, jetEnd))
        {
            jetEnd = currElement.mIntersectionPoint;
            hitCar = car;
        }
    }

    if (hitCar)
    {
        hitCar->SetBurnEffectActive(false);
    }

    float jetLength = glm::distance(jetStart, jetEnd);
    SetWaterJetLength(jetLength);

    for (int icurr = 0; icurr < queryResults.mElementsCount; ++icurr)
    {
        const PhysicsQueryElement& currElement = queryResults.mElements[icurr];
        Pedestrian* pedestrian = ToPedestrian(currElement.mPhysicsObject->mGameObject);
        if ((pedestrian == nullptr) || (glm::distance(jetStart, currElement.mIntersectionPoint) > jetLength))
            continue;

        if (pedestrian->IsCarPassenger() || pedestrian->IsDead() || pedestrian->IsStunned() || !pedestrian->IsOnTheGround())
            continue;

        DamageInfo damageInfo;
        damageInfo.SetWaterJetDamage(mTurret);
        pedestrian->ReceiveDamage(damageInfo);
    }
}

void Vehicle::FireTankGun(Pedestrian* carDriver)
{
    const bool isReloading = gTimeManager.mGameTime < (mTankGunLastFireTime + gGameParams.mTankGunReloadTime);
    if (isReloading || IsCriticalDamageState())
        return;

    mTankGunLastFireTime = gTimeManager.mGameTime;

    WeaponInfo& weaponInfo = gGameMap.mStyleData.mWeaponTypes[eWeapon_RocketLauncher];
    glm::vec2 muzzlePosition = GetTurretMuzzlePosition();
    glm::vec3 projectilePosition(muzzlePosition.x, mTransform.mPosition.y, muzzlePosition.y);
    Projectile* projectile = gGameObjectsManager.CreateProjectile(projectilePosition, mTurret->mTransform.mOrientation, &weaponInfo, carDriver);
    debug_assert(projectile);
    projectile->mSpeed = std::max(GetCurrentSpeed() + gGameParams.mTankShellExtraSpeed, gGameParams.mTankShellMinSpeed);

    if (weaponInfo.mShotSound != -1)
    {
        StartGameObjectSound(eCarSfxChannelIndex_Weapon, eSfxSampleType_Level, weaponInfo.mShotSound, SfxFlags_RandomPitch);
    }
}

bool Vehicle::IsHornOn() const
{
    Pedestrian* carDriver = GetControllingDriver();
    const bool isPlayer = carDriver && carDriver->IsHumanPlayerCharacter();
    if (!isPlayer && (mCarInfo->mHorn == SirenHornValue))
        return mIsSirenHorn;

    if ((carDriver == nullptr) || !carDriver->GetCtlState().mHorn)
        return false;

    if ((mCarInfo->mClassID == eVehicleClass_Tank) || (mCarInfo->mModelID == eVehicle_Helicopter))
        return false;

    if (isPlayer && IsEmergencyCar())
    {
        const bool isTurretControl = (mTurret != nullptr) && (carDriver->GetCtlState().mSteerDirection != 0.0f);
        return mIsSirenHorn && !isTurretControl;
    }
    return mCarInfo->mHorn != SirenHornValue;
}

void Vehicle::CreateRotorBlades()
{
    const int RotorBladesForwardOffset = 17; // pixels in front of the body center
    const int RotorBladesHeightOffset = 1; // pixels above the body

    debug_assert(mRotorBlades == nullptr);
    if (mCarInfo->mModelID != eVehicle_Helicopter)
        return;

    mRotorBlades = CreateCarPart(GameObjectType_HelicopterBlade, mTransform, eSpriteDrawOrder_CarRoof);
    AttachObject(mRotorBlades);
    glm::vec3 rotorBladesPosition(Convert::PixelsToMeters(RotorBladesForwardOffset), Convert::PixelsToMeters(RotorBladesHeightOffset), 0.0f);
    mRotorBlades->SetTransform(rotorBladesPosition, cxx::angle_t(), eTransformSpace_Local);
}

void Vehicle::DestroyRotorBlades()
{
    if (mRotorBlades == nullptr)
        return;

    DetachObject(mRotorBlades);
    mRotorBlades->MarkForDeletion();
    mRotorBlades = nullptr;
}

void Vehicle::UpdateFlight()
{
    float timeDelta = gPhysics.GetSimulationStepTime();
    bool isRotorFaster = false;
    Pedestrian* carDriver = GetControllingDriver();
    if ((carDriver == nullptr) || IsWrecked() || IsInWater())
    {
        // helicopter falls when it has no driver or it is wrecked
        mIsFlying = false;
        if (IsWrecked() && !mPhysicsBody->CheckFlags(PhysicsBodyFlags_Disabled) && !IsInAir() && !IsInWater())
        {
            // wreck can stay in air for one frame before it starts to fall
            float groundHeight = gPhysics.GetGroundHeightUnder(mPhysicsBody->GetPosition2(), mPhysicsBody->mPositionY);
            if (mPhysicsBody->mPositionY <= groundHeight)
            {
                BreakIntoDebris();
            }
        }
    }
    else
    {
        const PedestrianCtlState& ctlState = carDriver->GetCtlState();
        const float climbDirection = ctlState.mClimbDirection;
        if (mIsFlying || (climbDirection > 0.0f) || IsInAir())
        {
            mPhysicsBody->mFalling = false; // helicopter that slides off roof starts to fly
            glm::vec2 position = mPhysicsBody->GetPosition2();
            float groundHeight = gPhysics.GetGroundHeightUnder(position, mPhysicsBody->mPositionY);
            float height = mPhysicsBody->mPositionY + climbDirection * gGameParams.mHelicopterClimbSpeed * timeDelta;
            height = glm::clamp(height, groundHeight, gGameParams.mHelicopterMaxHeight);
            mIsFlying = (height > groundHeight);
            isRotorFaster = mIsFlying && ((climbDirection > 0.0f) || ((climbDirection == 0.0f) && (ctlState.mAcceleration > 0.0f)));
            mPhysicsBody->mPositionY = height;
        }
    }

    UpdateRotorSpeed(isRotorFaster, GTA_TICKS_PER_SECOND * timeDelta);
}

void Vehicle::UpdateRotorSpeed(bool isFaster, float ticks)
{
    const float sampleRateChange = RotorSampleRateStep * ticks;
    mRotorSampleRate += isFaster ? sampleRateChange : -sampleRateChange;
    mRotorSampleRate = glm::clamp(mRotorSampleRate, 1.0f * RotorMinSampleRate, 1.0f * RotorMaxSampleRate);
}

void Vehicle::BreakIntoDebris()
{
    mPhysicsBody->ChangeFlags(PhysicsBodyFlags_Disabled, PhysicsBodyFlags_None);
    mGroundClearancePixels = 0;
    mDrawSprite.mDrawOrder = eSpriteDrawOrder_GroundDecals;
    if (mFireEffect)
    {
        mFireEffect->SetDrawOrder(eSpriteDrawOrder_Corpse);
    }
}

void Vehicle::UpdateBurnEffect()
{
    if (!IsBurn() || gFireTrucks.IsFireTruckCalled(mFireEffect))
        return;

    if (gTimeManager.mGameTime > (mBurnStartTime + gGameParams.mCarBurnDuration))
    {
        SetBurnEffectActive(false);
        return;
    }
}

void Vehicle::SetWrecked()
{
    mWheelieTime = 0.0f;
    mCarWrecked = true;
}

bool Vehicle::HasPassengers() const
{
    return !mPassengers.empty();
}

void Vehicle::Repair()
{
    if (IsWrecked())
        return;

    mCurrentDamage = 0;
    mCurrentThrust = mCarInfo->mThrust;
    mDamageDeltaBits = 0;
    mExplosionWaitTime = 0.0f;
}

Pedestrian* Vehicle::GetControllingDriver() const
{
    Pedestrian* carDriver = IsWrecked() ? nullptr : GetCarDriver();
    if (carDriver && carDriver->mRemoteCar && (carDriver->mRemoteCar != this))
        return nullptr;

    return carDriver;
}

bool Vehicle::IsWheelieWarning() const
{
    return (mWheelieTime > 0.0f) && (mSpriteIndex == mCarInfo->mSpriteIndex + WheelieWarningSpriteOffset);
}

glm::vec2 Vehicle::GetRiderDrawOffset() const
{
    if (!IsWheelieWarning())
        return glm::vec2(0.0f);

    // Offset from the seat in pixels along the forward and right axes of the bike.
    const glm::vec2 offset = Convert::PixelsToMeters(glm::ivec2(-14, -2));
    return glm::rotate(offset, mTransformSmooth.mOrientation.to_radians());
}

void Vehicle::UpdateWheelie()
{
    Pedestrian* driver = GetControllingDriver();
    const bool isRiding = driver && driver->IsCarDriver() && driver->IsHumanPlayerCharacter();
    const PedestrianCtlState* controls = isRiding ? &driver->GetCtlState() : nullptr;
    const float acceleration = controls ? controls->mAcceleration : 0.0f;
    const float lean = controls ? controls->mWheelie : 0.0f;
    const float wheelieInput = (acceleration + lean) / 2.0f;
    const bool lift = controls && (wheelieInput > WheelieMinInput);
    if (!lift && (mWheelieTime == 0.0f))
        return;

    if (mWheelieTime == 0.0f)
    {
        mWheelieEndSpriteOffset = mSpriteIndex - mCarInfo->mSpriteIndex;
    }

    const float step = gPhysics.GetSimulationStepTime();
    const float warningStart = WheelieLiftTime + WheelieBalanceTime;
    if (!controls || controls->mHandBrake || IsInAir() || (GetCurrentSpeed() < WheelieMinSpeed))
    {
        mWheelieTime = 0.0f;
    }
    else if (lift)
    {
        mWheelieTime += step * wheelieInput;
        if (!gGameCheatsWindow.mEnableBikeFall)
        {
            mWheelieTime = std::min(mWheelieTime, warningStart);
        }
        else if (mWheelieTime >= warningStart + WheelieWarningTime)
        {
            KnockOverBike();
            return;
        }
    }
    else
    {
        // A short release restores balance. A longer release lowers the wheel faster.
        // The rate is amplified by the analog lean position if analog input is used.
        const float baseRate = (mWheelieTime > WheelieLiftTime) ? WheelieRecoveryRate : 1.0f;
        const float rate = baseRate * std::max(1.0f, 1.0f - lean);
        mWheelieTime = std::max(0.0f, mWheelieTime - step * rate);
    }

    int spriteOffset;
    if (lift && (mWheelieTime >= warningStart) && gGameCheatsWindow.mEnableBikeFall)
    {
        spriteOffset = WheelieWarningSpriteOffset;
    }
    else if (mWheelieTime >= WheelieLiftTime)
    {
        spriteOffset = WheelieBalanceSpriteOffset;
    }
    else if (mWheelieTime > 0.0f)
    {
        spriteOffset = WheelieLiftSpriteOffset;
    }
    else
    {
        spriteOffset = mWheelieEndSpriteOffset;
    }

    if (mSpriteIndex != mCarInfo->mSpriteIndex + spriteOffset)
    {
        SetBikeSprite(spriteOffset);
    }
}

void Vehicle::KnockOverBike()
{
    if (!gGameCheatsWindow.mEnableBikeFall)
        return;

    mWheelieTime = 0.0f;
    mBikeFallen = true;
    SetBikeSprite(BikeFallenSpriteOffset);

    if (Pedestrian* carDriver = GetCarDriver())
    {
        carDriver->FallOffBike();
    }
}

void Vehicle::ParkBike()
{
    if (IsStandingBike())
    {
        mWheelieTime = 0.0f;
        SetBikeSprite(BikeParkedSpriteOffset);
    }
}

void Vehicle::PickUpBike()
{
    if (IsWrecked())
        return;

    mBikeFallen = false;
    mWheelieTime = 0.0f;
    SetBikeSprite(0);
}

void Vehicle::SetBikeSprite(int spriteOffset)
{
    mSpriteIndex = mCarInfo->mSpriteIndex + spriteOffset;
    SetSprite(mSpriteIndex, GetSpriteDeltas());
}

bool Vehicle::IsDrivenByAi() const
{
    Pedestrian* carDriver = GetControllingDriver();
    // ai driver that waits in car uses hand brake
    return carDriver && !carDriver->IsHumanPlayerCharacter() && !mIsOutOfControl && !carDriver->GetCtlState().mHandBrake;
}

bool Vehicle::IsOutOfControl() const
{
    return mIsOutOfControl;
}

bool Vehicle::IsAtRest() const
{
    const glm::vec2 velocity = mPhysicsBody->GetLinearVelocity();
    return (std::fabs(velocity.x) < gGameParams.mCarRestSpeed) && (std::fabs(velocity.y) < gGameParams.mCarRestSpeed);
}

bool Vehicle::DrivesThrough(const Vehicle* otherCar) const
{
    // car that is already under tank stays there when tank stops
    return (mCarInfo->mModelID == eVehicle_Tank) && (otherCar->mCarInfo->mModelID != eVehicle_Tank) && !otherCar->IsTrain() && (!IsAtRest() || otherCar->mIsHeld);
}

bool Vehicle::IsStandingBike() const
{
    return (mCarInfo->mClassID == eVehicleClass_Motorcycle) && !mBikeFallen && !IsWrecked();
}

int Vehicle::GetCurrentDamage() const
{
    return mCurrentDamage;
}

int Vehicle::GetMaxDamage() const
{
    // original game does not use damagable value from style data
    return 100;
}

void Vehicle::AddDamage(int damage)
{
    if (IsCriticalDamageState())
        return;

    SetCurrentDamage(std::min(mCurrentDamage + damage, GetMaxDamage()));
}

void Vehicle::AddCollisionDamage(int damage)
{
    if (!mStatic && !mIsDamageProof)
    {
        AddDamage(damage);
    }
}

void Vehicle::SetBomb(eCarBomb bombType)
{
    mBombType = bombType;
    if (bombType != eCarBomb_None)
    {
        SetCurrentDamage(0);
    }

    if (bombType == eCarBomb_Armed)
    {
        StartBombTimer();
    }
}

void Vehicle::ArmBomb()
{
    if (mBombType == eCarBomb_Timer)
    {
        mDestroyedBy = GetCarDriver();
        mBombType = eCarBomb_Armed;
        StartBombTimer();
    }
    else if (mBombType == eCarBomb_Instant)
    {
        mDestroyedBy = GetCarDriver();
        mBombType = eCarBomb_None;
        SetCurrentDamage(GetMaxDamage());
    }
}

void Vehicle::StartBombTimer()
{
    mBombTimeLeft = gGameParams.mCarBombTime;

    const Pedestrian* carDriver = GetCarDriver();
    if (HumanPlayer* player = carDriver ? carDriver->GetHumanPlayer() : nullptr)
    {
        player->mHUD.PushTimedPagerMessage(gGameTexts.GetText("bomb_set"), (int) std::round(mBombTimeLeft * GTA_TICKS_PER_SECOND / MISSION_TICKS_PER_SECOND));
    }
}

void Vehicle::UpdateBomb()
{
    switch (mBombType)
    {
        case eCarBomb_Armed:
            mBombTimeLeft -= gTimeManager.mGameFrameDelta;
            if (mBombTimeLeft <= 0.0f)
            {
                ExplodeBomb();
            }
        break;

        case eCarBomb_Damage:
            if (mCurrentDamage > gGameParams.mCarBombMinDamage)
            {
                ExplodeBomb();
            }
        break;

        case eCarBomb_SpeedWait:
            if (GetSpeedPixels() > mCarInfo->mMaxSpeed * 3 / 4)
            {
                mBombType = eCarBomb_Speed;
            }
        break;

        case eCarBomb_Speed:
            if (GetSpeedPixels() < mCarInfo->mMaxSpeed / 2)
            {
                ExplodeBomb();
            }
        break;

        default:
        break;
    }
}

void Vehicle::ExplodeBomb()
{
    mBombType = eCarBomb_None;

    const glm::vec3 position = mTransform.mPosition;
    gGameObjectsManager.CreateExplosion(mDestroyedBy, position);

    // explosions at corners are 8 pixels higher
    const float cornerHeight = position.y + Convert::PixelsToMeters(8);
    glm::vec2 corners[4];
    GetChassisCorners(corners);
    for (const glm::vec2& currCorner: corners)
    {
        gGameObjectsManager.CreateExplosion(mDestroyedBy, glm::vec3(currCorner.x, cornerHeight, currCorner.y));
    }
}

bool Vehicle::HasInvinciblePassenger() const
{
    for (const Pedestrian* currentPed: mPassengers)
    {
        if (currentPed->IsInvincible())
            return true;
    }
    return false;
}

void Vehicle::SetCurrentDamage(int damage)
{
    if ((damage > mCurrentDamage) && HasInvinciblePassenger())
        return;

    mCurrentDamage = damage;
    if (mCurrentDamage > 25)
    {
        mCurrentThrust = (125 - std::min(mCurrentDamage, 100)) * 0.01f * mCarInfo->mThrust;
    }
}

void Vehicle::IncThrust()
{
    if (mCurrentThrust < (1.4f * mCarInfo->mThrust))
    {
        mCurrentThrust *= 1.1f;
    }
}

int Vehicle::ComputeCollisionDamage(const Vehicle* otherCar) const
{
    // only hits with player car do damage
    bool isPlayerHit = IsDrivenByPlayer() || otherCar->IsDrivenByPlayer();
    if (!isPlayerHit || (mCarInfo->mModelID == eVehicle_Tank))
        return 0;

    // difference of momentums, velocity is along heading with integer speed
    auto getMomentum = [](const Vehicle* car)
    {
        glm::vec2 velocity = glm::floor(car->mTransform.GetDirectionVector() * (float) car->GetHitSpeedPixels());
        return car->mCarInfo->mMass * velocity;
    };
    glm::vec2 momentum = getMomentum(this) - getMomentum(otherCar);
    int impactEnergy = ((int) std::fabs(momentum.x) + (int) std::fabs(momentum.y)) / 4;
    if (impactEnergy < 1)
        return 0;

    float damage = impactEnergy / (2.0f * mCarInfo->mMass);
    if (otherCar->mCarInfo->mModelID == eVehicle_Tank)
    {
        damage = std::max(damage, 10.0f);
    }
    return (int) damage;
}

int Vehicle::GetHitSpeedPixels() const
{
    return (int) Convert::MetersPerSecondToPixelsPerTick(glm::length(mStepStartVelocity));
}

void Vehicle::UpdateMapContactDamage()
{
    // wall hit damages car when it moves away from wall
    if (mPrevMapContact && !mMapContact && !IsWrecked())
    {
        AddCollisionDamage(GetSpeedPixels() / 4);
    }
    mPrevMapContact = mMapContact;
    mMapContact = false;
}

void Vehicle::UpdateWallHit()
{
    if (mWallHitTicks <= 0.0f)
        return;

    mMapContact = true;
    mWallHitTicks -= GTA_TICKS_PER_SECOND * gPhysics.GetSimulationStepTime();
    if (mWallHitTicks <= 0.0f)
    {
        mPhysicsBody->SetLinearVelocity(mPhysicsBody->GetLinearVelocity() + mWallBounceVelocity);
    }
}

void Vehicle::UpdateOutOfControl()
{
    if (!mIsOutOfControl || IsDrivenByPlayer() || (mWallHitTicks > 0.0f))
        return;

    if (IsAtRest())
    {
        mIsOutOfControl = false;
    }
}

bool Vehicle::UpdateFallHeight(float groundHeight)
{
    float& height = mPhysicsBody->mPositionY;
    height = std::max(height, groundHeight);

    const float stepTime = gPhysics.GetSimulationStepTime();
    const bool isHovering = (mPhysicsBody->mFallHoverTime > 0.0f);
    mPhysicsBody->mFallHoverTime -= stepTime;

    if ((height - groundHeight) <= gGameParams.mCarFallHoldHeight)
        return true;

    if (HoldOnLedge())
        return false;

    if (!isHovering)
    {
        height = std::max(groundHeight, height - (gGameParams.mCarFallSpeed * stepTime));
    }
    else if (HasCornerOnSlope())
    {
        // car goes up while it leaves ramp
        height += CarRampRiseSpeed * stepTime;
    }
    return false;
}

bool Vehicle::HoldOnLedge()
{
    glm::vec2 corners[4];
    GetChassisCorners(corners);
    float cornerHeights[4];
    for (int icorner = 0; icorner < 4; ++icorner)
    {
        cornerHeights[icorner] = gPhysics.GetGroundHeightUnder(corners[icorner], mPhysicsBody->mPositionY);
    }
    const float ledgeHeight = *std::max_element(cornerHeights, cornerHeights + 4);
    if ((mPhysicsBody->mPositionY - ledgeHeight) > gGameParams.mCarFallHoldHeight)
        return false;

    // car that cannot slide off ledge falls through it
    mLedgeHoldTime += gPhysics.GetSimulationStepTime();
    if (mLedgeHoldTime > CarLedgeMaxHoldTime)
        return false;

    int speed = GetSpeedPixels();
    if ((ledgeHeight - mPhysicsBody->mPositionY) > gGameParams.mCarFallHoldHeight)
    {
        BounceFromLedge();
        speed = 0;
    }

    // fast car flies over edge without push
    if ((speed >= CarLedgePushMaxSpeed) && !IsDrivenByAi())
        return true;

    mIsOutOfControl = true;

    // push highest corners to car center, but only where there is no ground
    const float pushForce = CarForceScale * ((speed == 0) ? 2 : 1);
    const glm::ivec2 centerBlock = Convert::MetersToMapUnits(mPhysicsBody->GetPosition2());
    const int layer = (int) std::floor(Convert::MetersToMapUnits(ledgeHeight));
    for (int icorner = 0; icorner < 4; ++icorner)
    {
        if (cornerHeights[icorner] < ledgeHeight)
            continue;

        const glm::ivec2 block = Convert::MetersToMapUnits(corners[icorner]);
        glm::ivec2 direction = glm::sign(centerBlock - block);
        if (!gGameMap.IsEmptyBlock(block.x + direction.x, block.y, layer))
        {
            direction.x = 0;
        }
        if (!gGameMap.IsEmptyBlock(block.x, block.y + direction.y, layer))
        {
            direction.y = 0;
        }
        mPhysicsBody->AddForce(glm::vec2(direction) * pushForce, corners[icorner]);
    }
    return true;
}

void Vehicle::BounceFromLedge()
{
    glm::vec2 velocity = mPhysicsBody->GetLinearVelocity();
    const glm::vec2 moveBack = velocity * gPhysics.GetSimulationStepTime();
    mPhysicsBody->SetTransform(mPhysicsBody->GetPosition() - glm::vec3(moveBack.x, 0.0f, moveBack.y));

    // same bounce as from wall, but with half of speed
    mPhysicsBody->SetLinearVelocity(GetBounceVelocity(velocity * 0.5f));
    mMapContact = true;
}

void Vehicle::BounceFromWall(const ContactPoint& hitPoint)
{
    const glm::vec2 wallNormal = hitPoint.mNormal;

    // car slides along wall only if it hits it with one corner
    glm::vec2 hitVelocity = mStepStartVelocity;
    glm::vec2 pushVelocity {};
    if (GetCornersInWallCount() < 2)
    {
        hitVelocity = wallNormal * std::min(glm::dot(mStepStartVelocity, wallNormal), 0.0f);

        // wall pushes hit corner, so car turns along wall
        const glm::vec2 lever = Convert::MetersToPixels(hitPoint.mPosition - mPhysicsBody->GetPosition2());
        // game compares velocities with their signs, so push depends on direction
        const int force = std::abs((int) Convert::MetersPerSecondToPixelsPerTick(std::max(mStepStartVelocity.x, mStepStartVelocity.y)));
        const float torque = (lever.x * wallNormal.y - lever.y * wallNormal.x) * force;
        mStepStartOrientation += cxx::angle_t::from_radians(torque / mCarInfo->mMoment);
        pushVelocity = wallNormal * Convert::PixelsPerTickToMetersPerSecond(force / mCarInfo->mMass);
    }
    mWallBounceVelocity = mStepStartVelocity - hitVelocity + GetBounceVelocity(hitVelocity) + pushVelocity;
    mPhysicsBody->SetLinearVelocity(glm::vec2());
    mWallHitTicks = 1.0f;
    mWallStopTicks = 0.0f;
}

void Vehicle::StopAtWall(const ContactPoint& hitPoint, bool isFence)
{
    const float stopTicks = isFence ? 2.0f : 3.0f; // then wall pushes car away
    const float stepTicks = GTA_TICKS_PER_SECOND * gPhysics.GetSimulationStepTime();

    const glm::vec2 position = mPhysicsBody->GetPosition2();
    const glm::vec2 stopPosition = position - mPhysicsBody->GetLinearVelocity() * gPhysics.GetSimulationStepTime();
    mPhysicsBody->SetTransform(glm::vec3(stopPosition.x, mPhysicsBody->mPositionY, stopPosition.y));

    glm::vec2 velocity = GetDriveVelocity() * std::pow(gGameParams.mCarWallStopSpeed, stepTicks);
    mWallStopTicks += stepTicks;
    if ((mWallStopTicks > stopTicks) && (isFence || (GetCornersInWallCount() < 2)))
    {
        const int force = GetHitSpeedPixels() + std::abs((int) mDriveForce);
        const float pushScale = (force < 3) ? 0.125f : (force < 10) ? 0.25f : 0.5f;
        const glm::vec2 push = Convert::MetersToPixels(position - hitPoint.mPosition);
        velocity += push * Convert::PixelsPerTickToMetersPerSecond(pushScale / mCarInfo->mMass);
        mWallStopTicks = 0.0f;
    }
    mPhysicsBody->SetLinearVelocity(velocity);
}

glm::vec2 Vehicle::GetDriveVelocity() const
{
    const float driveSpeed = Convert::PixelsPerTickToMetersPerSecond(mDriveForce / mCarInfo->mMass) * GTA_TICKS_PER_SECOND * gPhysics.GetSimulationStepTime();
    return mStepStartVelocity + mPhysicsBody->GetWorldVector(LocalForwardVector) * driveSpeed;
}

bool Vehicle::IsDrivingInto(const glm::vec2& wallNormal) const
{
    const float MinAngleSin = 0.01f;
    const glm::vec2 velocity = GetDriveVelocity();
    return glm::dot(velocity, wallNormal) < -MinAngleSin * glm::length(velocity);
}

glm::vec2 Vehicle::GetBounceVelocity(const glm::vec2& hitVelocity) const
{
    const glm::vec2 velocity = hitVelocity * glm::step(glm::vec2(gGameParams.mCarMinImpactSpeed), glm::abs(hitVelocity));
    return -velocity * gGameParams.mCarWallRestitution;
}

int Vehicle::GetCornersInWallCount() const
{
    // car along map axis always hits wall with two corners
    const int AxisMaxAngle = 8;
    const int axisAngle = Convert::OrientationToFix16(mStepStartOrientation) % FIX16_QUARTER_TURN;
    if (std::min(axisAngle, FIX16_QUARTER_TURN - axisAngle) <= AxisMaxAngle)
        return 2;

    glm::vec2 corners[4];
    GetChassisCorners(corners);

    // without wall car moves half of game tick further on average
    const glm::vec2 nextMove = mStepStartVelocity * (0.5f / GTA_TICKS_PER_SECOND);
    const int layer = (int) Convert::MetersToMapUnits(mPhysicsBody->mPositionY);
    int cornersCount = 0;
    for (const glm::vec2& currCorner: corners)
    {
        const glm::ivec2 block = Convert::MetersToMapUnits(currCorner + nextMove);
        if (gGameMap.GetBlockInfo(block, layer)->mGroundType == eGroundType_Building)
        {
            ++cornersCount;
        }
    }
    return cornersCount;
}

void Vehicle::UpdateFallDamage()
{
    if (!IsInAir())
        return;

    bool isCornerOnSlope = HasCornerOnSlope();

    float fallDistance = mFallPrevHeight - mPhysicsBody->mPositionY;
    mFallPrevHeight = mPhysicsBody->mPositionY;

    if (IsWrecked() || IsCriticalDamageState())
        return;

    // 1 damage for each pixel of fall, but not above slope
    if ((fallDistance > 0.0f) && !isCornerOnSlope)
    {
        mFallDamagePixels += fallDistance / MAP_SPRITE_SCALE;
        int fallDamage = (int) mFallDamagePixels;
        mFallDamagePixels -= fallDamage;
        if (fallDamage > 0)
        {
            AddCollisionDamage(fallDamage);
        }
    }

    // damage in air stops at 50, landing doubles it
    if ((mCurrentDamage > 50) && !mIsDamageProof)
    {
        SetCurrentDamage(50);
    }
}

bool Vehicle::IsInWater() const
{
    return mPhysicsBody->mWaterContact;
}

void Vehicle::UpdateDamageFromRailways()
{
    if (IsWrecked() || !gTrains.IsElectricRailway(mTransform.mPosition))
    {
        mRailwaysTicks.Reset();
        return;
    }

    mRailwaysTicks.AddTime(gTimeManager.mGameFrameDelta);
    while (mRailwaysTicks.NextTick())
    {
        DamageInfo damageInfo;
        damageInfo.SetElectricityDamage();
        ReceiveDamage(damageInfo);
    }
}

bool Vehicle::IsScaringPedestrianAt(const glm::vec3& position) const
{
    if (std::fabs(position.y - mTransform.mPosition.y) > Convert::MapUnitsToMeters(0.5f))
        return false;

    // ai car scares at any forward speed
    // player car, car without driver and car out of control scares while it moves, at speed above 2 or with horn
    Pedestrian* carDriver = GetControllingDriver();
    const bool isAiCar = carDriver && !carDriver->IsHumanPlayerCharacter() && !IsOutOfControl();
    int pointsOffset = 0;
    if (isAiCar)
    {
        pointsOffset = (int) Convert::MetersPerSecondToPixelsPerTick(GetCurrentSpeed());
        if (pointsOffset <= 0)
            return false;
    }
    else
    {
        if (!mPhysicsBody->IsMoving() || ((GetSpeedPixels() <= 2) && !IsHornOn()))
            return false;
    }

    // car center must be on pavement
    if (gGameMap.GetBlockAtPosition(mTransform.mPosition)->mGroundType != eGroundType_Pawement)
        return false;

    // center and front edge points, ai car also uses rear edge point, ai car front and rear points move ahead by speed
    const glm::vec2 direction = mTransform.GetDirectionVector();
    const glm::vec2 center = mTransform.GetPosition2();
    const glm::vec2 halfLengthOffset = direction * (mCarInfo->mDimensions.z * 0.5f);
    const glm::vec2 speedOffset = direction * Convert::PixelsToMeters(pointsOffset);
    const glm::vec2 points[] = { center, center + halfLengthOffset + speedOffset, center - halfLengthOffset + speedOffset };
    const int pointsCount = isAiCar ? 3 : 2;

    const glm::vec2 position2 (position.x, position.z);
    for (int ipoint = 0; ipoint < pointsCount; ++ipoint)
    {
        const glm::vec2 distance = glm::abs(position2 - points[ipoint]);
        if ((distance.x < gGameParams.mAiScareDistance) && (distance.y < gGameParams.mAiScareDistance))
            return true;
    }
    return false;
}

bool Vehicle::IsCriticalDamageState() const
{
    return mCurrentDamage >= GetMaxDamage();
}

void Vehicle::UpdateEngineSound()
{
    if (mSfxEmitter == nullptr)
    {
        InitSounds();
        if (mSfxEmitter == nullptr)
            return;
    }

    UpdateBurningSound();

    if (IsWrecked() || (!HasPassengers() && !mRemoteDriver && !mIsFlying))
    {
        mSfxEmitter->StopSound(eCarSfxChannelIndex_Engine);
        mSfxEmitter->StopSound(eCarSfxChannelIndex_Skid);
        mSfxEmitter->StopSound(eCarSfxChannelIndex_Music);
        mSfxEmitter->StopSound(eCarSfxChannelIndex_DamagedEngine);
        mSfxEmitter->StopSound(eCarSfxChannelIndex_ReverseBeep);
        return;
    }

    int speed = GetSpeedPixels();
    UpdateSkidSound(speed);
    UpdateMusicSound();
    UpdateDamagedEngineSound(speed);
    if (mRotorBlades)
    {
        PlayLoopSound(eCarSfxChannelIndex_Engine, SfxLevel_HelicopterRotor, 1.0f);
        SetCarSoundSampleRate(mSfxEmitter, eCarSfxChannelIndex_Engine, SfxLevel_HelicopterRotor, (int) mRotorSampleRate);
        mSfxEmitter->SetGain(eCarSfxChannelIndex_Engine, RotorGain);
        return;
    }
    UpdateTruckSounds(speed);

    SfxSampleIndex sfxIndex = SfxLevel_FirstCarEngineSound + mCarInfo->mEngine;
    int sampleRate = GetCarEngineSampleRate(mCarInfo, sfxIndex, speed);
    if (sampleRate == 0)
    {
        mSfxEmitter->StopSound(eCarSfxChannelIndex_Engine);
        return;
    }

    if (!mSfxEmitter->IsPlaying(eCarSfxChannelIndex_Engine))
    {
        if (!StartGameObjectSound(eCarSfxChannelIndex_Engine, eSfxSampleType_Level, sfxIndex, SfxFlags_Loop))
            return;
    }

    // player car sound does not fade when camera moves away, except boat and toy car
    const bool isPlayerCar = IsDrivenByPlayer() && (mCarInfo->mSoundFunction != 2) && (mCarInfo->mSoundFunction != 3);
    mSfxEmitter->SetIgnoreDistance(eCarSfxChannelIndex_Engine, isPlayerCar);

    // engine runs faster when wheels are in air
    if (IsInAir())
    {
        sampleRate *= 3;
    }
    float engineGain = GetCarSoundGain(speed, isPlayerCar);
    if (isPlayerCar && (mCarInfo->mSoundFunction != 4)) // tank is louder
    {
        engineGain *= PlayerEngineGain;
    }
    SetCarSoundSampleRate(mSfxEmitter, eCarSfxChannelIndex_Engine, sfxIndex, sampleRate);
    mSfxEmitter->SetGain(eCarSfxChannelIndex_Engine, engineGain);
}

void Vehicle::UpdateMusicSound()
{
    // sound of each radio station, -1 for station without sound
    static const int StationSounds[] = { 0, 1, -1, 2, 3, 4 };

    if (!mCarInfo->mConvertible || (mCarInfo->mRadio >= CountOf(StationSounds)) || (StationSounds[mCarInfo->mRadio] == -1))
        return;

    // player hears radio of own car
    if (IsDrivenByPlayer() && (gCvarGameMusicMode.mValue != eGameMusicMode_Disabled))
    {
        mSfxEmitter->StopSound(eCarSfxChannelIndex_Music);
        return;
    }

    PlayLoopSound(eCarSfxChannelIndex_Music, SfxLevel_CarMusic + StationSounds[mCarInfo->mRadio], 1.0f);
    mSfxEmitter->SetGain(eCarSfxChannelIndex_Music, CarMusicGain);
}

void Vehicle::UpdateSkidSound(int speed)
{
    int skidValue = (int) mSkidValue;
    bool isHandBrakeSkid = mCtlState.mHandBrake && (speed > 1);
    bool isSkidding = false;
    int sampleRate = 0;
    if (mCarInfo->mSoundFunction == 5) // heavy vehicles
    {
        isSkidding = ((speed > 14) && (skidValue > 40)) || isHandBrakeSkid;
        sampleRate = (skidValue / 2) * 150 + 8000;
    }
    else if (mCarInfo->mSoundFunction != 4) // tank does not skid
    {
        isSkidding = (skidValue > 12) || isHandBrakeSkid;
        sampleRate = skidValue * 150 + 8000;
    }

    if (!isSkidding || mIsFlying)
    {
        mSfxEmitter->StopSound(eCarSfxChannelIndex_Skid);
        return;
    }

    if (!mSfxEmitter->IsPlaying(eCarSfxChannelIndex_Skid))
    {
        if (!StartGameObjectSound(eCarSfxChannelIndex_Skid, eSfxSampleType_Level, SfxLevel_CarSkid, SfxFlags_Loop))
            return;
    }
    SetCarSoundSampleRate(mSfxEmitter, eCarSfxChannelIndex_Skid, SfxLevel_CarSkid, sampleRate);
    mSfxEmitter->SetIgnoreDistance(eCarSfxChannelIndex_Skid, IsDrivenByPlayer());
    mSfxEmitter->SetGain(eCarSfxChannelIndex_Skid, GetCarSoundGain(speed, IsDrivenByPlayer()));
}

void Vehicle::UpdateTruckSounds(int speed)
{
    if ((mCarInfo->mEngine == TruckEngine) && (mCtlState.mDriveDirection < 0.0f) && (speed > 0))
    {
        PlayLoopSound(eCarSfxChannelIndex_ReverseBeep, SfxLevel_CarReverseBeep, 1.0f);
        mSfxEmitter->SetGain(eCarSfxChannelIndex_ReverseBeep, 0.4f);
    }
    else
    {
        mSfxEmitter->StopSound(eCarSfxChannelIndex_ReverseBeep);
    }

    mAirBrakeSpeed = std::max(mAirBrakeSpeed, speed);
    if (speed == 0)
    {
        if ((mCarInfo->mSoundFunction == 5) && (mAirBrakeSpeed > AirBrakeMinSpeed))
        {
            StartPositionalSound(SfxLevel_CarAirBrake);
        }
        mAirBrakeSpeed = 0;
    }
}

void Vehicle::UpdateDamagedEngineSound(int speed)
{
    if ((mCurrentDamage <= DamagedEngineMinDamage) || IsCriticalDamageState())
    {
        mSfxEmitter->StopSound(eCarSfxChannelIndex_DamagedEngine);
        return;
    }

    PlayLoopSound(eCarSfxChannelIndex_DamagedEngine, SfxLevel_CarDamagedEngine, 1.0f);
    SetCarSoundSampleRate(mSfxEmitter, eCarSfxChannelIndex_DamagedEngine, SfxLevel_CarDamagedEngine, GetGearsSampleRate(speed));
    mSfxEmitter->SetGain(eCarSfxChannelIndex_DamagedEngine, 0.5f * (mCurrentDamage - DamagedEngineMinDamage) / DamagedEngineMinDamage);
}

void Vehicle::UpdateBurningSound()
{
    if (!IsBurn())
    {
        mSfxEmitter->StopSound(eCarSfxChannelIndex_Burning);
        return;
    }

    PlayLoopSound(eCarSfxChannelIndex_Burning, SfxLevel_CarBurning, 1.0f);
    if (const SfxSample* sfxSample = gAudioManager.GetSound(eSfxSampleType_Level, SfxLevel_CarBurning))
    {
        SetCarSoundSampleRate(mSfxEmitter, eCarSfxChannelIndex_Burning, SfxLevel_CarBurning, sfxSample->GetSampleRate() + gCarnageGame.mGameRand.generate_int(1999));
    }
    mSfxEmitter->SetGain(eCarSfxChannelIndex_Burning, 0.3f);
}

void Vehicle::UpdateSkidMarks()
{
    bool isSkidMarkVehicle = (mCarInfo->mClassID == eVehicleClass_StandardCar) || (mCarInfo->mClassID == eVehicleClass_Motorcycle);
    if (!isSkidMarkVehicle || (mSkidValue <= 20.0f) || IsInAir() || mIsFlying)
    {
        mSkidMarkTime = 0.0f;
        mBloodSkidMarks[0] = mBloodSkidMarks[1] = 0;
        return;
    }

    mSkidMarkTime -= gPhysics.GetSimulationStepTime();
    if (mSkidMarkTime > 0.0f)
        return;

    mSkidMarkTime += 1.0f / GTA_TICKS_PER_SECOND;

    glm::vec2 velocity = mPhysicsBody->GetLinearVelocity();
    cxx::angle_t heading = mTransform.mOrientation;
    if (glm::length(velocity) > 0.0f)
    {
        heading = cxx::angle_t::from_radians(::atan2f(velocity.y, velocity.x));
    }

    float rearOffset = -mCarInfo->mDimensions.z * 0.5f;
    if (mCarInfo->mClassID == eVehicleClass_Motorcycle)
    {
        CreateSkidMark(LocalForwardVector * rearOffset, heading, mBloodSkidMarks[0]);
        return;
    }

    float sideOffset = mCarInfo->mDimensions.x * 0.25f;
    CreateSkidMark(LocalForwardVector * rearOffset + LocalLateralVector * sideOffset, heading, mBloodSkidMarks[0]);
    CreateSkidMark(LocalForwardVector * rearOffset - LocalLateralVector * sideOffset, heading, mBloodSkidMarks[1]);
}

void Vehicle::CreateSkidMark(const glm::vec2& localPosition, cxx::angle_t heading, int& bloodSkidMarks)
{
    const int MaxSkidMarksInArea = 17;

    glm::vec2 position2 = mPhysicsBody->GetWorldPoint(localPosition);
    glm::vec3 position(position2.x, mTransform.mPosition.y, position2.y);
    glm::ivec3 mapBlock = Convert::MetersToMapUnits(position);
    const MapBlockInfo* blockInfo = gGameMap.GetBlockInfo(mapBlock.x, mapBlock.z, mapBlock.y);
    // ground type is in block above block with lid graphic
    const MapBlockInfo* lidBlockInfo = gGameMap.GetBlockInfo(mapBlock.x, mapBlock.z, mapBlock.y - 1);

    SkidMarkArea area = ScanSkidMarkArea(position);
    gGameObjectsManager.CreateSmoke(position, heading);

    int objectType = GameObjectType_SkidMark;
    if (bloodSkidMarks > 0)
    {
        objectType = GameObjectType_BloodSkidMark;
        --bloodSkidMarks;
    }
    else if (IsDirtSkidMarkLid(lidBlockInfo->mFaces[eBlockFace_Lid]))
    {
        objectType = GameObjectType_DirtSkidMark;
    }

    if (area.mIsBloodNear)
    {
        bloodSkidMarks = gCarnageGame.mGameRand.generate_int(9) + 12;
    }

    bool isSkidMarkGround = (blockInfo->mGroundType == eGroundType_Road) ||
        (blockInfo->mGroundType == eGroundType_Pawement) ||
        (blockInfo->mGroundType == eGroundType_Field);
    if (!isSkidMarkGround || (blockInfo->mSlopeType != 0) || (area.mSkidMarksCount >= MaxSkidMarksInArea) ||
        ((gGameParams.mCarSkidMarksMaxCount > 0) && (gGameObjectsManager.mSkidMarksCount >= gGameParams.mCarSkidMarksMaxCount)))
        return;

    Decoration* skidMark = gGameObjectsManager.CreateDecoration(position, heading, &gGameMap.mStyleData.mObjects[objectType]);
    if (skidMark)
    {
        skidMark->SetDrawOrder(eSpriteDrawOrder_GroundDecals);
    }
}

void Vehicle::UpdateHorn()
{
    if (IsWrecked())
    {
        SetSirenOn(false);
    }

    if (mSfxEmitter == nullptr)
        return;

    if (!IsHornOn())
    {
        mSfxEmitter->StopSound(eCarSfxChannelIndex_Misc);
        return;
    }

    PlayHornSound(eCarSfxChannelIndex_Misc);
    float gain = SirenGain;
    if (!mIsSirenHorn)
    {
        gain = GetControllingDriver()->IsHumanPlayerCharacter() ? PlayerHornGain : AiHornGain;
    }
    mSfxEmitter->SetGain(eCarSfxChannelIndex_Misc, gain);
}

void Vehicle::PlayHornSound(eCarSfxChannelIndex channel)
{
    if (mCarInfo->mHorn == SirenHornValue)
    {
        PlayLoopSound(channel, SfxLevel_SirenHorn, 1.0f);
        return;
    }

    // tens digit is sound, ones digit is pitch
    const SfxSampleIndex sfxIndex = SfxLevel_FirstCarHornSound + (mCarInfo->mHorn / 10);
    if (const SfxSample* sfxSample = gAudioManager.GetSound(eSfxSampleType_Level, sfxIndex))
    {
        PlayLoopSound(channel, sfxIndex, 1.0f + (mCarInfo->mHorn % 10) * 512.0f / sfxSample->GetSampleRate());
    }
}

void Vehicle::PlayLoopSound(eCarSfxChannelIndex channel, SfxSampleIndex sfxIndex, float pitch)
{
    if (!mSfxEmitter->IsPlaying(channel) && StartGameObjectSound(channel, eSfxSampleType_Level, sfxIndex, SfxFlags_Loop))
    {
        mSfxEmitter->SetPitch(channel, pitch);
    }
}

void Vehicle::StartAlarm()
{
    mIsAlarmActive = (mAlarmType != eCarAlarm_COUNT);
}

void Vehicle::StopAlarm()
{
    mIsAlarmActive = false;
    mAlarmType = eCarAlarm_COUNT;
}

void Vehicle::UpdateAlarm()
{
    if (mSfxEmitter == nullptr)
        return;

    const bool hasSirenHorn = (mCarInfo->mHorn == SirenHornValue);
    if ((!mIsAlarmActive && !mIsSirenOn) || IsWrecked() || (hasSirenHorn && IsHornOn()))
    {
        mSfxEmitter->StopSound(eCarSfxChannelIndex_Alarm);
        return;
    }

    if (mIsSirenOn || hasSirenHorn)
    {
        PlayLoopSound(eCarSfxChannelIndex_Alarm, SfxLevel_Siren, 1.0f);
    }
    else if (mAlarmType == eCarAlarm_Horn)
    {
        PlayHornSound(eCarSfxChannelIndex_Alarm);
    }
    else
    {
        PlayLoopSound(eCarSfxChannelIndex_Alarm, SfxLevel_CarAlarm, (mAlarmType == eCarAlarm_Fast) ? 1.7f : 1.0f);
    }
    mSfxEmitter->SetGain(eCarSfxChannelIndex_Alarm, SirenGain);
}

void Vehicle::UpdateHits()
{
    PhysicsQueryResult touchingObjects;
    gPhysics.QueryObjectsTouching(mPhysicsBody, touchingObjects);

    bool isBlocked = false;
    bool isHeld = false;
    int hitCount = 0;
    GameObject* hitObjects[MaxPhysicsQueryElements];
    int crushCount = 0;
    Vehicle* crushedCars[MaxPhysicsQueryElements];
    for (int icurr = 0; icurr < touchingObjects.mElementsCount; ++icurr)
    {
        GameObject* otherObject = touchingObjects.mElements[icurr].mPhysicsObject->mGameObject;
        float heightDifference = std::fabs(otherObject->mPhysicsBody->mPositionY - mPhysicsBody->mPositionY);
        if (otherObject->IsMarkedForDeletion() || (heightDifference >= gGameParams.mObjectsCollisionHeight))
            continue;

        Obstacle* obstacle = ToObstacle(otherObject);
        if (obstacle && !gGameCheatsWindow.mEnableObjectCollisions)
            continue;

        Vehicle* otherCar = ToVehicle(otherObject);
        if (otherCar && DrivesThrough(otherCar))
        {
            if (!IsAtRest())
            {
                crushedCars[crushCount++] = otherCar;
            }
        }
        else if (otherCar || (obstacle && obstacle->IsSolid()))
        {
            isBlocked = true;
            isHeld = isHeld || (otherCar && otherCar->DrivesThrough(this));
        }
        else if (obstacle || otherObject->IsCrateClass() || otherObject->IsPowerupClass())
        {
            hitObjects[hitCount++] = otherObject;
        }
    }

    // car under moving tank stays in place and loses speed
    if (isHeld)
    {
        if (!mIsHeld)
        {
            mHeldTransform = mTransform;
        }
        mPhysicsBody->SetLinearVelocity(mPhysicsBody->GetLinearVelocity() * CarHeldSpeedScale);
    }
    mIsHeld = isHeld;

    // car hits objects only when nothing blocked it on last tick
    if (!mObstacleCollision)
    {
        if (mHitSound != SfxLevel_COUNT)
        {
            StartPositionalSound(mHitSound);
        }
        for (int icurr = 0; icurr < hitCount; ++icurr)
        {
            if (Obstacle* obstacle = ToObstacle(hitObjects[icurr]))
            {
                HandleObstacleHit(obstacle);
            }
            else if (Crate* crate = ToCrate(hitObjects[icurr]))
            {
                HandleCrateHit(crate);
            }
            else if (Powerup* powerup = ToPowerup(hitObjects[icurr]))
            {
                HandlePowerupHit(powerup);
            }
        }
        for (int icurr = 0; icurr < crushCount; ++icurr)
        {
            HitCar(crushedCars[icurr], mTransform.GetPosition2());
        }
    }
    // solid object or car hit also blocks when car moved away from it before tick
    mObstacleCollision = isBlocked || mCarCollision || (mHitSound != SfxLevel_COUNT);
    mHitSound = SfxLevel_COUNT;
    mCarCollision = false;
}

SfxSampleIndex Vehicle::GetCrashSound() const
{
    const int hitSpeed = GetHitSpeedPixels();
    return (hitSpeed < CarCrash2MinSpeed) ? SfxLevel_CarCrash1 :
        (hitSpeed < CarCrash3MinSpeed) ? SfxLevel_CarCrash2 : SfxLevel_CarCrash3;
}

void Vehicle::HandleTrainHit(const glm::vec2& hitPoint)
{
    StartPositionalSound(GetCrashSound());
    if (IsStandingBike())
    {
        KnockOverBike();
        SetCurrentDamage(TrainHitBikeDamage);
    }
    AddDamage(TrainHitDamage);

    // car moves half of the distance in one tick
    const float ticksPerSecond = GTA_TICKS_PER_SECOND;
    mPhysicsBody->SetLinearVelocity((mTransform.GetPosition2() - hitPoint) * 0.5f * ticksPerSecond);
    mIsOutOfControl = true;
}

void Vehicle::HandleObstacleHit(Obstacle* obstacle)
{
    int speed = GetSpeedPixels();
    int direction = Convert::OrientationToFix16(mTransform.mOrientation);

    // sound plays when object is not moving yet
    bool isObjectStopped = !obstacle->IsMoving();
    switch (obstacle->GetObjectType())
    {
        case GameObjectType_Tire1:
        case GameObjectType_Tire2:
        case GameObjectType_Cone:
        case GameObjectType_Flowers:
        case GameObjectType_Barrel2:
            if (speed > 1)
            {
                obstacle->Kick(speed, direction);
                StartPositionalSound(SfxLevel_ObjectHit);
            }
        break;

        case GameObjectType_BinLid:
            if (speed > 0)
            {
                if (isObjectStopped)
                {
                    StartPositionalSound(SfxLevel_CarCrash1);
                }
                obstacle->Kick(speed, direction);
            }
        break;

        case GameObjectType_Bin:
            if (speed > 0)
            {
                if (isObjectStopped)
                {
                    StartPositionalSound(SfxLevel_CarCrash2);
                    StartPositionalSound(SfxLevel_RubbishHit);
                }
                obstacle->Kick(speed, direction);
            }
        break;

        case GameObjectType_Barrier:
        case GameObjectType_Gravestone1:
        case GameObjectType_Bench:
        case GameObjectType_Barrier3:
            // ai driver sets car speed itself
            if (!IsDrivenByAi() && (mCarInfo->mModelID != eVehicle_Tank))
            {
                mPhysicsBody->SetLinearVelocity(mPhysicsBody->GetLinearVelocity() * CarBarrierHitSpeedScale);
            }
            if (speed > 0)
            {
                if (isObjectStopped)
                {
                    StartPositionalSound(SfxLevel_CrateBreak);
                }
                obstacle->Kick(speed, direction);
            }
        break;

        case GameObjectType_Rubbish:
        {
            StartPositionalSound(SfxLevel_RubbishHit);
            GameObjectInfo& objectInfo = gGameMap.mStyleData.mObjects[GameObjectType_RubbishExploding];
            Decoration* scatteredRubbish = gGameObjectsManager.CreateDecoration(obstacle->mTransform.mPosition, obstacle->mTransform.mOrientation, &objectInfo);
            if (scatteredRubbish)
            {
                scatteredRubbish->PlayOnce();
            }
            obstacle->MarkForDeletion();
        }
        break;
    }
}

void Vehicle::HandleCrateHit(Crate* crate)
{
    if (IsDrivenByPlayer())
    {
        crate->Break();
    }
}

void Vehicle::HandlePowerupHit(Powerup* powerup)
{
    if (Pedestrian* carDriver = GetCarDriver())
    {
        powerup->PickUp(carDriver);
    }
}

void Vehicle::StartPositionalSound(SfxSampleIndex sfxIndex)
{
    gAudioManager.StartPositionalSound(eSfxSampleType_Level, sfxIndex, SfxFlags_RandomPitch, mTransform.mPosition);
}

int Vehicle::GetSpeedPixels() const
{
    return (int) Convert::MetersPerSecondToPixelsPerTick(glm::length(mPhysicsBody->GetLinearVelocity()));
}

bool Vehicle::IsInAir() const
{
    return mPhysicsBody->mFalling;
}

bool Vehicle::IsFlying() const
{
    return mIsFlying;
}

bool Vehicle::HasCornerOnSlope() const
{
    glm::vec2 corners[4];
    GetChassisCorners(corners);

    for (const glm::vec2& currCorner: corners)
    {
        // car in air can be higher than slope block
        float groundHeight = gPhysics.GetGroundHeightUnder(currCorner, mPhysicsBody->mPositionY);
        int layer = (int) Convert::MetersToMapUnits(groundHeight);
        glm::ivec2 blockPosition = Convert::MetersToMapUnits(currCorner);
        if (gGameMap.GetBlockInfo(blockPosition, layer)->mSlopeType > 0)
            return true;
    }
    return false;
}

float Vehicle::GetCurrentSpeed() const
{
    if (mPhysicsBody)
    {
        glm::vec2 currentForwardNormal = mPhysicsBody->GetWorldVector(LocalForwardVector);
        glm::vec2 forwardVelocity = currentForwardNormal * glm::dot(currentForwardNormal, mPhysicsBody->GetLinearVelocity());
        return glm::dot(forwardVelocity, currentForwardNormal);
    }
    return 0.0f;
}

void Vehicle::GetChassisCorners(glm::vec2 corners[4]) const
{
    GetChassisCornersLocal(corners);
    for (int icorner = 0; icorner < 4; ++icorner)
    {
        corners[icorner] = mPhysicsBody->GetWorldPoint(corners[icorner]);
    }
}

void Vehicle::GetChassisCornersLocal(glm::vec2 corners[4]) const
{
    Collider* chassis = mPhysicsBody->GetColliderWithIndex(0);
    debug_assert(chassis);

    const CollisionShape& shapeData = chassis->mShapeData;
    debug_assert(shapeData.mType == eCollisionShape_Box);

    corners[0] = {shapeData.mBox.mCenter.x - shapeData.mBox.mHalfExtents.x, shapeData.mBox.mCenter.z - shapeData.mBox.mHalfExtents.z};
    corners[1] = {shapeData.mBox.mCenter.x + shapeData.mBox.mHalfExtents.x, shapeData.mBox.mCenter.z - shapeData.mBox.mHalfExtents.z};
    corners[2] = {shapeData.mBox.mCenter.x + shapeData.mBox.mHalfExtents.x, shapeData.mBox.mCenter.z + shapeData.mBox.mHalfExtents.z};
    corners[3] = {shapeData.mBox.mCenter.x - shapeData.mBox.mHalfExtents.x, shapeData.mBox.mCenter.z + shapeData.mBox.mHalfExtents.z};
}

bool Vehicle::IsChassisOverlappingBox(const glm::vec2& boxCenter, const glm::vec2& boxExtents) const
{
    glm::vec2 corners[4];
    GetChassisCorners(corners);

    return cxx::is_box_overlapping(corners, boxCenter, boxExtents);
}

void Vehicle::GetTireCorners(eCarTire tireID, glm::vec2 corners[4]) const
{
    debug_assert(tireID < eCarTire_COUNT);

    const float wheel_size_w = Convert::PixelsToMeters(CAR_WHEEL_SIZE_W_PX) * 0.5f;
    const float wheel_size_h = Convert::PixelsToMeters(CAR_WHEEL_SIZE_H_PX) * 0.5f;
    static const glm::vec2 points[4] =
    {
        glm::vec2(-wheel_size_h, -wheel_size_w),
        glm::vec2( wheel_size_h, -wheel_size_w),
        glm::vec2( wheel_size_h,  wheel_size_w),
        glm::vec2(-wheel_size_h,  wheel_size_w),
    };
    float positionOffset = 0.0f;
    if (tireID == eCarTire_Rear)
    {
        positionOffset = mRearTireOffset;
    }
    else
    {
        positionOffset = mFrontTireOffset;
    }

    for (int icorner = 0; icorner < 4; ++icorner)
    {
        glm::vec2 currPoint = points[icorner];
        if ((tireID == eCarTire_Front) && mSteeringAngleRadians)
        {
            currPoint = glm::rotate(points[icorner], mSteeringAngleRadians);
        }
        glm::vec2 point = mPhysicsBody->GetWorldPoint(currPoint + glm::vec2(positionOffset, 0.0f));
        corners[icorner] = point;
    }
}

void Vehicle::UpdateSteer(const DriveCtlState& currCtlState)
{
    // front tyres keep their direction in world space when car turns
    float timeDelta = gPhysics.GetSimulationStepTime();
    float bodyAngle = mPhysicsBody->GetOrientation().to_radians();

    if (currCtlState.mSteerDirection != 0.0f)
    {
        if (!IsInAir())
        {
            // style data has turn ratio in degrees per tick
            float turnStep = glm::radians(1.0f * mCarInfo->mTurnRatio) * GTA_TICKS_PER_SECOND * timeDelta;
            if (mWheelieTime > 0.0f)
            {
                turnStep *= WheelieSteerScale;
            }
            // stick position sets angle of tyres
            const float steeringAngle = std::remainder(mSteeringAngleWorld - bodyAngle, glm::two_pi<float>());
            const float angleDelta = currCtlState.mSteerDirection * CarSteeringLockAngle - steeringAngle;
            mSteeringAngleWorld += glm::clamp(angleDelta, -turnStep, turnStep);
        }
    }
    else
    {
        float steeringSin = std::sin(mSteeringAngleWorld - bodyAngle);
        if (steeringSin >= CarSteeringCenterAngle)
        {
            mSteeringAngleWorld -= CarSteeringRecenterSpeed * timeDelta;
        }
        else if (steeringSin < -CarSteeringCenterAngle)
        {
            mSteeringAngleWorld += CarSteeringRecenterSpeed * timeDelta;
        }

        // road assist turns player car to nearest road direction
        if (IsDrivenByPlayer() && (currCtlState.mDriveDirection >= 0.0f) && (GetSpeedPixels() > 6))
        {
            if (gGameMap.GetBlockAtPosition(mTransform.mPosition)->mGroundType == eGroundType_Road)
            {
                float axisAngle = glm::round(bodyAngle / glm::half_pi<float>()) * glm::half_pi<float>();
                float axisOffset = bodyAngle - axisAngle;
                if (std::fabs(axisOffset) < CarRoadAssistLockAngle)
                {
                    bodyAngle = axisAngle;
                    mPhysicsBody->SetOrientation(cxx::angle_t::from_radians(axisAngle));
                    mPhysicsBody->SetAngularVelocity(cxx::angle_t());
                    mSteeringAngleWorld = axisAngle;
                }
                else if (std::fabs(axisOffset) < CarRoadAssistAngle)
                {
                    mSteeringAngleWorld -= glm::sign(axisOffset) * CarRoadAssistSpeed * timeDelta;
                }
            }
        }
    }

    mSteeringAngleRadians = std::remainder(mSteeringAngleWorld - bodyAngle, glm::two_pi<float>());
    mSteeringAngleRadians = glm::clamp(mSteeringAngleRadians, -CarSteeringLockAngle, CarSteeringLockAngle);
    mSteeringAngleWorld = bodyAngle + mSteeringAngleRadians;
}

void Vehicle::UpdateTyreForces(const DriveCtlState& currCtlState)
{
    mSkidValue = 0.0f;

    if (IsInAir())
        return;

    float driveForce = 0.0f;
    if (currCtlState.mDriveDirection > 0.0f)
    {
        driveForce = mCurrentThrust * currCtlState.mDriveDirection;
        if ((mCarInfo->mModelID == eVehicle_Tank) && (GetSpeedPixels() > mCarInfo->mMaxSpeed))
        {
            driveForce = 0.0f;
        }
    }
    else if (currCtlState.mDriveDirection < 0.0f)
    {
        float reverseCoef = (mCarInfo->mClassID == eVehicleClass_Motorcycle) ? 0.15f : 0.5f;
        driveForce = mCurrentThrust * reverseCoef * currCtlState.mDriveDirection;
    }
    mDriveForce = driveForce;

    // rear tyres have more grip, hand brake makes them slide
    bool isCoach = (mCarInfo->mModelID == eVehicle_Coach);
    float rearCoef = isCoach ? CoachRearTyreCoef : CarRearTyreCoef;
    float rearForwardFriction = mCarInfo->mTyreAdhesionX * rearCoef;
    float rearLateralFriction = mCarInfo->mTyreAdhesionY * rearCoef;
    if (currCtlState.mHandBrake)
    {
        rearForwardFriction = (mCarInfo->mHandbrakeFriction + mCarInfo->mTyreAdhesionX) * rearCoef;
        rearLateralFriction = mCarInfo->mTyreAdhesionY * (isCoach ? CoachRearTyreCoef : CarHandBrakeLateralCoef);
    }

    float lateralForce = ApplyTyreForce(eCarTire_Front, mCarInfo->mTyreAdhesionX, mCarInfo->mTyreAdhesionY, 0.0f);
    lateralForce += ApplyTyreForce(eCarTire_Rear, rearForwardFriction, rearLateralFriction, driveForce);
    mSkidValue = std::fabs(lateralForce);

    // hand brake with gas always makes skid
    if (currCtlState.mHandBrake && (currCtlState.mDriveDirection > 0.0f) && (GetSpeedPixels() > 2))
    {
        mSkidValue = 21.0f;
    }
}

float Vehicle::ApplyTyreForce(eCarTire tireID, float forwardFriction, float lateralFriction, float driveForce)
{
    glm::vec2 tirePosition = GetTirePosition(tireID);
    glm::vec2 tireForward = GetTireForward(tireID);
    glm::vec2 tireLateral = GetTireLateral(tireID);

    // tyre forces are in pixels per tick and do not use mass
    float metersPerSecond = Convert::PixelsPerTickToMetersPerSecond(1.0f);
    glm::vec2 tireVelocity = mPhysicsBody->GetLinearVelocityFromWorldPoint(tirePosition) / metersPerSecond;
    float forwardForce = driveForce - forwardFriction * glm::dot(tireVelocity, tireForward);
    float lateralForce = -lateralFriction * glm::dot(tireVelocity, tireLateral);

    mPhysicsBody->AddForce((tireForward * forwardForce + tireLateral * lateralForce) * CarForceScale, tirePosition);
    return lateralForce;
}

glm::vec2 Vehicle::GetTireLateralVelocity(eCarTire tireID) const
{
    debug_assert(tireID < eCarTire_COUNT);

    glm::vec2 normal_vector = GetTireLateral(tireID);
    glm::vec2 local_position = GetTireLocalPos(tireID);

    return normal_vector * glm::dot(normal_vector, mPhysicsBody->GetLinearVelocityFromLocalPoint(local_position));
}

glm::vec2 Vehicle::GetTireForwardVelocity(eCarTire tireID) const
{
    debug_assert(tireID < eCarTire_COUNT);

    glm::vec2 normal_vector = GetTireForward(tireID);
    glm::vec2 local_position = GetTireLocalPos(tireID);

    return normal_vector * glm::dot(normal_vector, mPhysicsBody->GetLinearVelocityFromLocalPoint(local_position));
}

glm::vec2 Vehicle::GetTirePosition(eCarTire tireID) const
{
    debug_assert(tireID < eCarTire_COUNT);

    glm::vec2 local_position = GetTireLocalPos(tireID);
    return mPhysicsBody->GetWorldPoint(local_position);
}

glm::vec2 Vehicle::GetTireForward(eCarTire tireID) const
{
    debug_assert(tireID < eCarTire_COUNT);

    glm::vec2 local_vector = GetTireLocalForward(tireID);
    return mPhysicsBody->GetWorldVector(local_vector);
}

glm::vec2 Vehicle::GetTireLateral(eCarTire tireID) const
{
    debug_assert(tireID < eCarTire_COUNT);

    glm::vec2 local_vector = GetTireLocalLateral(tireID);
    return mPhysicsBody->GetWorldVector(local_vector);
}

glm::vec2 Vehicle::GetTireLocalPos(eCarTire tireID) const
{
    if (tireID == eCarTire_Rear)
    {
        return (LocalForwardVector * mRearTireOffset);
    }
    if (tireID == eCarTire_Front)
    {
        return (LocalForwardVector * mFrontTireOffset);
    }
    debug_assert(false);
    return {};
}

glm::vec2 Vehicle::GetTireLocalForward(eCarTire tireID) const
{
    if (tireID == eCarTire_Rear)
    {
        return LocalForwardVector;
    }
    if (tireID == eCarTire_Front)
    {
        return glm::rotate(LocalForwardVector, mSteeringAngleRadians);
    }
    debug_assert(false);
    return {};
}

glm::vec2 Vehicle::GetTireLocalLateral(eCarTire tireID) const
{
    if (tireID == eCarTire_Rear)
    {
        return LocalLateralVector;
    }
    if (tireID == eCarTire_Front)
    {
        return glm::rotate(LocalLateralVector, mSteeringAngleRadians);
    }
    debug_assert(false);
    return {};
}

void Vehicle::SetRemap(int remapIndex)
{
    mRemapIndex = remapIndex;
    SetDrawnRemap(remapIndex);
}

void Vehicle::SetDrawnRemap(int remapIndex)
{
    mDrawnRemapIndex = remapIndex;
    mRemapClut = (mDrawnRemapIndex == NO_REMAP) ? NO_REMAP : (mCarInfo->mRemapsBaseIndex + mDrawnRemapIndex);
    SetSprite(mSpriteIndex, GetSpriteDeltas());
}
