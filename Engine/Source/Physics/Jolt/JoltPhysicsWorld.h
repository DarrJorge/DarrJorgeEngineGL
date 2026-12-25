#pragma once

#include "Physics/IPhysicsWorld.h"

#include <memory>

namespace DarrJorge
{
class JoltPhysicsWorld : public IPhysicsWorld
{
public:
    JoltPhysicsWorld();
    ~JoltPhysicsWorld() override;

    void step(float deltaTime) override;

    PhysicsBodyId createBody(const RigidBodyDesc& desc) override;
    void destroyBody(PhysicsBodyId id) override;

    void getBodyTransform(PhysicsBodyId id, glm::vec3& outPosition, glm::vec3& outRotationEuler) const override;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};
}  // namespace DarrJorge
