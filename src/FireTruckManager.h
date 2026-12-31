#pragma once

#include "ServiceCar.h"

// Fire trucks that drive from fire station to fires and put them out
class FireTruckManager final: public cxx::noncopyable
{
public:
    void ClearWorld();
    void UpdateFrame();

    // Fire truck drives to new fire when no other fire truck works near it
    void CallFireTruck(Decoration* fire);

    // Fire burns until fire truck puts it out
    bool IsFireTruckCalled(const Decoration* fire) const;

private:
    enum eFireTruckTask
    {
        eFireTruckTask_DriveToFire,
        eFireTruckTask_AimHose,
        eFireTruckTask_SprayWater,
        eFireTruckTask_ReturnHose,
        eFireTruckTask_DriveToStation,
    };

    struct FireTruck: public ServiceCar
    {
        GameObjectHandle mFire;
        glm::vec3 mFirePosition;
        eFireTruckTask mTask = eFireTruckTask_DriveToStation;
        float mWorkEndTime = 0.0f; // truck stops at this time, also on its way back
        float mSprayEndTime = 0.0f;
    };

    void SendFireTruck(Decoration* fire);
    bool IsFireTruckNecessary(const Decoration* fire) const;

    // @returns false when fire truck is not necessary any more
    static bool UpdateFireTruck(FireTruck& fireTruck);
    static bool IsPassingFire(const FireTruck& fireTruck); // near fire and next block is not nearer
    static void DriveToStation(FireTruck& fireTruck);
    static bool StartSpray(FireTruck& fireTruck); // returns false when water cannot reach fire
    static void PutOutFire(FireTruck& fireTruck);
    static void ReleaseFire(FireTruck& fireTruck);

private:
    std::vector<FireTruck> mFireTrucks;
    std::vector<GameObjectHandle> mNewFires;
};

extern FireTruckManager gFireTrucks;
