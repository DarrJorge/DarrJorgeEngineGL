#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "Components/Component.h"
#include <Core/Utility.h>

namespace DarrJorge
{
class Mesh;
class MeshRendererComponent;

// Components keep a raw pointer to their owner (set in addComponent), so an Entity must stay at one address.
// Entities live behind std::shared_ptr; moving one would leave every component's owner() pointing at the old object.
class Entity : public NonMoveable
{
public:
    Entity() = default;
    ~Entity() = default;

public:
    template <typename T, typename... Args> T& addComponent(Args&&... args)
    {
        static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");

        auto component = std::make_unique<T>(std::forward<Args>(args)...);
        component->m_owner = this;
        T& result = *component;
        m_components[ComponentTypeIdGenerator::get<T>()] = std::move(component);
        return result;
    }

    template <typename T> T* getComponent()
    {
        static_assert(std::is_base_of_v<Component, T>);

        const auto it = m_components.find(ComponentTypeIdGenerator::get<T>());
        return it != m_components.end() ? static_cast<T*>(it->second.get()) : nullptr;
    }

    template <typename T> const T* getComponent() const
    {
        static_assert(std::is_base_of_v<Component, T>);

        const auto it = m_components.find(ComponentTypeIdGenerator::get<T>());
        return it != m_components.end() ? static_cast<T*>(it->second.get()) : nullptr;
    }

    template <typename T> [[nodiscard]] bool hasComponent() const { return getComponent<T>() != nullptr; }

    template <typename T> void removeComponent()
    {
        static_assert(std::is_base_of_v<Component, T>);

        m_components.erase(ComponentTypeIdGenerator::get<T>());
    }

    void update(float deltaTime);

    [[nodiscard]] std::vector<Component*> components() const
    {
        std::vector<Component*> result;
        result.reserve(m_components.size());
        for (const auto& [id, component] : m_components)
        {
            result.push_back(component.get());
        }
        return result;
    }

    void setName(std::string name) { m_name = std::move(name); }
    [[nodiscard]] const std::string& name() const { return m_name; }

private:
    std::unordered_map<ComponentTypeId, std::unique_ptr<Component>> m_components;
    std::string m_name;
};
}  // namespace DarrJorge