#pragma once

#include "ServiceCar.h"

// Ambulances that drive from hospital to dead pedestrians
class AmbulanceManager final: public cxx::noncopyable
{
public:
    void ClearWorld();
    void UpdateFrame();

private:
    static const int MaxBodies = 10; // of one ambulance

    enum eAmbulanceTask
    {
        eAmbulanceTask_DriveToBody,
        eAmbulanceTask_CollectBody,
        eAmbulanceTask_DriveToHospital,
    };

    struct Ambulance: public ServiceCar
    {
        PedestrianHandle mBodies[MaxBodies];
        int mBodiesCount = 0;
        int mBodyIndex = 0; // ambulance drives to this one
        eAmbulanceTask mTask = eAmbulanceTask_DriveToBody;
    };

    void CallAmbulances();
    // @returns false when ambulance cannot go to body now
    bool CallAmbulance(Pedestrian* body);
    bool CreateAmbulance(Pedestrian* body);
    static bool IsAmbulanceNecessary(const Pedestrian* pedestrian);

    // @returns false when ambulance is not necessary any more
    static bool UpdateAmbulance(Ambulance& ambulance);
    static void DriveToBody(Ambulance& ambulance);
    static void DriveToHospital(Ambulance& ambulance);
    static void FinishBody(Ambulance& ambulance); // and go to next one

private:
    std::vector<Ambulance> mAmbulances;
    float mNextCallTime = 0.0f;
};

extern AmbulanceManager gAmbulances;
