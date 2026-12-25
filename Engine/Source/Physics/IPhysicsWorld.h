#pragma once

#include "Core/Types.h"
#include <glm/glm.hpp>

namespace DarrJorge
{
struct PhysicsBodyId
{
    static constexpr uint32 c_invalidValue = 0xFFFFFFFF;
    uint32 value = c_invalidValue;
    [[nodiscard]] bool isValid() const { return value != c_invalidValue; }
};

struct BoxShapeDesc
{
    glm::vec3 halfExtents{0.5f};
};

struct RigidBodyDesc
{
    BoxShapeDesc shape;
    glm::vec3 position{0.0f};
    glm::vec3 rotationEuler{0.0f};
    float mass = 1.0f;
    bool isStatic = false;
};

class IPhysicsWorld
{
public:
    virtual ~IPhysicsWorld() = default;

    virtual void step(float deltaTime) = 0;

    virtual PhysicsBodyId createBody(const RigidBodyDesc& desc) = 0;
    virtual void destroyBody(PhysicsBodyId id) = 0;

    virtual void getBodyTransform(PhysicsBodyId id, glm::vec3& outPosition, glm::vec3& outRotationEuler) const = 0;
};
}  // namespace DarrJorge
