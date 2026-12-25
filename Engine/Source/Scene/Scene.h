#pragma once

#include <vector>
#include <memory>

#include "Event/InputEvent.h"

namespace DarrJorge
{
class Entity;
class CameraComponent;
class LightComponent;
class IPhysicsWorld;

class Scene
{
public:
    Scene();
    ~Scene();

    void addObject(std::shared_ptr<Entity> entity);
    void update(float deltaTime);

    [[nodiscard]] const std::vector<std::shared_ptr<Entity>>& entities() const;

    void setActiveCamera(std::shared_ptr<Entity> cameraEntity);
    [[nodiscard]] CameraComponent* activeCamera() const;

    void onResize(int width, int height);
    void onKeyEvent(Key key, KeyAction action);
    void onMouseMove(double x, double y);
    void onMouseButton(MouseButton button, KeyAction action);

    void setActiveLight(std::shared_ptr<Entity> lightEntity);
    [[nodiscard]] LightComponent* activeLight() const;

    [[nodiscard]] IPhysicsWorld& physicsWorld();

private:
    // Declared before the entities so it is destroyed after their RigidBodyComponents release their bodies.
    std::unique_ptr<IPhysicsWorld> m_physicsWorld;

    std::vector<std::shared_ptr<Entity>> m_entities;
    std::shared_ptr<Entity> m_activeCameraEntity;
    std::shared_ptr<Entity> m_lightEntity;
};
};