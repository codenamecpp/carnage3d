#pragma once

#include "MissionFile.h"

class Decoration;
class HumanPlayer;

// Crane that buys a car goes through states from MoveToCar to StoreCar in this order
enum eMissionCraneState
{
    eMissionCraneState_Idle,
    eMissionCraneState_MoveToCar,
    eMissionCraneState_LiftCar,
    eMissionCraneState_CarryCar,
    eMissionCraneState_LowerCar,
    eMissionCraneState_LeaveCar,
    eMissionCraneState_StoreCar,
    eMissionCraneState_Return, // crane has lost its car
    eMissionCraneState_Full,
};

// Dock crane that buys cars and puts them on ship
class MissionCrane
{
public:
    // @param priceIndex: Each crane has its own car prices
    MissionCrane(const MissionObjectLine& objectLine, int priceIndex);

    void UpdateTick();
    // @returns false when crane does not want this car
    bool TakeCar(HumanPlayer* player, Vehicle* car);
    void PayForCar();
    // Give list of cars that mission wants, crane does not pay for them
    // @param reward: Points for first car after end of list
    // @returns true when all cars of list are here
    bool WaitForDemand(const MissionObjectLine& demandLine, int reward);

public:
    const MissionObjectLine* mObjectLine;
    eMissionCraneState mState = eMissionCraneState_Idle;

private:
    // Crane goes back when it cannot take its car
    void CheckCar();
    void UpdateSound();
    // @returns null when car is good
    const char* GetRefuseTextID(const Vehicle* car) const;
    // Other car stands at place for stored cars
    bool IsBlocked() const;
    bool IsCarAtPlace() const;
    bool IsCarInDemand(const Vehicle* car) const;
    void AddCarToDemand();
    // @param distance: Blocks from crane to place for car
    // @param height: Pixels above crane
    glm::vec3 GetPosition(int distance, int height) const;
    glm::ivec2 GetMapBlock() const { return Convert::PixelsToMapUnits(glm::ivec2(mObjectLine->mPosition)); }

    // Move object one pixel on each axis
    // @returns true when object is at target
    static bool MoveObject(GameObject* object, const glm::vec3& target);
    // Turn car too
    bool MoveCar(const glm::vec3& target);
    void StoreCar();
    void ReleaseCar();
    void RemoveStoredCars();

private:
    static const int MaxStoredCars = 6;

    int mPriceIndex;
    Decoration* mArm;
    HumanPlayer* mPlayer = nullptr; // gets money for car
    VehicleHandle mCar;
    VehicleHandle mStoredCars[MaxStoredCars];
    int mStoredCarsCount = 0;

    const MissionObjectLine* mDemandLine = nullptr; // optional
    int mDemandCarsCount = 0;
    int mDemandReward = 0;
};
