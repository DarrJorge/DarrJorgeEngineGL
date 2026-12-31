#include "SpriteRendererComponent.h"
#include "Render/RHI/ITexture.h"

using namespace DarrJorge;

SpriteRendererComponent::SpriteRendererComponent(std::shared_ptr<ITexture> texture, const glm::vec4& color, int layer)
    : m_texture(std::move(texture)), m_color(color), m_layer(layer)
{
}
