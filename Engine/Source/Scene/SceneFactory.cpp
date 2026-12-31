#include "SceneFactory.h"
#include "Scene.h"
#include "Entity.h"
#include "Components/CameraComponent.h"
#include "Components/TransformComponent.h"
#include "Components/MeshRendererComponent.h"
#include "Components/RotatorComponent.h"
#include "Components/CameraControllerComponent.h"
#include "Components/LightComponent.h"
#include "Components/RigidBodyComponent.h"
#include "Components/SpriteRendererComponent.h"
#include "Physics/IPhysicsWorld.h"
#include "Resource/MeshFactory.h"
#include "Resource/MaterialFactory.h"
#include "Resource/TextureFactory.h"
#include "EngineConfig.h"

#include <format>

using namespace DarrJorge;

namespace
{
void createCube(Scene& scene, const std::shared_ptr<Mesh>& mesh, const std::shared_ptr<Material>& material, const glm::vec3& position)
{
    std::shared_ptr<Entity> cube = std::make_shared<Entity>();
    cube->setName(std::format("Cube ({}, {})", static_cast<int>(position.x), static_cast<int>(position.z)));

    auto& transform = cube->addComponent<TransformComponent>();
    transform.setPosition(position);

    cube->addComponent<MeshRendererComponent>(mesh, material);
    // cube->addComponent<RotatorComponent>(glm::vec3{glm::radians(20.0f), glm::radians(45.0f), 0.0f});

    scene.addObject(cube);
}

void createPhysicsBox(
    Scene& scene, const std::shared_ptr<Mesh>& mesh, const std::shared_ptr<Material>& material, std::string name, const RigidBodyDesc& desc)
{
    std::shared_ptr<Entity> box = std::make_shared<Entity>();
    box->setName(std::move(name));

    auto& transform = box->addComponent<TransformComponent>();
    transform.setPosition(desc.position);
    transform.setRotationEuler(desc.rotationEuler);
    transform.setScale(desc.shape.halfExtents * 2.0f);

    box->addComponent<MeshRendererComponent>(mesh, material);
    box->addComponent<RigidBodyComponent>(scene.physicsWorld(), desc);

    scene.addObject(box);
}

void createSprite(Scene& scene, std::string name, std::shared_ptr<ITexture> texture, const glm::vec4& color, int layer,
    const glm::vec3& position, const glm::vec2& size)
{
    std::shared_ptr<Entity> sprite = std::make_shared<Entity>();
    sprite->setName(std::move(name));

    auto& transform = sprite->addComponent<TransformComponent>();
    transform.setPosition(position);
    transform.setScale({size, 1.0f});

    sprite->addComponent<SpriteRendererComponent>(std::move(texture), color, layer);

    scene.addObject(sprite);
}
}  // namespace

std::unique_ptr<Scene> SceneFactory::createDemoScene()
{
    auto scene = std::make_unique<Scene>();

    // TODO need replace begin
    auto mesh = MeshFactory::createCube();
    auto material = MaterialFactory::createDefault();

    constexpr float spacing = 3.0f;
    constexpr int gridExtent = 1;
    for (int x = -gridExtent; x <= gridExtent; ++x)
    {
        for (int z = -gridExtent; z <= gridExtent; ++z)
        {
            createCube(*scene, mesh, material, glm::vec3{x * spacing, 0.0f, z * spacing});
        }
    }

    createPhysicsBox(*scene, mesh, material, "Ground",
        RigidBodyDesc{.shape = {glm::vec3{5.0f, 0.25f, 5.0f}}, .position = {0.0f, -0.75f, 0.0f}, .mass = 0.0f, .isStatic = true});

    // Dropped into the gap between grid cubes, which have no colliders.
    createPhysicsBox(*scene, mesh, material, "FallingCube",
        RigidBodyDesc{.shape = {glm::vec3{0.5f}}, .position = {1.5f, 6.0f, 1.5f}, .rotationEuler = {0.4f, 0.3f, 0.2f}, .mass = 1.0f});

    // Sprites on a plane behind the cubes: flat panels in the 3D view, layered and partly transparent in the 2D view.
    const std::string texturesDir = std::string(ENGINE_RESOURCES_DIR) + "/Textures/";
    auto brick = TextureFactory::createFromFile(texturesDir + "brick.png");
    auto circle = TextureFactory::createFromFile(texturesDir + "circle.png");

    constexpr float spriteZ = -6.0f;
    // Added out of layer order on purpose: the renderer must sort them.
    createSprite(*scene, "Circle", circle, glm::vec4{1.0f, 0.85f, 0.2f, 1.0f}, 3, {1.5f, 2.5f, spriteZ}, {2.5f, 2.5f});
    createSprite(*scene, "RedSquare", nullptr, glm::vec4{0.9f, 0.2f, 0.2f, 1.0f}, 2, {-1.0f, 2.0f, spriteZ}, {3.0f, 3.0f});
    createSprite(*scene, "GhostSquare", nullptr, glm::vec4{0.2f, 0.4f, 1.0f, 0.5f}, 1, {0.0f, 1.5f, spriteZ}, {4.0f, 2.0f});
    // Tinted so the background does not blend in with the brick cubes.
    createSprite(*scene, "Background", brick, glm::vec4{0.55f, 0.6f, 0.75f, 1.0f}, 0, {0.0f, 2.0f, spriteZ}, {12.0f, 8.0f});

    std::shared_ptr<Entity> cameraEntity = std::make_shared<Entity>();
    cameraEntity->setName("Camera");

    auto& camera = cameraEntity->addComponent<CameraComponent>();
    camera.setPosition({0.0f, 2.0f, 8.0f});

    cameraEntity->addComponent<CameraControllerComponent>();
    scene->addObject(cameraEntity);
    scene->setActiveCamera(cameraEntity);

    std::shared_ptr<Entity> lightEntity = std::make_shared<Entity>();
    lightEntity->setName("Light");
    lightEntity->addComponent<LightComponent>();
    scene->addObject(lightEntity);
    scene->setActiveLight(lightEntity);
    // end

    return scene;
}
