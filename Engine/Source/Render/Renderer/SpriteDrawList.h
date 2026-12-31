#pragma once

#include <vector>

namespace DarrJorge
{
class SpriteRendererComponent;
class TransformComponent;

struct SpriteDrawItem
{
    const SpriteRendererComponent* sprite{nullptr};
    const TransformComponent* transform{nullptr};
};

// Orders by layer ascending; sprites in the same layer keep their scene order.
void sortSpritesByLayer(std::vector<SpriteDrawItem>& items);
}  // namespace DarrJorge
