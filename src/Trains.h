#pragma once

#include "GameDefs.h"

// Trains that drive on railway tracks and stop at stations
class TrainsManager final: public cxx::noncopyable
{
public:
    void EnterWorld();
    void ClearWorld();
    void UpdateFrame();

    // Pedestrian gets on stopped train that is near
    // @returns false if there is no such train
    bool EnterTrain(Pedestrian* pedestrian);
    // Pedestrian gets off stopped train when there is platform
    void LeaveTrain(Pedestrian* pedestrian);

    // Shoot key starts or stops driving, run and walk keys change speed
    void ControlTrain(Pedestrian* passenger, eInputAction action);
    // Train stops, then drives as usual
    void StopDriving(Pedestrian* driver);

    // @returns -1 when pedestrian is not on train
    int GetTrainID(const Pedestrian* passenger);
    void WreckTrain(int trainID);
    bool IsAnyTrainWrecked() const; // since level start

    // Whether pedestrian looks at carriage that is in its way
    bool IsTrainAhead(const Pedestrian* pedestrian) const;

    Decoration* GetFirstCarriage(const Decoration* carriage); // of same train
    bool IsTrainStopped(const Decoration* carriage);
    int GetTrainSpeed(const Decoration* carriage); // pixels per tick

    // Rails of trains have electricity, rails of trams do not
    // @param position: Current position on map, meters
    bool IsElectricRailway(const glm::vec3& position) const;

private:
    static const int CarriagesCount = 4;
    static const int DoorsCount = 2; // right and left

    struct TrackBlock
    {
        glm::ivec3 mBlock;
        glm::ivec2 mDirection; // from previous block
    };

    // Straight block or turn, turn is quarter of circle
    struct TrackPart
    {
        glm::vec2 mPosition; // start, map units
        glm::vec2 mDirection; // at start
        glm::vec2 mTurnDirection; // at end of turn
        float mTurnRadius = 0.0f; // map units, zero for straight block
        float mStartHeight = 0.0f; // map units
        float mEndHeight = 0.0f; // map units
        int mDistance = 0; // from start of track, pixels
        int mLength = 0; // pixels
    };

    struct TrainStation
    {
        int mDistance = 0; // from start of track, pixels
        int mTrainsCount = 0; // trains that are at station or drive to it
    };

    // Closed loop that starts at station
    struct Track
    {
        std::vector<TrackPart> mParts;
        std::vector<TrainStation> mStations;
        int mLength = 0; // pixels
    };

    enum eTrainState
    {
        eTrainState_OpenDoors,
        eTrainState_PassengersExit,
        eTrainState_WaitAtStation,
        eTrainState_CloseDoors,
        eTrainState_WaitForNextStation,
        eTrainState_WaitForDriver,
        eTrainState_Accelerate, // then drive at max speed
        eTrainState_Brake,
    };

    struct TrainCarriage
    {
        Decoration* mBody = nullptr;
        Decoration* mFrontWheels = nullptr;
        Decoration* mRearWheels = nullptr;
        Decoration* mDoors[DoorsCount] {};
        bool mHasPlatform[DoorsCount] {}; // at side of door
        int mHitsToWreck = 10; // hits of juggernauts and wrecked carriages
    };

    struct Train
    {
        int mTrainID = 0;
        eTrainState mState = eTrainState_WaitForNextStation;
        Pedestrian* mDriver = nullptr; // null when train drives itself
        int mTrackIndex = 0;
        int mStationIndex = 0; // station where train is or where it drives, negative after player drives it
        int mWaitTicks = 0;
        int mDoorsFrame = 0;
        int mPassengersCount = 0; // that still get off at this station
        int mPassengerDelay = 0; // carriages until next passenger
        int mSpeed = 0; // pixels per 10 ticks
        bool mIsReversed = false;
        bool mIsWrecked = false;
        int mDistance = 0; // from start of track to front wheels, pixels
        int mExitCarriage = 0; // where player gets off
        int mMotorCarriage = 0; // where motor sound is, first or last
        int mMoveDistance = 0; // in last tick, pixels, negative when reversed
        TrainCarriage mCarriages[CarriagesCount];
    };

    // Add track with its stations and trains
    void AddTrack(std::vector<TrackBlock> blocks);
    void AddTrain(int trackIndex, int stationIndex, int distance, const glm::ivec2& direction);
    void UpdateTrain(Train& train);
    void FindPlatforms(Train& train);
    void MoveDoors(Train& train, int frame);
    // Move doors one frame
    // @returns true when doors are closed
    bool CloseDoors(Train& train);
    void PlayDoorsSound(const Train& train);
    void UpdateMotorSound(const Train& train);
    void PassengersExit(Train& train);
    void PlaceCarriages(const Train& train);
    // Hit cars and objects near wheels, stopped train only blocks cars
    void HitObjects(Train& train);
    void HitCar(Train& train, TrainCarriage& carriage, Vehicle* car, const glm::vec2& hitPoint);
    void HitOtherTrains(Train& train);
    // Carriages become cars that explode
    void DestroyTrain(Train& train);
    Train* FindTrain(const Decoration* carriage);
    void BindToStation(Train& train, Track& track);
    // Get last station that train has passed
    static int FindLastStation(const Track& track, int distance);

    // @param distance: From start of track, pixels, can be negative
    // @param direction: Output direction of track
    static glm::vec3 GetTrackPosition(const Track& track, float distance, glm::vec2& direction);

private:
    std::vector<Track> mTracks;
    std::vector<Train> mTrains;
    bool mHasDestroyedTrain = false;
    std::vector<glm::ivec3> mElectricBlocks; // of tracks with trains
    GameTicksCounter mTicks;
};

extern TrainsManager gTrains;
