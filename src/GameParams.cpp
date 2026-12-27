#include "stdafx.h"
#include "GameParams.h"

GameParams gGameParams;

GameParams::GameParams()
{
    SetToDefaults();
}

void GameParams::SetToDefaults()
{
    // todo: move to config

    // game - commons
    mGamePlayerRespawnTime = 6.0f;
    mGameRailwaysDeathDelay = 0.9f;
    mGameRailwaysCarDamage = 5;
    mGameScoreComboTime = 0.56f;
    mGameGroundSearchHeight = Convert::PixelsToMeters(32);

    // pedestrians
    mPedestrianBoundsSphereRadius = Convert::MapUnitsToMeters(0.10f);
    mPedestrianTurnSpeed = 260.0f;
    mPedestrianTurnSpeedSlideOnCar = 120.0f;
    mPedestrianSlideOnCarSpeed = Convert::PixelsPerTickToMetersPerSecond(4.0f);
    mPedestrianSlideUnderCarSpeed = Convert::PixelsPerTickToMetersPerSecond(1.0f);
    mPedestrianWalkSpeed = Convert::MapUnitsToMeters(0.5f);
    mPedestrianRunSpeed = Convert::MapUnitsToMeters(1.5f);
    mPedestrianSpeedUpRunSpeed = Convert::PixelsPerTickToMetersPerSecond(6.0f);
    mPedestrianBumpRunSpeed = Convert::PixelsPerTickToMetersPerSecond(2.0f);
    mPedestrianSpeedUpTime = 16.07f;
    mPedestrianKnockedDownTime = 3.0f;
    mPedestrianFallDeathHeight = Convert::PixelsToMeters(114); // 49 ticks of fall and 16 px to ground
    mPedestrianFallMaxDistance = Convert::PixelsToMeters(100); // 50 ticks of fall, 2 health each
    mPedestrianFallStartHeight = Convert::PixelsToMeters(16);
    mPedestrianStepHeight = Convert::PixelsToMeters(16);
    mPedestrianStepBlockSpeed = Convert::PixelsPerTickToMetersPerSecond(3.0f);
    mPedestrianFallSpeed = Convert::PixelsPerTickToMetersPerSecond(2.0f);
    mPedestrianFallMoveSpeed = Convert::PixelsPerTickToMetersPerSecond(1.0f);
    mPedestrianEnterTrainMaxTime = 4.0f;
    mPedestrianDrowningTime = 1.46f;
    mPedestrianBurnDuration = 4.0f;
    mPedestrianMaxArmor = 3;
    // traffic - common
    mTrafficOffscreenTicks = 30;
    mTrafficMapEdgeDistance = Convert::PixelsToMeters(16);
    mTrafficGenHareKrishnasPedsInterval = 100;
    mTrafficHareKrishnasGroupSize = 7;
    // traffic - pedestrians
    mTrafficGenMaxPeds = 20;
    mTrafficGenPedsChance = 50;
    mTrafficGenPedsMaxDistance = 2;
    mTrafficGenPedsCooldownTime = 1.5f;
    mTrafficPedsBodyOffscreenTicks = 1000;
    mTrafficPedsPanicOffscreenTicks = 501;
    // traffic - cars
    mTrafficGenMaxCars = 12;
    mTrafficGenCarsChance = 65;
    mTrafficGenCarsMaxDistance = 4;
    mTrafficGenCarsCooldownTime = 3.0f;
    mTrafficGenCarsClearance = 4;
    mTrafficCarsPoolSize = 100;
    mTrafficCarsOffscreenTicks = 116;
    // vehicles
    mCarBurnDuration = 17.5f;
    mCarSpeedPassengerCanEnter = Convert::PixelsPerTickToMetersPerSecond(8.0f);
    mCarSpeedPlayerCanExit = Convert::PixelsPerTickToMetersPerSecond(5.0f);
    mCarExplosionChainDelayTime = 0.43f; // 10 ticks
    mCarFallSpeed = Convert::PixelsPerTickToMetersPerSecond(8.0f);
    mCarFallStartHeight = Convert::PixelsToMeters(32);
    mCarFallHoldHeight = Convert::PixelsToMeters(16);
    mCarWallRestitution = 0.625f;
    mCarMinImpactSpeed = Convert::PixelsPerTickToMetersPerSecond(1.0f);
    mCarRestSpeed = Convert::PixelsPerTickToMetersPerSecond(0.1f);
    mCarSkidMarksMaxCount = 0; // original game has 200
    mCarAlarmDuration = 12.9f;
    mCarBulletWreckDamage = 75;
    mTankTurretRotationSpeed = 262.5f;
    mTankGunReloadTime = 16 / GTA_TICKS_PER_SECOND;
    mTankShellMinSpeed = Convert::PixelsPerTickToMetersPerSecond(4.0f);
    mTankShellExtraSpeed = Convert::PixelsPerTickToMetersPerSecond(2.0f);
    mFireHoseRotationSpeed = 120.0f;
    mCarHeightSlideUnderThreshold = Convert::PixelsToMeters(20);
    mHelicopterClimbSpeed = Convert::PixelsPerTickToMetersPerSecond(2);
    mHelicopterMaxHeight = Convert::MapUnitsToMeters(MAP_LAYERS_COUNT) + Convert::PixelsToMeters(32);
    // ai
    mAiScareDistance = Convert::PixelsToMeters(64);
    // hud
    mHudCarNameShowDuration = 45 / GTA_TICKS_PER_SECOND;
    mHudDistrictNameShowDuration = 45 / GTA_TICKS_PER_SECOND;
    // collision
    mObjectsCollisionHeight = Convert::PixelsToMeters(32);
    mSparksOnCarsContactThreshold = 60.0f;
    // scores
    mBonusScoreForGouranga = 12300;
    mScoreForEvent[eScoreEvent_KillPedestrian] = 100;
    mScoreForEvent[eScoreEvent_KillPolice] = 1000;
    mScoreForEvent[eScoreEvent_KillHareKrishna] = 100;
    mScoreForEvent[eScoreEvent_KillPlayer] = 10000;
    mScoreForEvent[eScoreEvent_KillMissionEnemy] = 5000;
    mScoreForEvent[eScoreEvent_KillMissionCarShooter] = 500;
    mScoreForEvent[eScoreEvent_DestroyCar] = 100;
    mScoreForEvent[eScoreEvent_DestroyPoliceCar] = 300;
    mScoreForEvent[eScoreEvent_DestroyAmbulance] = 300;
    mScoreForEvent[eScoreEvent_DestroyFireTruck] = 300;
    mScoreForEvent[eScoreEvent_StealCar] = 100;
    mScoreForEvent[eScoreEvent_StealBike] = 100;
    mScoreForEvent[eScoreEvent_StealBus] = 50;
    mScoreForEvent[eScoreEvent_StealCoach] = 100;
    mScoreForEvent[eScoreEvent_StealLimousine] = 250;
    mScoreForEvent[eScoreEvent_StealPoliceCar] = 250;
    mScoreForEvent[eScoreEvent_StealAmbulance] = 200;
    mScoreForEvent[eScoreEvent_StealFireTruck] = 150;
    mScoreLossForKillFriend = 10000;
    mScoreForShootCar = 10;
    mScoreForShootDamagedCar = 150;
    mScoreForRocketHitTank = 100;
    mScoreForCrashCar = 10;
    mCrashScoreMinSpeed = 12;
    mCrashScoreMinReverseSpeed = 6;
    mMaxWantedPoints = 2000;
    mWantedPointsForCrime[eCrime_CrashCar] = 2;
    mWantedPointsForCrime[eCrime_RunOverPedestrian] = 50;
    mWantedPointsForCrime[eCrime_StealTrain] = 10;
    mWantedPointsForCrime[eCrime_StealCar] = 15;
    mWantedPointsForCrime[eCrime_HitCar] = 1;
    mWantedPointsForCrime[eCrime_KillPedestrian] = 100;
    mWantedPointsForCrime[eCrime_RobBank] = 100;
    mWantedPointsForRobBank = 1000;
    mResprayMinCost = 500;
    mResprayWantedCost = 1000;
    mBombShopCost = 5000;
    mCarBombTime = 5.36f; // 125 ticks
    mCarBombMinDamage = 10;
    mDoorRadius = 2;
    mSpecificDoorRadius = 3;
    mBarrierRadius = 1;
    mDoorInsideDistance = 3;
    mDoorFrameTicks = 15;
}