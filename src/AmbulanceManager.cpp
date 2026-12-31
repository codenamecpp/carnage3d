#include "stdafx.h"
#include "AmbulanceManager.h"
#include "AiCharacterController.h"
#include "AiManager.h"
#include "CarnageGame.h"
#include "GameObjectsManager.h"
#include "Pedestrian.h"
#include "TimeManager.h"
#include "Vehicle.h"

static const int MaxAmbulances = 10;
static const int NextBodyDistance = 10; // blocks, ambulance also takes bodies nearer than this to its last one
static const float CallDelay = 1.0f; // seconds, time to next try when ambulance cannot come
static const int MaxWalkDistance = 16; // blocks, medic does not walk to body that is farther from road
static const int NearBodyDistance = 6; // blocks, medic walks to next body when it is nearer than this
static const float ReviveTime = 75 / GTA_TICKS_PER_SECOND; // seconds
static const float RearPointDistance = 0.75f; // car lengths from car center, next car in queue can stand close behind
static const int RearDoor = 1; // car door index
static const int OpenDoorFrame = 4;

AmbulanceManager gAmbulances;

static glm::ivec2 GetBlockDistance(const glm::vec3& positionA, const glm::vec3& positionB)
{
    const glm::ivec3 distance = glm::ivec3(Convert::MetersToMapUnits(positionA)) - glm::ivec3(Convert::MetersToMapUnits(positionB));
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

        const glm::ivec2 distance = GetBlockDistance(body->mTransform.mPosition, currAmbulance.mLastBodyPosition);
        if (distance.x + distance.y < NextBodyDistance)
        {
            AddBody(currAmbulance, body);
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

    AddBody(ambulance, body);
    DriveToBody(ambulance);
    mAmbulances.push_back(ambulance);
    return true;
}

void AmbulanceManager::AddBody(Ambulance& ambulance, Pedestrian* body)
{
    ambulance.mBodies[ambulance.mBodiesCount++] = body;
    ambulance.mLastBodyPosition = body->mTransform.mPosition;
}

bool AmbulanceManager::UpdateAmbulance(Ambulance& ambulance)
{
    if (ambulance.IsLost())
    {
        ambulance.Release();
        ReleaseMedic(ambulance);
        return false;
    }

    if (ambulance.mTask == eAmbulanceTask_DriveToHospital)
        return ambulance.UpdateDriveHome();

    Pedestrian* body = ambulance.mBodies[ambulance.mBodyIndex];
    if (ambulance.mTask != eAmbulanceTask_DriveToBody)
    {
        UpdateMedic(ambulance, body);
        return true;
    }

    if ((body == nullptr) || !body->IsDead())
    {
        FinishBody(ambulance);
        return true;
    }

    if (ambulance.IsArrived(body))
    {
        const glm::ivec2 distance = GetBlockDistance(ambulance.mCar->mTransform.mPosition, body->mTransform.mPosition);
        if (std::max(distance.x, distance.y) > MaxWalkDistance) // no road to body
        {
            FinishBody(ambulance);
            return true;
        }

        ambulance.GetDriverController()->WaitInCar();
        SetTask(ambulance, eAmbulanceTask_OpenDoors);
    }
    return true;
}

void AmbulanceManager::SetTask(Ambulance& ambulance, eAmbulanceTask task)
{
    ambulance.mTask = task;
    ambulance.mTaskStartTime = gTimeManager.mGameTime;
}

void AmbulanceManager::UpdateMedic(Ambulance& ambulance, Pedestrian* body)
{
    if (ambulance.mTask == eAmbulanceTask_OpenDoors)
    {
        if (MoveDoors(ambulance, true))
        {
            CreateMedic(ambulance);
        }
        return;
    }

    if (ambulance.mTask == eAmbulanceTask_CloseDoors)
    {
        if (MoveDoors(ambulance, false))
        {
            FinishBody(ambulance);
        }
        return;
    }

    Pedestrian* medic = ambulance.mMedic;
    if ((medic == nullptr) || medic->IsDead())
    {
        ReleaseMedic(ambulance);
        DriveToHospital(ambulance);
        return;
    }

    const bool isBody = body && body->IsDead();
    if (!IsSeenByPlayer(ambulance.mCar) && !IsSeenByPlayer(medic) && (!body || !IsSeenByPlayer(body)))
    {
        if (isBody)
        {
            body->MarkForDeletion();
        }
        RemoveMedic(ambulance);
        return;
    }

    const bool isWaiting = (AiManager::GetAiController(medic)->GetAiMode() == ePedestrianAiMode_Standing);
    if (ambulance.mTask == eAmbulanceTask_ReviveBody)
    {
        if (isBody && ((gTimeManager.mGameTime - ambulance.mTaskStartTime) < ReviveTime))
            return;

        if (isBody)
        {
            body->Revive();
            AiManager::GetAiController(body)->StartWandering();
        }
        SendMedic(ambulance, eAmbulanceTask_WalkToCar);
    }
    else if ((ambulance.mTask == eAmbulanceTask_WalkToBody) && !isBody)
    {
        SendMedic(ambulance, eAmbulanceTask_WalkToCar);
    }
    else if (isWaiting)
    {
        switch (ambulance.mTask)
        {
            case eAmbulanceTask_GetOut: SendMedic(ambulance, isBody ? eAmbulanceTask_WalkToBody : eAmbulanceTask_GetIn); break;
            case eAmbulanceTask_WalkToBody: SetTask(ambulance, eAmbulanceTask_ReviveBody); break;
            case eAmbulanceTask_WalkToCar: SendMedic(ambulance, eAmbulanceTask_GetIn); break;
            default: RemoveMedic(ambulance); break;
        }
    }
}

bool AmbulanceManager::MoveDoors(Ambulance& ambulance, bool isOpening)
{
    const int ticks = (int) ((gTimeManager.mGameTime - ambulance.mTaskStartTime) * GTA_TICKS_PER_SECOND);
    const int frame = std::min(ticks, OpenDoorFrame);
    ambulance.mCar->SetDoorFrame(RearDoor, isOpening ? frame : (OpenDoorFrame - frame));
    return ticks > OpenDoorFrame;
}

void AmbulanceManager::CreateMedic(Ambulance& ambulance)
{
    const Transform& carTransform = ambulance.mCar->mTransform;
    ambulance.mMedic = gGameObjectsManager.CreatePedestrian(carTransform.mPosition, carTransform.mOrientation, ePedestrianType_Medical);
    gAiManager.CreateAiController(ambulance.mMedic)->ChangeAiFlags(PedestrianAiFlags_IgnoreThreats, PedestrianAiFlags_None);
    SendMedic(ambulance, eAmbulanceTask_GetOut);
}

void AmbulanceManager::SendMedic(Ambulance& ambulance, eAmbulanceTask task)
{
    Vehicle* car = ambulance.mCar;
    glm::vec2 point = car->mTransform.GetPosition2();
    if (task == eAmbulanceTask_WalkToBody)
    {
        point = ambulance.mBodies[ambulance.mBodyIndex]->mTransform.GetPosition2();
    }
    else if (task != eAmbulanceTask_GetIn)
    {
        point -= car->mTransform.GetDirectionVector() * (car->mCarInfo->mDimensions.z * RearPointDistance);
    }

    const bool isInCar = (task == eAmbulanceTask_GetOut) || (task == eAmbulanceTask_GetIn);
    ambulance.mMedic->mThroughCar = isInCar ? car : nullptr;
    ambulance.mMedic->SetOrientation(point - ambulance.mMedic->mTransform.GetPosition2());
    AiManager::GetAiController(ambulance.mMedic)->RunToPoint(point);
    SetTask(ambulance, task);
}

void AmbulanceManager::RemoveMedic(Ambulance& ambulance)
{
    ambulance.mMedic->MarkForDeletion();
    ambulance.mMedic.reset();
    SetTask(ambulance, eAmbulanceTask_CloseDoors);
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
        if (!body || !body->IsDead())
            continue;

        const glm::ivec2 distance = GetBlockDistance(ambulance.mCar->mTransform.mPosition, body->mTransform.mPosition);
        if (std::max(distance.x, distance.y) < NearBodyDistance)
        {
            SetTask(ambulance, eAmbulanceTask_OpenDoors);
        }
        else
        {
            DriveToBody(ambulance);
        }
        return;
    }
    DriveToHospital(ambulance);
}

void AmbulanceManager::ReleaseMedic(Ambulance& ambulance)
{
    if (ambulance.mMedic)
    {
        ambulance.mMedic->mObjectFlags = (ambulance.mMedic->mObjectFlags | GameObjectFlags_Traffic);
    }
}
