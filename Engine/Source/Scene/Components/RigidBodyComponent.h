#pragma once

#include "Component.h"
#include "Physics/IPhysicsWorld.h"

namespace DarrJorge
{
class TransformComponent;

class RigidBodyComponent : public ComponentBase<RigidBodyComponent>
{
public:
    RigidBodyComponent(IPhysicsWorld& world, const RigidBodyDesc& desc);
    ~RigidBodyComponent() override;

    RigidBodyComponent(const RigidBodyComponent&) = delete;
    RigidBodyComponent& operator=(const RigidBodyComponent&) = delete;

    void update(float deltaTime) override;

    [[nodiscard]] PhysicsBodyId bodyId() const { return m_bodyId; }
    [[nodiscard]] std::string_view typeName() const override { return "RigidBody"; }

private:
    IPhysicsWorld& m_world;
    PhysicsBodyId m_bodyId;

    TransformComponent* m_transform{nullptr};
};
}  // namespace DarrJorge
