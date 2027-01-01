#pragma once

#include "GameDefs.h"

// defines manager that hold all game logic parameters
class GameParams
{
public:
    GameParams();

    // reset all rules to default values
    void SetToDefaults();

    // read scores, wanted points and shop prices from config file
    bool LoadScores();

public:
    // game - commons
    float mGamePlayerRespawnTime; // respawn time, seconds
    float mGameRailwaysDeathDelay; // how long pedestrian can stand on railways, seconds
    int mGameRailwaysCarDamage; // per game tick
    float mGameScoreComboTime; // max time between score events of same kind to continue combo, seconds
    float mGameGroundSearchHeight; // ground search starts this much above object, meters

    // pedestrians
    float mPedestrianBoundsSphereRadius; // bounding sphere radius, meters
    float mPedestrianTurnSpeed; // degrees per second
    float mPedestrianTurnSpeedSlideOnCar; // degrees per second
    float mPedestrianSlideOnCarSpeed; // meters per second
    float mPedestrianSlideUnderCarSpeed; // meters per second
    float mPedestrianWalkSpeed; // meters per second
    float mPedestrianRunSpeed; // meters per second
    float mPedestrianSpeedUpRunSpeed; // meters per second
    float mPedestrianBumpRunSpeed; // speed of human character after bump into pedestrian, meters per second
    float mPedestrianSpeedUpTime; // seconds
    float mPedestrianKnockedDownTime; // pedestrian lies on floor after fall, seconds
    float mPedestrianFallDeathHeight; // pedestrian dies when drop height is more than this, meters
    float mPedestrianFallMaxDistance; // pedestrian dies in air after this falling distance, meters
    float mPedestrianFallStartHeight; // pedestrian falls only when ground is lower than this, meters
    float mPedestrianStepHeight; // pedestrian steps onto ground that is not higher than this, meters
    float mPedestrianStepBlockSpeed; // pedestrian at this speed or slower cannot go into higher ground, meters per second
    float mPedestrianFallSpeed; // constant, meters per second
    float mPedestrianFallMoveSpeed; // forward speed while falling, meters per second
    float mPedestrianEnterTrainMaxTime; // walk to or from train stops after this time, seconds
    float mPedestrianDrowningTime; // player only, other pedestrians drown at once, seconds
    float mPedestrianBurnDuration; // time while pedestrian can live while burning, seconds
    int mPedestrianMaxArmor; // max armor points

    // traffic - common params
    int mTrafficOffscreenTicks; // ticks outside all player views before an object is off-screen
    float mTrafficMapEdgeDistance; // an object at this distance from the map edge or nearer is off-screen, meters
    int mTrafficGenHareKrishnasPedsInterval; // number of traffic pedestrians to generate before next hare krishnas group
    int mTrafficHareKrishnasGroupSize; // number of pedestrians in hare krishnas group

    // traffic - pedestrians
    int mTrafficGenMaxPeds; // max number of traffic pedestrians on the map
    int mTrafficGenPedsViewDistance; // a new pedestrian is this far outside all player views, pixels
    int mTrafficGenPedsMinOffset; // position of a new pedestrian from block corner, pixels
    int mTrafficGenPedsMaxOffset;
    int mTrafficPedsBodyOffscreenTicks; // a dead pedestrian goes away after more ticks off-screen
    int mTrafficPedsPanicOffscreenTicks; // a pedestrian in panic walks again after these ticks off-screen

    // traffic - cars
    int mTrafficGenMaxCars; // max number of traffic cars near player view, less when player is wanted
    int mTrafficGenCarsCountDistance; // traffic cars at this distance from player view or nearer are counted, pixels
    int mTrafficGenCarsViewDistance; // a new car is this far outside player view, pixels
    int mTrafficGenCarsMaxShortLength; // a longer car needs road on all sides of its block, pixels
    int mTrafficGenCarsClearance; // free space around a new car, pixels
    int mTrafficCarsPoolSize; // max number of traffic cars on the map, then a new car replaces a free car
    int mTrafficCarsOffscreenTicks; // a car far from all player views stops, and goes away after these ticks to free the road

    // vehicles
    float mCarBurnDuration; // time before flame will go out by itself, seconds
    float mCarSpeedPassengerCanEnter; // passenger can enter or exit vehicle only if speed is low
    float mCarSpeedPlayerCanExit;
    float mCarExplosionChainDelayTime; // delay before car explode, seconds
    float mCarFallSpeed; // constant, meters per second
    float mCarFallStartHeight; // vehicle falls only when ground is lower than this, meters
    float mCarFallHoldHeight; // vehicle in air lands or stays on ledge when ground is closer than this, meters
    float mCarWallRestitution; // part of speed towards wall that vehicle keeps after hit
    float mCarWallStopSpeed; // part of speed that vehicle keeps on each game tick when it drives into wall or car
    float mCarMinImpactSpeed; // slower hits do not bounce and do not damage, meters per second
    float mCarRestSpeed; // car is at rest when it moves slower than this on each axis, meters per second
    int mCarSkidMarksMaxCount; // max skid marks on map, 0 for no limit
    float mCarAlarmDuration; // time before alarm or siren stops when player is in car, seconds
    int mCarBulletWreckDamage; // shooting a car at this or above damage wrecks it
    // vehicles misc
    float mTankTurretRotationSpeed; // degrees per second
    float mTankGunReloadTime; // seconds
    float mTankShellMinSpeed; // speed of shell when it leaves gun, meters per second
    float mTankShellExtraSpeed; // shell leaves gun faster than tank by this speed, meters per second
    float mFireHoseRotationSpeed; // degrees per second
    float mCarHeightSlideUnderThreshold; // peds slide under cars taller than this height, jump over lower ones, meters
    float mHelicopterClimbSpeed; // helicopter goes up or down at this speed, meters per second
    float mHelicopterMaxHeight; // helicopter cannot go higher, it is above roofs of all buildings, meters

    // ai
    float mAiScareDistance; // half size of box around danger where pedestrians are scared, meters

    // hud
    float mHudCarNameShowDuration; // how long show car name on screen, seconds
    float mHudDistrictNameShowDuration; // how long show district name on screen, seconds

    // collision
    float mObjectsCollisionHeight; // objects collide and searches find them when heights differ by less than this, meters
    float mSparksOnCarsContactThreshold; // how strong should the collision be for sparks to appear

    // scores, wanted points and prices come from config file
    int mBonusScoreForGouranga = 0; // base score points for killing Hare Krishnas group
    int mScoreForEvent[eScoreEvent_COUNT] {}; // events in a row give more
    int mScoreLossForKillFriend = 0; // friend of player in mission
    int mScoreForShootCar = 0; // bullet or flame hits car
    int mScoreForShootDamagedCar = 0; // bullet hits car at or above mCarBulletWreckDamage
    int mScoreForRocketHitTank = 0; // rocket hits tank but does not destroy it
    int mScoreForCrashCar = 0;
    int mCrashScoreMinSpeed; // slower crash gives no score and no wanted points, pixels per tick

    int mMaxWantedPoints = 0;
    int mWantedPointsForCrime[eCrime_COUNT] {};
    int mWantedPointsForRobBank = 0; // more points for bank robbery command of mission script

    // respray shops
    int mResprayMinCost = 0; // no damage and no wanted level
    int mResprayWantedCost = 0; // first wanted level, each next level doubles it
    int mBombShopCost = 0;
    float mCarBombTime; // from start of timer to explosion, seconds
    int mCarBombMinDamage; // damage bomb explodes when car has more damage

    // mission doors, distances are in blocks
    int mDoorRadius;
    int mSpecificDoorRadius;
    int mBarrierRadius;
    int mDoorInsideDistance; // door does not close while player is behind it
    int mDoorFrameTicks;

};

extern GameParams gGameParams;
