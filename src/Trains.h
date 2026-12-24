#pragma once

#include "GameDefs.h"

// Trains that drive on railway tracks and stop at stations
class TrainsManager final: public cxx::noncopyable
{
public:
    void EnterWorld();
    void ClearWorld();
    void UpdateFrame();

private:
    static const int CarriagesCount = 4;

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
        eTrainState_WaitAtStation,
        eTrainState_WaitForNextStation,
        eTrainState_Accelerate, // then drive at max speed
        eTrainState_Brake,
    };

    struct TrainCarriage
    {
        Decoration* mBody = nullptr;
        Decoration* mFrontWheels = nullptr;
        Decoration* mRearWheels = nullptr;
    };

    struct Train
    {
        eTrainState mState = eTrainState_WaitForNextStation;
        int mTrackIndex = 0;
        int mStationIndex = 0; // station where train is or where it drives
        int mWaitTicks = 0;
        int mSpeed = 0; // pixels per 10 ticks
        int mDistance = 0; // from start of track to front wheels, pixels
        int mMoveDistance = 0; // in last tick, pixels
        TrainCarriage mCarriages[CarriagesCount];
    };

    // Add track with its stations and trains
    void AddTrack(std::vector<TrackBlock> blocks);
    void AddTrain(int trackIndex, int stationIndex, int distance);
    void UpdateTrain(Train& train);
    void PlaceCarriages(const Train& train);

    // @param distance: From start of track, pixels, can be negative
    // @param direction: Output direction of track
    static glm::vec3 GetTrackPosition(const Track& track, float distance, glm::vec2& direction);

private:
    std::vector<Track> mTracks;
    std::vector<Train> mTrains;
    GameTicksCounter mTicks;
};

extern TrainsManager gTrains;
