#pragma once

#include "MissionFile.h"

// Creates and finds game objects for object lines of mission file
class MissionObjects final: public cxx::noncopyable
{
public:
    MissionObjects(MissionFile& missionFile);

    void Clear();

    // @returns null when car cannot be created
    Vehicle* CreateCar(MissionObjectLine& objectLine) { return CreateCar(objectLine, objectLine.mParams[0]); }
    Vehicle* CreateCar(MissionObjectLine& objectLine, int modelID);

    // Create bike with gang member
    // @returns null when bike cannot be created
    Vehicle* CreateBiker(MissionObjectLine& objectLine, int modelID);

    // Create model car with hidden driver, it stands on road and looks along its lane
    // @returns null when block is not road with one direction
    Vehicle* CreateModelCar(MissionObjectLine& objectLine);

    // Create driver for car without driver
    void CreateDriver(Vehicle* car);

    // Car drives as traffic, it gets driver when it has none
    void StartDriving(Vehicle* car);

    // @param position: Meters
    // @param objectType: Index of map object type
    // @param direction: Fix16 angle
    // @returns null when object cannot be created
    GameObject* CreateObject(MissionObjectLine& objectLine, const glm::vec3& position, int objectType, int direction);

    // Create explosion at wall of map block
    void ExplodeWall(Pedestrian* causer, const glm::ivec3& mapBlock, eBlockFace wall, bool hasFire, bool hasRubble);

    // @param remapID: Color index of mission file
    Pedestrian* CreatePedestrian(MissionObjectLine& objectLine, int remapID);

    // Some tasks have target object
    void SetPedestrianTask(Pedestrian* pedestrian, int task, const MissionObjectLine* targetLine);
    void SendPedestrian(const Pedestrian* pedestrian, const MissionObjectLine& placeLine);
    void SendPedestrianToCar(const Pedestrian* pedestrian, Vehicle* car, eCarSeat carSeat);

    // Mission line gets object that exists on map
    void SetObject(MissionObjectLine& objectLine, GameObject* object);

    // @param maxSpeed: Pixels per tick, optional
    void SendCar(Vehicle* car, const glm::ivec3& mapBlock, int maxSpeed = 0);
    void HuntPedestrian(Vehicle* car, Pedestrian* target);
    // Bikers hunt player that drives one of their bikes
    void UpdateBikers();
    // When player attacks one car of escort, guards hunt this player and other cars drive away
    void UpdateEscorts();
    // Create model car that hunts target and explodes near it
    void CreateHunter(MissionObjectLine& objectLine, Pedestrian* target);
    static void SetPedestrianWeapon(Pedestrian* pedestrian, int weaponID);
    static bool IsPedestrianTaskSupported(int task);
    static int GetPedestrianRemap(int remapID);

    // @returns null when object is not on map
    GameObject* GetObject(const MissionObjectLine* objectLine) const;

    // @returns position of object, or position of its line when object is not on map
    glm::vec3 GetPosition(const MissionObjectLine& objectLine) const;
    glm::ivec3 GetMapBlock(const MissionObjectLine& objectLine) const; // x, y and layer

    // @returns null when phone cannot ring any more
    Obstacle* GetPhone(const MissionObjectLine* objectLine) const;
    void StopPhones();

    // Object that is not created yet is not destroyed
    bool IsDestroyed(const MissionObjectLine& objectLine) const;

    // Car is not part of mission any more, it goes away like traffic
    static void ReleaseCar(Vehicle* car);

    // Remove car and its passengers, but not car of player
    void RemoveCar(Vehicle* car);

    // Remove objects of one mission, objects near players stay until next call
    void RemoveTemporaryObjects();

private:
    void ReleasePedestrian(Pedestrian* pedestrian);
    void RegisterObject(MissionObjectLine& objectLine, GameObject* object);
    void RemoveCarsAtPlace(const Vehicle* car);

private:
    MissionFile& mMissionFile;
    std::vector<VehicleHandle> mBikerBikes;
    int mBikersHuntTicks = 0; // time that player drives bike of bikers
};
