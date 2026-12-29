#pragma once

#include "GameDefs.h"
#include "SfxDefs.h"

// Police cars that patrol city, chase and arrest wanted players and close roads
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
        eOfficerTask_Guard, // stand at roadblock
    };

    // Police car with its driver, each patrol route has one and roadblocks add more
    struct PoliceUnit
    {
        std::vector<glm::ivec3> mRoute; // map blocks, empty for units of roadblocks
        int mRoutePoint = 0; // unit drives to this point
        VehicleHandle mCar;
        PedestrianHandle mOfficer;
        PedestrianHandle mTarget; // chased player character
        int mWantedLevel = 0; // of target
        bool mIsChasing = false; // unit is selected in current frame
        float mLastMoveTime = 0.0f; // of car
        eOfficerTask mTask = eOfficerTask_None; // of officer on foot
        int mRoadblock = -1; // guarded by unit
        GameObjectHandle mBarrier;
    };

    void CreatePatrol(PoliceUnit& unit);
    static bool CreateCar(PoliceUnit& unit, const glm::ivec3& mapBlock, cxx::angle_t heading);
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

    // Roads around junction ahead of player car are closed for some time when chase is near
    void UpdateRoadblocks();
    void CreateRoadblock(const HumanPlayer* player);
    void CloseRoad(int roadblock, const glm::ivec3& roadBlock, Pedestrian* target);
    void GuardRoadblock(PoliceUnit& unit);
    static int FindRoadblock(const glm::ivec3& lightBlock); // returns -1 when junction has none

    // Unit that lost its car or officer starts again when players do not see it
    void ReplaceLostUnit(PoliceUnit& unit);
    // @returns false when other pedestrian is in car, then car stays
    bool RemoveUnit(PoliceUnit& unit);
    static bool IsUnitLost(const PoliceUnit& unit);
    static bool IsUnitSeen(const PoliceUnit& unit);

private:
    std::vector<PoliceUnit> mUnits;
    std::vector<float> mRoadblockEndTimes; // roadblock goes away when players do not see it after this time
    float mNextVoiceTime = 0.0f;
};

extern PoliceManager gPolice;
