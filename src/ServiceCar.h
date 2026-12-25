#pragma once

#include "PedestrianInfo.h"

class AiCharacterController;

// Emergency car that drives from its base to some place and back, for example ambulance
class ServiceCar
{
public:
    // Create car with driver on base that is nearest to position
    // @returns false when there is no base or other car is there
    bool Create(eAccidentServise service, eVehicleModel carModel, ePedestrianType driverType, const glm::vec3& position);

    // Drive with emergency lights
    void DriveTo(const glm::vec3& position);
    void DriveHome();

    // Car is removed on base when player does not see it, @returns false when car is removed
    bool UpdateDriveHome();

    // Car stopped near object or cannot drive further
    bool IsArrived(const GameObject* object) const;

    // Car is wrecked or driver is not in it
    bool IsLost() const;

    // Car and driver become usual traffic
    void Release();

    AiCharacterController* GetDriverController() const;

public:
    VehicleHandle mCar;
    PedestrianHandle mDriver;

private:
    void DriveToBlockAt(const glm::vec3& position);

private:
    eAccidentServise mService = eAccidentServise_Hospital;
};
