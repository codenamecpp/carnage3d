#pragma once

class AiCharacterController;
class DebugRenderer;

// Artificial Intelligence manager class
class AiManager final: public cxx::noncopyable
{
public:
    AiManager();

    // Update all ai character controllers
    void UpdateFrame();
    void DebugDraw(DebugRenderer& debugRender);

    // Characters near point run away
    // @param dangerPedestrian: Optional, characters run away from this pedestrian or its car, not from point
    void ScarePedestrians(const glm::vec3& point, Pedestrian* dangerPedestrian);

    // Create ai controller for character
    // @param pedestrian: Character to control
    AiCharacterController* CreateAiController(Pedestrian* pedestrian);

    // @returns null when pedestrian is null or has no ai controller
    static AiCharacterController* GetAiController(const Pedestrian* pedestrian);

    // Destroy ai character controller
    void ReleaseAiControllers();
    void ReleaseAiController(AiCharacterController* controller);

private:
    std::vector<AiCharacterController*> mCharacterControllers;
};

extern AiManager gAiManager;