#include "stdafx.h"
#include "GameCheatsWindow.h"
#include "imgui.h"
#include "RenderingManager.h"
#include "PhysicsManager.h"
#include "CarnageGame.h"
#include "Pedestrian.h"
#include "TimeManager.h"
#include "AiManager.h"
#include "TrafficManager.h"
#include "AiCharacterController.h"
#include "cvars.h"
#include "ImGuiHelpers.h"

GameCheatsWindow gGameCheatsWindow;

GameCheatsWindow::GameCheatsWindow()
    : DebugWindow("Game Cheats")
    , mEnableMapCollisions(true)
    , mEnableGravity(true)
    , mEnableBlocksAnimation(true)
    , mEnableDebugDraw(false)
    , mEnableFenceCollisions(true)
    , mEnableObjectCollisions(true)
    , mEnableBikeFall(true)
    , mEnableDrawDecorations(true)
    , mEnableDrawObstacles(true)
    , mEnableDrawPedestrians(true)
    , mEnableDrawVehicles(true)
    , mEnableDrawCityMesh(true)
    , mEnableDrawTrafficLanes(true)
    , mEnableTrafficPedsGeneration(true)
    , mEnableTrafficCarsGeneration(true)
    , mEnableResprayCarColors(false)
    , mEnablePolice(true)
    , mEnableInvinciblePlayer(false)
{
}

void GameCheatsWindow::DoUI(ImGuiIO& imguiContext)
{
    if (!gCarnageGame.IsGameplayState())
        return;

    ImGuiWindowFlags wndFlags = ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoBringToFrontOnFocus | 
        ImGuiWindowFlags_NoNav | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_MenuBar;

    ImGuiIO& io = ImGui::GetIO();
    if (!ImGui::Begin(mWindowName, &mWindowShown, wndFlags))
    {
        ImGui::End();
        return;
    }

    Pedestrian* playerCharacter = gCarnageGame.mHumanPlayers[0]->mCharacter;
    glm::ivec3 characterLogPos = Convert::MetersToMapUnits(playerCharacter->mTransform.mPosition);

    if (ImGui::BeginMenuBar())
    {
        if (ImGui::BeginMenu("[ Create Cars ]"))
        {
            for (int icurr = 0; icurr < (int)gGameMap.mStyleData.mVehicles.size(); ++icurr)
            {
                ImGui::PushID(icurr);
                if (ImGui::MenuItem(cxx::enum_to_string(gGameMap.mStyleData.mVehicles[icurr].mModelID))) 
                {
                    CreateCarNearby(&gGameMap.mStyleData.mVehicles[icurr], playerCharacter);
                }
                ImGui::PopID();
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("[ Create Peds ]"))
        {
            if (ImGui::MenuItem("Standing"))
            {
                Pedestrian* character = gTrafficManager.GenerateRandomTrafficPedestrian(characterLogPos.x, characterLogPos.y, characterLogPos.z);
                debug_assert(character);
                if (character && character->mController)
                {
                    // disable controller
                    character->mController->AssignCharacter(nullptr);
                }
            }
            if (ImGui::MenuItem("Wandering"))
            {
                Pedestrian* character = gTrafficManager.GenerateRandomTrafficPedestrian(characterLogPos.x, characterLogPos.y, characterLogPos.z);
                debug_assert(character);
            }
            if (ImGui::MenuItem("Follower"))
            {
                Pedestrian* character = gTrafficManager.GenerateRandomTrafficPedestrian(characterLogPos.x, characterLogPos.y, characterLogPos.z);
                debug_assert(character);
                AiCharacterController* controller = (AiCharacterController*) character->mController;
                debug_assert(controller);
                if (controller)
                {
                    controller->FollowPedestrian(playerCharacter);
                }
            }
            if (ImGui::MenuItem("Hare Krishnas"))
            {
                Pedestrian* character = gTrafficManager.GenerateHareKrishnas(characterLogPos.x, characterLogPos.y, characterLogPos.z);
                debug_assert(character);
            }
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();
    }

    ImGui::HorzSpacing();
    ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "Frame Time: %.3f ms (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);
    
    // player stats
    if (playerCharacter && ImGui::CollapsingHeader("Player", ImGuiTreeNodeFlags_DefaultOpen))
    {
        cxx::angle_t pedHeading = playerCharacter->mTransform.mOrientation;
        ImGui::Text("heading: %.1f degs", pedHeading.to_degrees_normalize_360());

        glm::vec3 pedPosition = playerCharacter->mTransform.mPosition;
        ImGui::Text("physical pos: %.3f, %.3f, %.3f", pedPosition.x, pedPosition.y, pedPosition.z);
        ImGui::Text("logical pos: %d, %d, %d", characterLogPos.x, characterLogPos.y, characterLogPos.z);

        const MapBlockInfo* blockInfo = gGameMap.GetBlockInfo(characterLogPos.x, characterLogPos.z, characterLogPos.y);
        ImGui::Text("block: %s", cxx::enum_to_string(blockInfo->mGroundType));
        if (blockInfo->mTrafficHint)
        {
            ImGui::Text("Traffic Hint: %s", cxx::enum_to_string(blockInfo->mTrafficHint));
        }

        if (Vehicle* currCar = playerCharacter->mCurrentCar)
        {
            ImGui::Text("  N: %s", blockInfo->mUpDirection ? "OK" : "--");
            ImGui::Text("  E: %s", blockInfo->mRightDirection ? "OK" : "--");
            ImGui::Text("  S: %s", blockInfo->mDownDirection ? "OK" : "--");
            ImGui::Text("  W: %s", blockInfo->mLeftDirection ? "OK" : "--");
            ImGui::Text("Car speed : %.3f", currCar->GetCurrentSpeed());
        }

        ImGui::Text("state: %s", cxx::enum_to_string(playerCharacter->GetCurrentStateID()));
        ImGui::HorzSpacing();

        int pedRemap = playerCharacter->mRemapIndex;
        if (ImGui::SliderInt("ped remap", &pedRemap, NO_REMAP, MAX_PED_REMAPS))
        {
            playerCharacter->SetRemap(pedRemap);
        }

        const int maxPedSpriteSet = (gGameMap.mStyleData.GetNumSprites(eSpriteType_Ped) - 1) / PED_SPRITE_SET_SIZE;
        if (ImGui::SliderInt("ped sprite set", &playerCharacter->mSpriteSet, 0, maxPedSpriteSet))
        {
            playerCharacter->SetAnimationSprite();
        }

        if (playerCharacter->IsCarPassenger())
        {
            int carRemap = playerCharacter->mCurrentCar->mRemapIndex;
            if (ImGui::SliderInt("car remap", &carRemap, NO_REMAP, MAX_CAR_REMAPS))
            {
                playerCharacter->mCurrentCar->SetRemap(carRemap);
            }
        }

        if (playerCharacter->IsCarDriver() && !playerCharacter->mRemoteCar && ImGui::Button("Start RC car"))
        {
            gCarnageGame.mHumanPlayers[0]->StartRemoteCar();
        }

        ImGui::Checkbox("Invincible", &mEnableInvinciblePlayer);
        if (ImGui::Button("Give all weapons"))
        {
            gCarnageGame.mHumanPlayers[0]->Cheat_GiveAllAmmunitions();
        }

        static glm::vec3 setLocalPosition;
        if (ImGui::Button("Set position..."))
        {
            ImGui::OpenPopup("Set player position");

            setLocalPosition = Convert::MetersToMapUnits(pedPosition);
        }

        if (ImGui::BeginPopup("Set player position"))
        {
            ImGui::InputFloat3("Logical position (x, y, z)", &setLocalPosition[0]);
            if (ImGui::Button("Set Position"))
            {
                if (playerCharacter->IsCarPassenger())
                {
                    playerCharacter->mCurrentCar->SetPosition(Convert::MapUnitsToMeters(setLocalPosition));
                }
                else
                {
                    playerCharacter->SetPosition(Convert::MapUnitsToMeters(setLocalPosition));
                }
            }
            ImGui::EndPopup();
        }

        int cameraMode = (gCarnageGame.mHumanPlayers[0]->GetCurrentCameraMode() == ePlayerCameraMode_FreeLook) ? 1 : 0;
        if (ImGui::Combo("Camera mode", &cameraMode, "Follow\0Free Look\0"))
        {
            gCarnageGame.mHumanPlayers[0]->SetCurrentCameraMode((cameraMode == 1) ? ePlayerCameraMode_FreeLook : ePlayerCameraMode_Follow);
        }
    }

    if (ImGui::CollapsingHeader("Physics"))
    {
        //ImGui::Checkbox("Enable map collisions", &mEnableMapCollisions);
        ImGui::Checkbox("Enable gravity", &mEnableGravity);
        ImGui::Checkbox("Enable fence and post collisions", &mEnableFenceCollisions);
        ImGui::Checkbox("Enable map object collisions", &mEnableObjectCollisions);
        ImGui::Checkbox("Enable bike fall", &mEnableBikeFall);
    }

    if (ImGui::CollapsingHeader("Draw"))
    {
        ImGui::Text("Map chunks drawn: %d", gRenderManager.mMapRenderer.mRenderStats.mBlockChunksDrawnCount);
        ImGui::Text("Sprites drawn: %d", gRenderManager.mMapRenderer.mRenderStats.mSpritesDrawnCount);
        ImGui::HorzSpacing();
        ImGui::Checkbox("Debug draw", &mEnableDebugDraw);
        ImGui::Checkbox("Decorations", &mEnableDrawDecorations);
        ImGui::SameLine(); ImGui::Checkbox("Obstacles", &mEnableDrawObstacles);
        ImGui::Checkbox("Pedestrians", &mEnableDrawPedestrians);
        ImGui::SameLine(); ImGui::Checkbox("Vehicles", &mEnableDrawVehicles);
        ImGui::Checkbox("City mesh", &mEnableDrawCityMesh);
        ImGui::SameLine(); ImGui::Checkbox("Traffic lanes", &mEnableDrawTrafficLanes);
    }

    if (ImGui::CollapsingHeader("Peds"))
    {
        ImGui::Text("Current count: %d", gTrafficManager.CountTrafficPedestrians());
        ImGui::SliderInt("Max count##ped", &gGameParams.mTrafficGenMaxPeds, 0, 100);
        ImGui::SliderInt("Generation distance max##ped", &gGameParams.mTrafficGenPedsMaxDistance, 1, 10);
        ImGui::SliderInt("Generation chance##ped", &gGameParams.mTrafficGenPedsChance, 0, 100);
        ImGui::SliderFloat("Generation cooldown##ped", &gGameParams.mTrafficGenPedsCooldownTime, 0.5f, 5.0f, "%.1f");
        ImGui::Checkbox("Generation enabled##ped", &mEnableTrafficPedsGeneration);
    }

    if (ImGui::CollapsingHeader("Cars"))
    {
        ImGui::Text("Current count: %d", gTrafficManager.CountTrafficCars());
        ImGui::SliderInt("Max count##car", &gGameParams.mTrafficGenMaxCars, 0, 100);
        ImGui::SliderInt("Generation distance max##car", &gGameParams.mTrafficGenCarsMaxDistance, 1, 10);
        ImGui::SliderInt("Generation chance##car", &gGameParams.mTrafficGenCarsChance, 0, 100);
        ImGui::SliderFloat("Generation cooldown##car", &gGameParams.mTrafficGenCarsCooldownTime, 0.5f, 5.0f, "%.1f");
        ImGui::Checkbox("Generation enabled##car", &mEnableTrafficCarsGeneration);
        ImGui::Checkbox("Spray shop colors##car", &mEnableResprayCarColors);
    }

    if (ImGui::CollapsingHeader("Police"))
    {
        ImGui::Checkbox("Police enabled", &mEnablePolice);

        int wantedLevel = gCarnageGame.mHumanPlayers[0]->GetWantedLevel();
        if (ImGui::SliderInt("Wanted level", &wantedLevel, 0, GAME_MAX_WANTED_LEVEL))
        {
            gCarnageGame.mHumanPlayers[0]->SetWantedLevel(wantedLevel);
        }
    }

    if (ImGui::CollapsingHeader("Powerup"))
    {
        static ePowerupType powerupType = ePowerupType_Pistol;
        static bool isInCrate = true;
        static int amount = 0;
        static bool isKillFrenzy = false;
        static int helpText = 1;
        if (ImGui::BeginCombo("Type##powerup", cxx::enum_to_string(powerupType)))
        {
            for (const enum_string_elem<ePowerupType>& curr: enum_strings<ePowerupType>::mEnumValueStrings)
            {
                const bool isSelected = (curr.mEnumValue == powerupType);
                if (ImGui::Selectable(curr.mEnumString, isSelected))
                {
                    powerupType = curr.mEnumValue;
                }
                if (isSelected)
                {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        const bool isWeapon = (powerupType <= ePowerupType_Flamethrower);
        if (isWeapon)
        {
            ImGui::SliderInt("Amount##powerup", &amount, 0, 99, (amount == 0) ? "default" : "%d");
            amount = glm::clamp(amount, 0, 99); // slider accepts any typed value
            ImGui::Checkbox("Kill Frenzy##powerup", &isKillFrenzy);
        }
        const bool isInfoSign = (powerupType == ePowerupType_InfoSign);
        if (isInfoSign)
        {
            ImGui::SliderInt("Help Text##powerup", &helpText, 1, 32);
        }
        else
        {
            ImGui::Checkbox("In Crate##powerup", &isInCrate);
        }
        if (ImGui::Button("Spawn##powerup"))
        {
            const int weaponAmount = isKillFrenzy ? 500 : amount;
            const int otherAmount = isInfoSign ? helpText : 0;
            CreatePowerupNearby(powerupType, isWeapon ? weaponAmount : otherAmount, isInCrate && !isInfoSign, playerCharacter);
        }
    }

    if (ImGui::CollapsingHeader("Graphics"))
    {
        if (ImGui::Checkbox("Enable vsync", &gCvarGraphicsVSync.mValue))
        {
            gCvarGraphicsVSync.SetModified();
        }
        if (ImGui::Checkbox("Fullscreen", &gCvarGraphicsFullscreen.mValue))
        {
            gCvarGraphicsFullscreen.SetModified();
        }

        ImGui::HorzSpacing();

        { // choose desired framerate
            static const char* framerates_str[] = {"24", "30", "60", "120", "240"};
            static int framerates[] = {24, 30, 60, 120, 240};
            static int framerate_index = 3;
            if (ImGui::BeginCombo("Framerate", framerates_str[framerate_index]))
            {
                for (int n = 0; n < IM_ARRAYSIZE(framerates_str); ++n)
                {
                    bool is_selected = (n == framerate_index);
                    if (ImGui::Selectable(framerates_str[n], is_selected))
                    {
                        framerate_index = n;
                        gTimeManager.SetMaxFramerate(framerates[framerate_index] * 1.0f);
                    }
                    if (is_selected)
                    {
                        ImGui::SetItemDefaultFocus();
                    }
                }
                ImGui::EndCombo();
            }
        }
    }

    ImGui::End();
}

void GameCheatsWindow::CreateCarNearby(VehicleInfo* carStyle, Pedestrian* pedestrian)
{
    if (carStyle == nullptr || pedestrian == nullptr)
        return;

    glm::vec3 currPosition = pedestrian->mTransform.mPosition;
    currPosition.x += 0.5f;
    currPosition.z += 0.5f;

    Vehicle* vehicle = gGameObjectsManager.CreateVehicle(currPosition, cxx::angle_t {}, carStyle);
    debug_assert(vehicle);

    if (vehicle)
    {
        vehicle->mObjectFlags = (vehicle->mObjectFlags | GameObjectFlags_Traffic);
    }
}

void GameCheatsWindow::CreatePowerupNearby(ePowerupType powerupType, int amount, bool isInCrate, Pedestrian* pedestrian)
{
    Vehicle* car = pedestrian->GetControlledCar();
    glm::vec3 position;
    if (!FindFreeBlockNearby(car ? car->mTransform.mPosition : pedestrian->mTransform.mPosition, position))
    {
        gCarnageGame.mHumanPlayers[0]->mHUD.ShowBigFontMessage("NO FREE BLOCK!", FontRemap_Red);
        return;
    }

    if (isInCrate)
    {
        gGameObjectsManager.CreateCrate(position, powerupType, amount);
    }
    else
    {
        gGameObjectsManager.CreatePowerup(position, powerupType, amount);
    }
}

bool GameCheatsWindow::FindFreeBlockNearby(const glm::vec3& position, glm::vec3& outPosition) const
{
    const glm::vec2 crateHalfSize (Convert::PixelsToMeters(16));
    const glm::ivec3 center = Convert::MetersToMapUnits(position);
    for (int distance = 1; distance <= 3; ++distance)
    for (int offsety = -distance; offsety <= distance; ++offsety)
    for (int offsetx = -distance; offsetx <= distance; ++offsetx)
    {
        const glm::ivec3 block (center.x + offsetx, center.z + offsety, center.y);
        const bool isNearer = std::max(std::abs(offsetx), std::abs(offsety)) < distance; // already checked
        if (isNearer || !gGameMap.IsWalkableBlock(block.x, block.y, block.z))
            continue;

        outPosition = Convert::MapBlockToMeters(block);
        PhysicsQueryResult queryResult;
        gPhysics.QueryObjectsWithinBox(glm::vec2(outPosition.x, outPosition.z), crateHalfSize, queryResult,
            CollisionGroup_Car | CollisionGroup_Obstacle);
        if (queryResult.IsNull())
        {
            outPosition.y = gGameMap.GetHeightAtPosition(outPosition);
            return true;
        }
    }
    return false;
}