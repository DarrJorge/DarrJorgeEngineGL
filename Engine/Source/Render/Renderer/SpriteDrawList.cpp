#include "SpriteDrawList.h"
#include "Scene/Components/SpriteRendererComponent.h"

#include <algorithm>

using namespace DarrJorge;

void DarrJorge::sortSpritesByLayer(std::vector<SpriteDrawItem>& items)
{
    std::ranges::stable_sort(items, {}, [](const SpriteDrawItem& item) { return item.sprite->layer(); });
}
