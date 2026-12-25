#include "RigidBodyComponent.h"
#include "TransformComponent.h"
#include "Scene/Entity.h"

using namespace DarrJorge;

RigidBodyComponent::RigidBodyComponent(IPhysicsWorld& world, const RigidBodyDesc& desc)
    : m_world(world), m_bodyId(world.createBody(desc))
{
}

RigidBodyComponent::~RigidBodyComponent()
{
    m_world.destroyBody(m_bodyId);
}

void RigidBodyComponent::update(float deltaTime)
{
    if (!m_bodyId.isValid()) return;

    if (!m_transform)
    {
        m_transform = owner()->getComponent<TransformComponent>();
        if (!m_transform) return;
    }

    glm::vec3 position;
    glm::vec3 rotationEuler;

    m_world.getBodyTransform(m_bodyId, position, rotationEuler);

    m_transform->setPosition(position);
    m_transform->setRotationEuler(rotationEuler);
}
