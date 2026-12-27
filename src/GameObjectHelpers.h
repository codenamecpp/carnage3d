#pragma once

#include "GameObject.h"
#include "Crate.h"
#include "Decoration.h"
#include "Explosion.h"
#include "Obstacle.h"
#include "Pedestrian.h"
#include "Powerup.h"
#include "Projectile.h"
#include "Vehicle.h"

//////////////////////////////////////////////////////////////////////////
// Safe cast base to derived game object class
//////////////////////////////////////////////////////////////////////////

template<typename TObject>
inline TObject* CastGameObject(GameObject* gameObject, eGameObjectClass objectClass)
{
    return (gameObject && (gameObject->mClassID == objectClass)) ? static_cast<TObject*>(gameObject) : nullptr;
}

inline Crate* ToCrate(GameObject* gameObject) { return CastGameObject<Crate>(gameObject, eGameObjectClass_Crate); }
inline Decoration* ToDecoration(GameObject* gameObject) { return CastGameObject<Decoration>(gameObject, eGameObjectClass_Decoration); }
inline Pedestrian* ToPedestrian(GameObject* gameObject) { return CastGameObject<Pedestrian>(gameObject, eGameObjectClass_Pedestrian); }
inline Explosion* ToExplosion(GameObject* gameObject) { return CastGameObject<Explosion>(gameObject, eGameObjectClass_Explosion); }
inline Obstacle* ToObstacle(GameObject* gameObject) { return CastGameObject<Obstacle>(gameObject, eGameObjectClass_Obstacle); }
inline Powerup* ToPowerup(GameObject* gameObject) { return CastGameObject<Powerup>(gameObject, eGameObjectClass_Powerup); }
inline Projectile* ToProjectile(GameObject* gameObject) { return CastGameObject<Projectile>(gameObject, eGameObjectClass_Projectile); }
inline Vehicle* ToVehicle(GameObject* gameObject) { return CastGameObject<Vehicle>(gameObject, eGameObjectClass_Car); }

//////////////////////////////////////////////////////////////////////////

inline bool IsSameClass(GameObject* gameObjectA, GameObject* gameObjectB, eGameObjectClass gameObjectsClass)
{
    if (gameObjectA && gameObjectB)
    {
        return (gameObjectA->mClassID == gameObjectB->mClassID) && 
            (gameObjectA->mClassID == gameObjectsClass);
    }
    return false;
}

//////////////////////////////////////////////////////////////////////////