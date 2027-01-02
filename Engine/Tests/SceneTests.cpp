#include <gtest/gtest.h>

#include "Physics/IPhysicsWorld.h"
#include "Scene/Scene.h"
#include "Scene/Entity.h"
#include "Scene/Components/CameraComponent.h"
#include "Scene/Components/RigidBodyComponent.h"
#include "Scene/Components/TransformComponent.h"

#include <algorithm>

using namespace DarrJorge;

namespace
{
constexpr float c_frameTime = 1.0f / 60.0f;

class CountingComponent : public ComponentBase<CountingComponent>
{
public:
    void update(float) override { ++updates; }
    [[nodiscard]] std::string_view typeName() const override { return "Counting"; }

    int updates = 0;
};

class SelfRemovingComponent : public ComponentBase<SelfRemovingComponent>
{
public:
    explicit SelfRemovingComponent(Scene& scene) : m_scene(scene) {}

    void update(float) override { m_scene.removeObject(*owner()); }
    [[nodiscard]] std::string_view typeName() const override { return "SelfRemoving"; }

private:
    Scene& m_scene;
};

std::shared_ptr<Entity> addEntity(Scene& scene, std::string name)
{
    auto entity = std::make_shared<Entity>();
    entity->setName(std::move(name));
    scene.addObject(entity);
    return entity;
}

bool contains(const Scene& scene, const std::weak_ptr<Entity>& entity)
{
    const auto locked = entity.lock();
    return locked && std::ranges::find(scene.entities(), locked) != scene.entities().end();
}
}  // namespace

TEST(SceneTest, RemovedEntityIsDestroyedAfterUpdate)
{
    Scene scene;
    std::weak_ptr<Entity> entity = addEntity(scene, "Doomed");

    scene.removeObject(*entity.lock());

    EXPECT_TRUE(contains(scene, entity)) << "Removal must be deferred until update()";

    scene.update(c_frameTime);

    EXPECT_TRUE(entity.expired());
    EXPECT_TRUE(scene.entities().empty());
}

TEST(SceneTest, EntityCanRemoveItselfDuringUpdate)
{
    Scene scene;

    auto before = addEntity(scene, "Before");
    auto& beforeCounter = before->addComponent<CountingComponent>();

    std::weak_ptr<Entity> selfRemoving;
    {
        auto entity = addEntity(scene, "SelfRemoving");
        entity->addComponent<SelfRemovingComponent>(scene);
        selfRemoving = entity;
    }

    auto after = addEntity(scene, "After");
    auto& afterCounter = after->addComponent<CountingComponent>();

    scene.update(c_frameTime);

    EXPECT_TRUE(selfRemoving.expired());
    EXPECT_EQ(scene.entities().size(), 2u);
    EXPECT_EQ(beforeCounter.updates, 1);
    EXPECT_EQ(afterCounter.updates, 1) << "Entities after the removed one must still be updated in the same frame";
}

TEST(SceneTest, RemovingActiveCameraClearsIt)
{
    Scene scene;
    auto cameraEntity = addEntity(scene, "Camera");
    cameraEntity->addComponent<CameraComponent>();
    scene.setActiveCamera(cameraEntity);

    ASSERT_NE(scene.activeCamera(), nullptr);

    std::weak_ptr<Entity> weakCamera = cameraEntity;
    scene.removeObject(*cameraEntity);
    cameraEntity.reset();
    scene.update(c_frameTime);

    EXPECT_EQ(scene.activeCamera(), nullptr);
    EXPECT_TRUE(weakCamera.expired()) << "Scene must not keep a removed camera alive";
}

TEST(SceneTest, RemovingTwiceOrUnknownEntityIsHarmless)
{
    Scene scene;
    auto kept = addEntity(scene, "Kept");
    std::weak_ptr<Entity> removed = addEntity(scene, "Removed");

    Entity unknown;

    scene.removeObject(*removed.lock());
    scene.removeObject(*removed.lock());
    scene.removeObject(unknown);
    scene.update(c_frameTime);

    EXPECT_TRUE(removed.expired());
    ASSERT_EQ(scene.entities().size(), 1u);
    EXPECT_EQ(scene.entities().front(), kept);
}

TEST(SceneTest, RemovingRigidBodyEntityDestroysPhysicsBody)
{
    Scene scene;

    auto entity = addEntity(scene, "Body");
    entity->addComponent<TransformComponent>();
    const RigidBodyDesc desc{.shape = {glm::vec3{0.5f}}, .position = {0.0f, 5.0f, 0.0f}, .mass = 1.0f, .isStatic = false};
    const PhysicsBodyId bodyId = entity->addComponent<RigidBodyComponent>(scene.physicsWorld(), desc).bodyId();
    ASSERT_TRUE(bodyId.isValid());

    glm::vec3 position{0.0f};
    glm::vec3 rotation{0.0f};
    scene.physicsWorld().getBodyTransform(bodyId, position, rotation);
    EXPECT_GT(position.y, 4.0f);

    scene.removeObject(*entity);
    entity.reset();
    scene.update(c_frameTime);

    // A destroyed body is no longer found; the backend reports a zero transform instead of the old one.
    position = glm::vec3{1.0f};
    scene.physicsWorld().getBodyTransform(bodyId, position, rotation);
    EXPECT_EQ(position, glm::vec3{0.0f});
}

namespace
{
class SpawningComponent : public ComponentBase<SpawningComponent>
{
public:
    SpawningComponent(Scene& scene, int count, bool removeSpawned) : m_scene(scene), m_count(count), m_removeSpawned(removeSpawned) {}

    void update(float) override
    {
        for (int i = 0; i < m_count; ++i)
        {
            auto bullet = std::make_shared<Entity>();
            bullet->setName("Bullet");
            bullet->addComponent<CountingComponent>();
            m_scene.addObject(bullet);
            spawned.push_back(bullet);
            sizesAfterAdd.push_back(m_scene.entities().size());

            if (m_removeSpawned) m_scene.removeObject(*bullet);
        }
    }

    [[nodiscard]] std::string_view typeName() const override { return "Spawning"; }

    std::vector<std::weak_ptr<Entity>> spawned;
    std::vector<size_t> sizesAfterAdd;

private:
    Scene& m_scene;
    int m_count;
    bool m_removeSpawned;
};
}  // namespace

TEST(SceneTest, EntitiesAddedDuringUpdateJoinAfterTheLoop)
{
    Scene scene;
    auto spawner = addEntity(scene, "Spawner");
    // Enough additions to force the entity vector to reallocate mid-loop if they were not deferred.
    auto& spawning = spawner->addComponent<SpawningComponent>(scene, 64, false);

    scene.update(c_frameTime);

    // The vector being iterated must not change while the loop runs (growing it could reallocate under the loop).
    for (const size_t size : spawning.sizesAfterAdd)
    {
        EXPECT_EQ(size, 1u);
    }

    ASSERT_EQ(scene.entities().size(), 65u);
    ASSERT_EQ(spawning.spawned.size(), 64u);

    // Spawned entities join at the end of the frame, so they are first updated on the next one.
    const auto bullet = spawning.spawned.front().lock();
    ASSERT_NE(bullet, nullptr);
    EXPECT_EQ(bullet->getComponent<CountingComponent>()->updates, 0);

    spawner->removeComponent<SpawningComponent>();
    scene.update(c_frameTime);
    EXPECT_EQ(bullet->getComponent<CountingComponent>()->updates, 1);
}

TEST(SceneTest, EntitySpawnedAndRemovedInSameFrameIsDestroyed)
{
    Scene scene;
    auto spawner = addEntity(scene, "Spawner");
    auto& spawning = spawner->addComponent<SpawningComponent>(scene, 1, true);

    scene.update(c_frameTime);

    EXPECT_TRUE(spawning.spawned.front().expired());
    EXPECT_EQ(scene.entities().size(), 1u);
}
