#pragma once

#include "GameDefs.h"

// Police cars that patrol city
class PoliceManager final: public cxx::noncopyable
{
public:
    void EnterWorld();
    void ClearWorld();
    void UpdateFrame();

private:
    // Police car with its driver, each patrol route has one
    struct PoliceUnit
    {
        std::vector<glm::ivec3> mRoute; // map blocks
        int mRoutePoint = 0; // unit drives to this point
        VehicleHandle mCar;
        PedestrianHandle mOfficer;
    };

    void CreateCar(PoliceUnit& unit);
    // @returns true when unit gets new route
    bool UpdatePatrol(PoliceUnit& unit);

    // Unit that lost its car or driver starts again when players do not see it
    void ReplaceLostUnit(PoliceUnit& unit);
    // @returns false when other pedestrian is in car, then car stays
    bool RemoveUnit(PoliceUnit& unit);
    static bool IsUnitLost(const PoliceUnit& unit);

private:
    std::vector<PoliceUnit> mUnits;
};

extern PoliceManager gPolice;
