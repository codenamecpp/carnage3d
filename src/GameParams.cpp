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
    mTrafficGenMaxPeds = 200;
    mTrafficGenPedsViewDistance = 64;
    mTrafficGenPedsMinOffset = 16;
    mTrafficGenPedsMaxOffset = 48;
    mTrafficPedsBodyOffscreenTicks = 1000;
    mTrafficPedsPanicOffscreenTicks = 501;
    // traffic - cars
    mTrafficGenMaxCars = 7;
    mTrafficGenCarsCountDistance = 320;
    mTrafficGenCarsViewDistance = 64;
    mTrafficGenCarsMaxShortLength = 64;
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
    mCrashScoreMinSpeed = 12;
    mCrashScoreMinReverseSpeed = 6;
    mCarBombTime = 5.36f; // 125 ticks
    mCarBombMinDamage = 10;
    mDoorRadius = 2;
    mSpecificDoorRadius = 3;
    mBarrierRadius = 1;
    mDoorInsideDistance = 3;
    mDoorFrameTicks = 15;
}
template<typename TEnum>
static void ReadEnumValues(cxx::json_node_object configNode, int* outputValues)
{
    for (const enum_string_elem<TEnum>& currElement: enum_strings<TEnum>::mEnumValueStrings)
    {
        if (!cxx::json_get_attribute(configNode, currElement.mEnumString, outputValues[currElement.mEnumValue]))
        {
            gConsole.LogMessage(eLogMessage_Warning, "No points for '%s' in scores config", currElement.mEnumString);
        }
    }
}

bool GameParams::LoadScores()
{
    cxx::json_document configDocument;
    if (!gFiles.ReadConfig("entities/scores.json", configDocument))
        return false;

    cxx::json_node_object rootNode = configDocument.get_root_node();

    cxx::json_node_object scoresNode = rootNode["scores"];
    ReadEnumValues<eScoreEvent>(scoresNode, mScoreForEvent);
    cxx::json_get_attribute(scoresNode, "gouranga", mBonusScoreForGouranga);
    cxx::json_get_attribute(scoresNode, "shoot_car", mScoreForShootCar);
    cxx::json_get_attribute(scoresNode, "shoot_damaged_car", mScoreForShootDamagedCar);
    cxx::json_get_attribute(scoresNode, "rocket_hit_tank", mScoreForRocketHitTank);
    cxx::json_get_attribute(scoresNode, "crash_car", mScoreForCrashCar);
    cxx::json_get_attribute(scoresNode, "kill_friend_loss", mScoreLossForKillFriend);

    cxx::json_node_object wantedPointsNode = rootNode["wanted_points"];
    ReadEnumValues<eCrime>(wantedPointsNode, mWantedPointsForCrime);
    cxx::json_get_attribute(wantedPointsNode, "rob_bank_mission", mWantedPointsForRobBank);
    cxx::json_get_attribute(wantedPointsNode, "max", mMaxWantedPoints);

    cxx::json_node_object pricesNode = rootNode["shop_prices"];
    cxx::json_get_attribute(pricesNode, "respray_min", mResprayMinCost);
    cxx::json_get_attribute(pricesNode, "respray_wanted_level", mResprayWantedCost);
    cxx::json_get_attribute(pricesNode, "bomb", mBombShopCost);
    return true;
}