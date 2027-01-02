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

    // Added immediately outside update(); during update() (e.g. a component spawning a bullet) the entity is
    // queued and joins the scene at the end of that update, so the entity loop is never invalidated.
    void addObject(std::shared_ptr<Entity> entity);
    // Deferred: the entity is destroyed at the end of the next update(), so it is safe to call from a component's update().
    void removeObject(const Entity& entity);
    void update(float deltaTime);

    [[nodiscard]] const std::vector<std::shared_ptr<Entity>>& entities() const;

    void setActiveCamera(std::shared_ptr<Entity> cameraEntity);
    [[nodiscard]] CameraComponent* activeCamera() const;

    void onResize(int width, int height);
    void onKeyEvent(Key key, KeyAction action);
    void onMouseMove(double x, double y);
    void onMouseButton(MouseButton button, KeyAction action);
    void onMouseScroll(double yOffset);

    void setActiveLight(std::shared_ptr<Entity> lightEntity);
    [[nodiscard]] LightComponent* activeLight() const;

    [[nodiscard]] IPhysicsWorld& physicsWorld();

private:
    void flushPendingAdditions();
    void flushPendingRemovals();

private:
    // Declared before the entities so it is destroyed after their RigidBodyComponents release their bodies.
    std::unique_ptr<IPhysicsWorld> m_physicsWorld;

    std::vector<std::shared_ptr<Entity>> m_entities;
    std::shared_ptr<Entity> m_activeCameraEntity;
    std::shared_ptr<Entity> m_lightEntity;

    bool m_isUpdating{false};
    std::vector<std::shared_ptr<Entity>> m_pendingAdditions;
    std::vector<const Entity*> m_pendingRemoval;
};
};  // namespace DarrJorge