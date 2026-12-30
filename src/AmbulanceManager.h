#pragma once

#include "ServiceCar.h"

// Ambulances that drive from hospital to dead pedestrians, medics bring them back to life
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
        eAmbulanceTask_OpenDoors,
        eAmbulanceTask_GetOut,
        eAmbulanceTask_WalkToBody,
        eAmbulanceTask_ReviveBody,
        eAmbulanceTask_WalkToCar,
        eAmbulanceTask_GetIn,
        eAmbulanceTask_CloseDoors,
        eAmbulanceTask_DriveToHospital,
    };

    struct Ambulance: public ServiceCar
    {
        PedestrianHandle mMedic; // on foot
        PedestrianHandle mBodies[MaxBodies];
        int mBodiesCount = 0;
        glm::vec3 mLastBodyPosition; // where last body was added, it can be gone or alive again
        int mBodyIndex = 0; // ambulance drives to this one
        eAmbulanceTask mTask = eAmbulanceTask_DriveToBody;
        float mTaskStartTime = 0.0f; // of medic and door tasks
    };

    void CallAmbulances();
    // @returns false when ambulance cannot go to body now
    bool CallAmbulance(Pedestrian* body);
    bool CreateAmbulance(Pedestrian* body);
    static bool IsAmbulanceNecessary(const Pedestrian* pedestrian);
    static void AddBody(Ambulance& ambulance, Pedestrian* body);

    // @returns false when ambulance is not necessary any more
    static bool UpdateAmbulance(Ambulance& ambulance);
    static void UpdateMedic(Ambulance& ambulance, Pedestrian* body);
    static void SetTask(Ambulance& ambulance, eAmbulanceTask task);
    // @returns true when doors stop
    static bool MoveDoors(Ambulance& ambulance, bool isOpening);
    static void CreateMedic(Ambulance& ambulance);
    static void SendMedic(Ambulance& ambulance, eAmbulanceTask task);
    static void RemoveMedic(Ambulance& ambulance);
    static void DriveToBody(Ambulance& ambulance);
    static void DriveToHospital(Ambulance& ambulance);
    static void FinishBody(Ambulance& ambulance); // and go to next one
    static void ReleaseMedic(Ambulance& ambulance);

private:
    std::vector<Ambulance> mAmbulances;
    float mNextCallTime = 0.0f;
};

extern AmbulanceManager gAmbulances;
