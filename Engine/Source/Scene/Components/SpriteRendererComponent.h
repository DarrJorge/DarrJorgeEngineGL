#pragma once

#include "Component.h"

#include <glm/glm.hpp>
#include <memory>

namespace DarrJorge
{
class ITexture;

// A textured or solid-colour quad drawn in the transparent 2D pass; size comes from the TransformComponent scale.
class SpriteRendererComponent : public ComponentBase<SpriteRendererComponent>
{
public:
    explicit SpriteRendererComponent(std::shared_ptr<ITexture> texture = nullptr, const glm::vec4& color = glm::vec4{1.0f}, int layer = 0);

    // nullptr means a solid quad of color().
    [[nodiscard]] ITexture* texture() const { return m_texture.get(); }
    void setTexture(std::shared_ptr<ITexture> texture) { m_texture = std::move(texture); }

    [[nodiscard]] const glm::vec4& color() const { return m_color; }
    void setColor(const glm::vec4& color) { m_color = color; }

    // Higher layers are drawn later, i.e. on top.
    [[nodiscard]] int layer() const { return m_layer; }
    void setLayer(int layer) { m_layer = layer; }

    [[nodiscard]] std::string_view typeName() const override { return "SpriteRenderer"; }

private:
    std::shared_ptr<ITexture> m_texture;
    glm::vec4 m_color;
    int m_layer;
};
}  // namespace DarrJorge
