#include "Scene.h"
#include "Entity.h"
#include "Components/CameraComponent.h"
#include "Components/CameraControllerComponent.h"
#include "Components/LightComponent.h"
#include "Physics/IPhysicsWorld.h"
#include "Physics/PhysicsWorldFactory.h"

#include <algorithm>
#include <iterator>
#include <utility>

using namespace DarrJorge;

Scene::Scene() : m_physicsWorld(PhysicsWorldFactory::Create()) {}

Scene::~Scene() = default;

void Scene::addObject(std::shared_ptr<Entity> entity)
{
    if (!entity) return;

    if (m_isUpdating)
    {
        m_pendingAdditions.push_back(std::move(entity));
        return;
    }

    m_entities.push_back(std::move(entity));
}

void Scene::removeObject(const Entity& entity)
{
    if (std::ranges::find(m_pendingRemoval, &entity) != m_pendingRemoval.end()) return;

    m_pendingRemoval.push_back(&entity);
}

const std::vector<std::shared_ptr<Entity>>& Scene::entities() const
{
    return m_entities;
}

void Scene::update(float deltaTime)
{
    m_physicsWorld->step(deltaTime);

    m_isUpdating = true;
    for (const auto& entity : m_entities)
    {
        entity->update(deltaTime);
    }
    m_isUpdating = false;

    // Additions first, so an entity both spawned and removed in the same frame is removed too.
    flushPendingAdditions();
    flushPendingRemovals();
}

void Scene::flushPendingAdditions()
{
    if (m_pendingAdditions.empty()) return;

    std::ranges::move(m_pendingAdditions, std::back_inserter(m_entities));
    m_pendingAdditions.clear();
}

void Scene::flushPendingRemovals()
{
    if (m_pendingRemoval.empty()) return;

    // Taken out first so a destructor that calls removeObject() does not modify the list being processed.
    const std::vector<const Entity*> pending = std::exchange(m_pendingRemoval, {});
    const auto isPending = [&pending](const Entity* entity) { return std::ranges::find(pending, entity) != pending.end(); };

    if (m_activeCameraEntity && isPending(m_activeCameraEntity.get()))
    {
        m_activeCameraEntity.reset();
    }

    if (m_lightEntity && isPending(m_lightEntity.get()))
    {
        m_lightEntity.reset();
    }

    // Unknown entities are simply not matched, so removing one is a no-op.
    std::erase_if(m_entities, [&](const std::shared_ptr<Entity>& entity) { return isPending(entity.get()); });
}

void Scene::setActiveCamera(std::shared_ptr<Entity> cameraEntity)
{
    m_activeCameraEntity = std::move(cameraEntity);
}

CameraComponent* Scene::activeCamera() const
{
    return m_activeCameraEntity ? m_activeCameraEntity->getComponent<CameraComponent>() : nullptr;
}

void Scene::onResize(int width, int height)
{
    if (auto* camera = activeCamera())
    {
        const float aspect = height > 0 ? static_cast<float>(width) / static_cast<float>(height) : 1.0;
        camera->setAspectRatio(aspect);
    }
}

void Scene::onKeyEvent(Key key, KeyAction action)
{
    if (auto* camera = activeCamera())
    {
        if (auto* controller = camera->owner()->getComponent<CameraControllerComponent>())
        {
            controller->onKeyEvent(key, action);
        }
    }
}

void Scene::onMouseMove(double x, double y)
{
    if (auto* camera = activeCamera())
    {
        if (auto* controller = camera->owner()->getComponent<CameraControllerComponent>())
        {
            controller->onMouseMove(x, y);
        }
    }
}

void Scene::onMouseButton(MouseButton button, KeyAction action)
{
    if (auto* camera = activeCamera())
    {
        if (auto* controller = camera->owner()->getComponent<CameraControllerComponent>())
        {
            controller->onMouseButton(button, action);
        }
    }
}

void Scene::onMouseScroll(double yOffset)
{
    if (auto* camera = activeCamera())
    {
        if (auto* controller = camera->owner()->getComponent<CameraControllerComponent>())
        {
            controller->onMouseScroll(yOffset);
        }
    }
}

void Scene::setActiveLight(std::shared_ptr<Entity> lightEntity)
{
    m_lightEntity = std::move(lightEntity);
}

LightComponent* Scene::activeLight() const
{
    return m_lightEntity ? m_lightEntity->getComponent<LightComponent>() : nullptr;
}

IPhysicsWorld& Scene::physicsWorld()
{
    return *m_physicsWorld;
}
