#pragma once

#include "GameDefs.h"
#include "SfxDefs.h"

// Police cars that patrol city, chase and arrest wanted players
class PoliceManager final: public cxx::noncopyable
{
public:
    void EnterWorld();
    void ClearWorld();
    void UpdateFrame();

    // @param voiceIndex: First of variants
    void PlayVoice(Pedestrian* officer, SfxSampleIndex voiceIndex);

private:
    enum eOfficerTask
    {
        eOfficerTask_None, // in car
        eOfficerTask_Arrest,
        eOfficerTask_ArmedArrest, // shoot at target on foot on the way to it
        eOfficerTask_ShootCar, // stand and shoot
    };

    // Police car with its driver, each patrol route has one
    struct PoliceUnit
    {
        std::vector<glm::ivec3> mRoute; // map blocks
        int mRoutePoint = 0; // unit drives to this point
        VehicleHandle mCar;
        PedestrianHandle mOfficer;
        PedestrianHandle mTarget; // chased player character
        int mWantedLevel = 0; // of target
        bool mIsChasing = false; // unit is selected in current frame
        float mLastMoveTime = 0.0f; // of car
        eOfficerTask mTask = eOfficerTask_None; // of officer on foot
    };

    void CreateCar(PoliceUnit& unit);
    // @returns true when unit gets new route
    bool UpdatePatrol(PoliceUnit& unit);

    // Nearest units chase wanted players, their number is wanted level
    void UpdateChases();
    PoliceUnit* FindNearestFreeUnit(const glm::vec2& position);
    void Chase(PoliceUnit& unit, Pedestrian* target, int wantedLevel);
    void StopChase(PoliceUnit& unit);
    void ReturnToCar(PoliceUnit& unit);
    static void SetOfficerTask(PoliceUnit& unit, eOfficerTask task);
    static eOfficerTask GetNextTask(const PoliceUnit& unit);
    static bool IsTargetInReach(const PoliceUnit& unit);
    static bool IsTargetGone(const PoliceUnit& unit); // officer on foot goes back to car
    static int GetTargetDistance(const PoliceUnit& unit); // blocks

    // Unit that lost its car or officer starts again when players do not see it
    void ReplaceLostUnit(PoliceUnit& unit);
    // @returns false when other pedestrian is in car, then car stays
    bool RemoveUnit(PoliceUnit& unit);
    static bool IsUnitLost(const PoliceUnit& unit);

private:
    std::vector<PoliceUnit> mUnits;
    float mNextVoiceTime = 0.0f;
};

extern PoliceManager gPolice;
