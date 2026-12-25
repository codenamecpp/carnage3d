#include "stdafx.h"
#include "AmbulanceManager.h"
#include "AiCharacterController.h"
#include "CarnageGame.h"
#include "GameObjectsManager.h"
#include "Pedestrian.h"
#include "TimeManager.h"
#include "Vehicle.h"

static const int MaxAmbulances = 10;
static const int NextBodyDistance = 10; // blocks, ambulance also takes bodies nearer than this to its last one
static const float CallDelay = 1.0f; // seconds, time to next try when ambulance cannot come

AmbulanceManager gAmbulances;

static glm::ivec2 GetBlockDistance(const GameObject* objectA, const GameObject* objectB)
{
    const glm::ivec3 distance = Convert::MetersToMapUnits(objectA->mTransform.mPosition) - Convert::MetersToMapUnits(objectB->mTransform.mPosition);
    return glm::abs(glm::ivec2(distance.x, distance.z));
}

static bool IsSeenByPlayer(const GameObject* object)
{
    return gCarnageGame.IsWithinPlayerView(object->mTransform.GetPosition2(), true);
}

void AmbulanceManager::ClearWorld()
{
    mAmbulances.clear();
    mNextCallTime = 0.0f;
}

void AmbulanceManager::UpdateFrame()
{
    if (gTimeManager.mGameTime >= mNextCallTime)
    {
        CallAmbulances();
    }

    for (size_t iambulance = mAmbulances.size(); iambulance-- > 0; )
    {
        if (!UpdateAmbulance(mAmbulances[iambulance]))
        {
            mAmbulances.erase(mAmbulances.begin() + iambulance);
        }
    }
}

void AmbulanceManager::CallAmbulances()
{
    for (Pedestrian* currPedestrian: gGameObjectsManager.mPedestriansList)
    {
        if (!IsAmbulanceNecessary(currPedestrian))
            continue;

        if (CallAmbulance(currPedestrian))
        {
            currPedestrian->mIsAmbulanceCalled = true;
            return;
        }
        mNextCallTime = gTimeManager.mGameTime + CallDelay;
    }
}

bool AmbulanceManager::IsAmbulanceNecessary(const Pedestrian* pedestrian)
{
    // burned bodies are not collected
    const ePedestrianDeathReason deathReason = pedestrian->mDeathReason;
    if ((deathReason != ePedestrianDeathReason_Shot) && (deathReason != ePedestrianDeathReason_Smashed))
        return false;

    return pedestrian->IsDead() && !pedestrian->mIsAmbulanceCalled && pedestrian->IsTrafficFlag() && !pedestrian->IsMarkedForDeletion() &&
        (pedestrian->mPedestrianTypeID == ePedestrianType_Civilian) && !pedestrian->IsCarPassenger();
}

bool AmbulanceManager::CallAmbulance(Pedestrian* body)
{
    for (Ambulance& currAmbulance: mAmbulances)
    {
        if ((currAmbulance.mTask == eAmbulanceTask_DriveToHospital) || (currAmbulance.mBodiesCount == MaxBodies))
            continue;

        const Pedestrian* lastBody = currAmbulance.mBodies[currAmbulance.mBodiesCount - 1];
        if (lastBody == nullptr)
            continue;

        const glm::ivec2 distance = GetBlockDistance(body, lastBody);
        if (distance.x + distance.y < NextBodyDistance)
        {
            currAmbulance.mBodies[currAmbulance.mBodiesCount++] = body;
            return true;
        }
    }
    return (mAmbulances.size() < MaxAmbulances) && CreateAmbulance(body);
}

bool AmbulanceManager::CreateAmbulance(Pedestrian* body)
{
    Ambulance ambulance;
    if (!ambulance.Create(eAccidentServise_Hospital, eVehicle_Ambulance, ePedestrianType_Medical, body->mTransform.mPosition))
        return false;

    ambulance.mBodies[ambulance.mBodiesCount++] = body;
    DriveToBody(ambulance);
    mAmbulances.push_back(ambulance);
    return true;
}

bool AmbulanceManager::UpdateAmbulance(Ambulance& ambulance)
{
    if (ambulance.IsLost())
    {
        ambulance.Release();
        return false;
    }

    if (ambulance.mTask == eAmbulanceTask_DriveToHospital)
        return ambulance.UpdateDriveHome();

    Pedestrian* body = ambulance.mBodies[ambulance.mBodyIndex];
    if ((body == nullptr) || !body->IsDead())
    {
        FinishBody(ambulance);
        return true;
    }

    if ((ambulance.mTask == eAmbulanceTask_DriveToBody) && ambulance.IsArrived(body))
    {
        ambulance.GetDriverController()->WaitInCar();
        ambulance.mTask = eAmbulanceTask_CollectBody;
    }

    if ((ambulance.mTask == eAmbulanceTask_CollectBody) && !IsSeenByPlayer(ambulance.mCar) && !IsSeenByPlayer(body))
    {
        body->MarkForDeletion();
    }
    return true;
}

void AmbulanceManager::DriveToBody(Ambulance& ambulance)
{
    ambulance.mTask = eAmbulanceTask_DriveToBody;
    ambulance.DriveTo(ambulance.mBodies[ambulance.mBodyIndex]->mTransform.mPosition);
}

void AmbulanceManager::DriveToHospital(Ambulance& ambulance)
{
    ambulance.mTask = eAmbulanceTask_DriveToHospital;
    ambulance.DriveHome();
}

void AmbulanceManager::FinishBody(Ambulance& ambulance)
{
    while (++ambulance.mBodyIndex < ambulance.mBodiesCount)
    {
        const Pedestrian* body = ambulance.mBodies[ambulance.mBodyIndex];
        if (body && body->IsDead())
        {
            DriveToBody(ambulance);
            return;
        }
    }
    DriveToHospital(ambulance);
}
