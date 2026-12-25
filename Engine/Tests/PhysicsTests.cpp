#include <gtest/gtest.h>

#include "Physics/IPhysicsWorld.h"
#include "Physics/PhysicsWorldFactory.h"
#include "Scene/Entity.h"
#include "Scene/Components/RigidBodyComponent.h"
#include "Scene/Components/TransformComponent.h"

using namespace DarrJorge;

namespace
{
constexpr float c_frameTime = 1.0f / 60.0f;

void simulate(IPhysicsWorld& world, float seconds)
{
    const int frames = static_cast<int>(seconds / c_frameTime);
    for (int i = 0; i < frames; ++i)
    {
        world.step(c_frameTime);
    }
}

RigidBodyDesc groundDesc()
{
    return RigidBodyDesc{.shape = {glm::vec3{5.0f, 0.5f, 5.0f}}, .position = {0.0f, 0.0f, 0.0f}, .mass = 0.0f, .isStatic = true};
}

RigidBodyDesc fallingBoxDesc()
{
    return RigidBodyDesc{.shape = {glm::vec3{0.5f}}, .position = {0.0f, 5.0f, 0.0f}, .mass = 1.0f, .isStatic = false};
}
}  // namespace

TEST(PhysicsWorldTest, DynamicBodyFallsUnderGravity)
{
    auto world = PhysicsWorldFactory::Create();
    const PhysicsBodyId body = world->createBody(fallingBoxDesc());
    ASSERT_TRUE(body.isValid());

    simulate(*world, 0.5f);

    glm::vec3 position;
    glm::vec3 rotation;
    world->getBodyTransform(body, position, rotation);
    EXPECT_LT(position.y, 5.0f);
}

TEST(PhysicsWorldTest, DynamicBodyRestsOnStaticGround)
{
    auto world = PhysicsWorldFactory::Create();
    ASSERT_TRUE(world->createBody(groundDesc()).isValid());
    const PhysicsBodyId body = world->createBody(fallingBoxDesc());

    simulate(*world, 3.0f);

    glm::vec3 position;
    glm::vec3 rotation;
    world->getBodyTransform(body, position, rotation);

    // Ground top is at y = 0.5, box half height is 0.5.
    EXPECT_NEAR(position.y, 1.0f, 0.05f);
    EXPECT_NEAR(position.x, 0.0f, 0.05f);
    EXPECT_NEAR(position.z, 0.0f, 0.05f);
}

TEST(PhysicsWorldTest, StaticBodyDoesNotMove)
{
    auto world = PhysicsWorldFactory::Create();
    RigidBodyDesc desc = groundDesc();
    desc.position = {1.0f, 2.0f, 3.0f};
    const PhysicsBodyId body = world->createBody(desc);

    simulate(*world, 1.0f);

    glm::vec3 position;
    glm::vec3 rotation;
    world->getBodyTransform(body, position, rotation);
    EXPECT_FLOAT_EQ(position.x, 1.0f);
    EXPECT_FLOAT_EQ(position.y, 2.0f);
    EXPECT_FLOAT_EQ(position.z, 3.0f);
}

TEST(PhysicsWorldTest, RotationRoundTripsThroughEuler)
{
    auto world = PhysicsWorldFactory::Create();
    RigidBodyDesc desc = groundDesc();
    desc.rotationEuler = {0.4f, 0.3f, 0.2f};
    const PhysicsBodyId body = world->createBody(desc);

    glm::vec3 position;
    glm::vec3 rotation;
    world->getBodyTransform(body, position, rotation);
    EXPECT_NEAR(rotation.x, 0.4f, 1e-4f);
    EXPECT_NEAR(rotation.y, 0.3f, 1e-4f);
    EXPECT_NEAR(rotation.z, 0.2f, 1e-4f);
}

TEST(PhysicsWorldTest, InvalidDynamicMassIsRejected)
{
    auto world = PhysicsWorldFactory::Create();
    RigidBodyDesc desc = fallingBoxDesc();
    desc.mass = 0.0f;

    EXPECT_FALSE(world->createBody(desc).isValid());
}

TEST(RigidBodyComponentTest, SyncsSimulatedTransformIntoTransformComponent)
{
    auto world = PhysicsWorldFactory::Create();

    Entity entity;
    auto& transform = entity.addComponent<TransformComponent>();
    transform.setPosition(fallingBoxDesc().position);
    entity.addComponent<RigidBodyComponent>(*world, fallingBoxDesc());

    simulate(*world, 0.5f);
    entity.update(c_frameTime);

    EXPECT_LT(transform.position().y, 5.0f);
}
