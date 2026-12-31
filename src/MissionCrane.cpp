#include "stdafx.h"
#include "MissionCrane.h"
#include "CarnageGame.h"
#include "Decoration.h"
#include "GameMapManager.h"
#include "GameObjectsManager.h"
#include "GameTextsManager.h"
#include "MissionObjects.h"
#include "Vehicle.h"

static const int CarPlaceDistance = 2; // blocks
static const int CarHeight = -2; // car hangs on crane, pixels
static const int StoredCarHeight = -62; // pixels
static const int StoredCarsInRow = 3;
static const float CarTurnStep = 2.8125f; // degrees for each tick
static const int MinCarPrice = 1000;
static const int SoundSampleRate = 14000;
static const int IdleSoundSampleRate = 12000;
static const float SoundGain = 0.7f;

MissionCrane::MissionCrane(const MissionObjectLine& objectLine, int priceIndex)
    : mObjectLine(&objectLine)
    , mPriceIndex(priceIndex)
{
    mArm = gGameObjectsManager.CreateDecoration(GetPosition(0, 0), Convert::Fix16ToOrientation(0), &gGameMap.mStyleData.mObjects[GameObjectType_Crane]);
}

void MissionCrane::UpdateTick()
{
    CheckCar();

    bool isDone = false;
    switch (mState)
    {
        case eMissionCraneState_MoveToCar:
            isDone = MoveObject(mArm, GetPosition(CarPlaceDistance, 0));
        break;
        case eMissionCraneState_LiftCar:
            if (!mCar->HasPassengers()) // driver too
            {
                mCar->SetLocked(true);
                mCar->mPhysicsBody->ClearForces();
                mCar->mPhysicsBody->ChangeFlags(PhysicsBodyFlags_Disabled, PhysicsBodyFlags_None);
                isDone = MoveCar(GetPosition(CarPlaceDistance, CarHeight));
            }
        break;
        case eMissionCraneState_CarryCar:
            MoveObject(mArm, GetPosition(0, 0));
            isDone = MoveCar(GetPosition(0, CarHeight));
        break;
        case eMissionCraneState_LowerCar:
            isDone = MoveCar(GetPosition(0, StoredCarHeight));
        break;
        case eMissionCraneState_LeaveCar:
            isDone = MoveObject(mArm, GetPosition(1, 0));
        break;
        case eMissionCraneState_StoreCar:
            if (!gCarnageGame.IsWithinPlayerView(mCar->mTransform.GetPosition2(), false)) // car jumps to its place
            {
                StoreCar();
            }
        break;
        case eMissionCraneState_Return:
            if (MoveObject(mArm, GetPosition(0, 0)))
            {
                ReleaseCar();
            }
        break;
        case eMissionCraneState_Full:
            if (!gCarnageGame.IsWithinPlayerView(mArm->mTransform.GetPosition2(), true)) // ship goes away
            {
                RemoveStoredCars();
            }
        break;
        default:
        break;
    }

    if (isDone)
    {
        mState = (eMissionCraneState) (mState + 1);
    }

    UpdateSound();
}

void MissionCrane::UpdateSound()
{
    if (mState == eMissionCraneState_Full)
    {
        mArm->StopGameObjectSounds();
        return;
    }

    const bool isWaiting = (mState == eMissionCraneState_Idle) || (mState == eMissionCraneState_StoreCar);
    mArm->UpdateGameObjectLoopSound(0, SfxLevel_Crane, isWaiting ? IdleSoundSampleRate : SoundSampleRate, isWaiting ? (SoundGain / 2) : SoundGain);
}

void MissionCrane::CheckCar()
{
    if ((mState == eMissionCraneState_Idle) || (mState >= eMissionCraneState_Return))
        return;

    if (IsBlocked())
    {
        mPlayer->mHUD.PushMissionMessage(gGameTexts.GetText("crane_screwed"), eSpriteID_Arrow_SpeechMessage);
        mState = eMissionCraneState_Return;
    }
    else if (!mCar || ((mState <= eMissionCraneState_LiftCar) && !IsCarAtPlace()))
    {
        mState = eMissionCraneState_Return;
    }
}

bool MissionCrane::TakeCar(HumanPlayer* player, Vehicle* car)
{
    HUD& hud = player->mHUD;
    if (const char* refuseTextID = GetRefuseTextID(car))
    {
        hud.PushMissionMessage(gGameTexts.GetText(refuseTextID), eSpriteID_Arrow_SpeechMessage);
        return false;
    }

    const char* busyTextID = (mState != eMissionCraneState_Idle) ? "crane2" :
        car->IsBurn() ? "crane3" :
        car->mIsMissionCar ? "crane4" : nullptr;
    if (busyTextID)
    {
        // this text does not come again while player waits
        const std::string& busyText = gGameTexts.GetText(busyTextID);
        if (busyText != hud.GetMissionMessage())
        {
            hud.PushMissionMessage(busyText, eSpriteID_Arrow_SpeechMessage);
        }
        return false;
    }

    const char* takeTextID = (mDemandLine && !IsCarInDemand(car)) ? "crane5" : "crane0";
    hud.PushMissionMessage(gGameTexts.GetText(takeTextID), eSpriteID_Arrow_SpeechMessage);
    mPlayer = player;
    mCar = car;
    mCar->mObjectFlags = (mCar->mObjectFlags & ~GameObjectFlags_Traffic); // traffic must not remove it
    mState = eMissionCraneState_MoveToCar;
    return true;
}

void MissionCrane::PayForCar()
{
    static const char* const ConditionTextIDs[] = { "cranecar0", "cranecar1", "cranecar2", "cranecar3" };

    HUD& hud = mPlayer->mHUD;
    const int damage = mCar->GetCurrentDamage(); // percent
    if (damage >= 100)
    {
        hud.PushMissionMessage(gGameTexts.GetText("crane_wreck"), eSpriteID_Arrow_SpeechMessage);
        return;
    }

    if (IsCarInDemand(mCar))
    {
        AddCarToDemand();
        return;
    }

    const int sameCarsCount = (int) std::count_if(mStoredCars, mStoredCars + mStoredCarsCount, [this](const Vehicle* storedCar)
    {
        return storedCar && (storedCar->mCarInfo == mCar->mCarInfo);
    });
    if (sameCarsCount > 0)
    {
        hud.PushMissionMessage(gGameTexts.GetText((sameCarsCount == 1) ? "duplicate_model" : "duplicate_models"), eSpriteID_Arrow_SpeechMessage);
    }

    const int price = std::max(mCar->mCarInfo->GetPrice(mPriceIndex) * (100 - damage) / 100 / (sameCarsCount + 1), MinCarPrice);
    mPlayer->AddScore(price * mPlayer->GetScoreMultiplier());

    std::string priceMessage;
    gGameTexts.GetTextF((damage == 0) ? "crane-excellent" : ConditionTextIDs[damage / 25], priceMessage, price);
    hud.PushMissionMessage(priceMessage, eSpriteID_Arrow_SpeechMessage);
}

bool MissionCrane::WaitForDemand(const MissionObjectLine& demandLine, int reward)
{
    if (mDemandLine == nullptr)
    {
        mDemandLine = &demandLine;
        mDemandCarsCount = 0;
        mDemandReward = reward;
    }
    return (mDemandLine == &demandLine) && (mDemandCarsCount >= demandLine.mParams[3]);
}

void MissionCrane::AddCarToDemand()
{
    const int remainingCars = mDemandLine->mParams[3] - mDemandCarsCount;
    ++mDemandCarsCount;
    if (remainingCars == 2)
    {
        mPlayer->mHUD.PushMissionMessage(gGameTexts.GetText("9000"), eSpriteID_Arrow_SpeechMessage);
    }
    else if (remainingCars <= 0)
    {
        mPlayer->mHUD.PushMissionMessage(gGameTexts.GetText("9001"), eSpriteID_Arrow_SpeechMessage);
        mPlayer->AddScore(mDemandReward * mPlayer->GetScoreMultiplier());
        mDemandLine = nullptr;
    }
}

const char* MissionCrane::GetRefuseTextID(const Vehicle* car) const
{
    if (car->mCarInfo->mModelID == eVehicle_Police)
        return "crane_nopolice";

    if (Convert::MetersToPixels(car->mCarInfo->mDimensions.z) > PIXELS_PER_MAP_UNIT)
        return "crane_long";

    if (car->mBombType != eCarBomb_None)
        return "crane_nobomb";

    return ((mState < eMissionCraneState_Return) && IsBlocked()) ? "crane_screwed" : nullptr;
}

bool MissionCrane::IsBlocked() const
{
    // empty ship needs only block of crane
    const Point areaSize = (mStoredCarsCount == 0) ? Point(1, 1) : Point(StoredCarsInRow + 1, 2);
    const glm::ivec2 craneBlock = GetMapBlock();
    const Rect area (craneBlock.x, craneBlock.y, areaSize.x, areaSize.y);
    for (Vehicle* currCar: gGameObjectsManager.mVehiclesList)
    {
        if (currCar->IsMarkedForDeletion() || currCar->mPhysicsBody->CheckFlags(PhysicsBodyFlags_Disabled)) // crane holds this car
            continue;

        const glm::ivec2 carBlock = Convert::MetersToMapUnits(currCar->mTransform.GetPosition2());
        if (area.PointWithin(Point(carBlock.x, carBlock.y)))
            return true;
    }
    return false;
}

bool MissionCrane::IsCarAtPlace() const
{
    const glm::vec3 distance = glm::abs(mCar->mTransform.mPosition - GetPosition(CarPlaceDistance, 0));
    return std::max(distance.x, distance.z) <= (METERS_PER_MAP_UNIT * 0.5f);
}

bool MissionCrane::IsCarInDemand(const Vehicle* car) const
{
    if (mDemandLine == nullptr)
        return false;

    const int modelID = mDemandLine->mParams[1];
    const int remapIndex = mDemandLine->mParams[2];
    return ((modelID == -1) || (modelID == car->mCarInfo->mModelID)) && ((remapIndex == -1) || (remapIndex == car->mDrawnRemapIndex));
}

glm::vec3 MissionCrane::GetPosition(int distance, int height) const
{
    const int direction = mObjectLine->mParams[0];
    return mObjectLine->GetPosition() + Convert::PixelsToMeters(glm::ivec3(0, height, -distance * direction * PIXELS_PER_MAP_UNIT));
}

bool MissionCrane::MoveObject(GameObject* object, const glm::vec3& target)
{
    const float step = Convert::PixelsToMeters(1);
    const glm::vec3 position = object->mTransform.mPosition;
    object->SetPosition(glm::clamp(target, position - step, position + step));
    return object->mTransform.mPosition == target;
}

bool MissionCrane::MoveCar(const glm::vec3& target)
{
    // car turns to east
    const float angle = mCar->mTransform.mOrientation.to_degrees_normalize_180();
    mCar->SetOrientation(cxx::angle_t::from_degrees(angle - glm::clamp(angle, -CarTurnStep, CarTurnStep)));
    return MoveObject(mCar, target);
}

void MissionCrane::StoreCar()
{
    const int placeIndex = MaxStoredCars - 1 - mStoredCarsCount;
    const glm::ivec2 place (placeIndex % StoredCarsInRow, placeIndex / StoredCarsInRow * mObjectLine->mParams[0]);
    mCar->SetPosition2(Convert::MapUnitsToMeters(glm::vec2(GetMapBlock() + place) + 0.5f));
    mStoredCars[mStoredCarsCount++] = mCar;
    mCar.reset();
    mState = (mStoredCarsCount == MaxStoredCars) ? eMissionCraneState_Full : eMissionCraneState_Idle;
}

void MissionCrane::ReleaseCar()
{
    if (mCar)
    {
        mCar->SetLocked(false);
        MissionObjects::ReleaseCar(mCar);
        mCar->mPhysicsBody->ChangeFlags(PhysicsBodyFlags_None, PhysicsBodyFlags_Disabled);
        mCar.reset();
    }
    mState = eMissionCraneState_Idle;
}

void MissionCrane::RemoveStoredCars()
{
    for (VehicleHandle& currCar: mStoredCars)
    {
        if (currCar)
        {
            currCar->MarkForDeletion();
            currCar.reset();
        }
    }
    mStoredCarsCount = 0;
    mState = eMissionCraneState_Idle;
}
