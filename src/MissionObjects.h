#pragma once

#include "MissionFile.h"

// Creates and finds game objects for object lines of mission file
class MissionObjects final: public cxx::noncopyable
{
public:
    // @returns null when car cannot be created
    Vehicle* CreateCar(MissionObjectLine& objectLine);

    // @returns null when object is not on map
    GameObject* GetObject(const MissionObjectLine* objectLine) const;

    // @returns position of object, or position of its line when object is not on map
    glm::vec3 GetPosition(const MissionObjectLine& objectLine) const;

    // Object that is not created yet is not destroyed
    bool IsDestroyed(const MissionObjectLine& objectLine) const;

    // Car is not part of mission any more, it goes away like traffic
    void ReleaseCar(Vehicle* car);

    // Remove car and its passengers, but not car of player
    void RemoveCar(Vehicle* car);

    // Remove objects of one mission, objects near players stay until next call
    void RemoveTemporaryObjects();

private:
    void RemoveCarsAtPlace(const Vehicle* car);
};
