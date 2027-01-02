#pragma once
#include <glm/glm.hpp>
#include <vector>
#include <unordered_map>

constexpr float SCameraHeight = 1.62f;
constexpr float SCameraDistance = 5.0f;

struct ClientEntityData {
    uint64_t ID;
    glm::dvec3 pos;
    float rot;
};

class ClientEntityManager {
public:
    glm::dvec3 playerPos = glm::dvec3(0.0);
    float playerRot = 0.0f;

    int64_t CurrentChunkX = 0, CurrentChunkY = 0, CurrentChunkZ = 0;

    glm::vec3 CameraPivotPosition = glm::vec3(0.0f);

    float CamRotationYaw = 0.0f;
    float CamRotationPitch = 0.0f;

    glm::mat4 GetViewMatrix();
    glm::vec3 GetCameraPosition();
    void InterpolateCamera(float DeltaTime);

    void ProcessMouseInput(float xoffset, float yoffset);
    float MouseSensitivity = 0.5f;

    std::vector<ClientEntityData> otherEntities;
    std::unordered_map<uint64_t, size_t> EntityIDToIndex;
    void RenderOtherEntities();
};