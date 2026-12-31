#include <gtest/gtest.h>

#include "Render/Renderer/SpriteDrawList.h"
#include "Scene/Components/SpriteRendererComponent.h"

#include <vector>

using namespace DarrJorge;

TEST(SpriteSortingTest, SortsByLayerAscending)
{
    const SpriteRendererComponent top(nullptr, glm::vec4{1.0f}, 5);
    const SpriteRendererComponent bottom(nullptr, glm::vec4{1.0f}, -1);
    const SpriteRendererComponent middle(nullptr, glm::vec4{1.0f}, 2);

    std::vector<SpriteDrawItem> items{{&top}, {&bottom}, {&middle}};
    sortSpritesByLayer(items);

    EXPECT_EQ(items[0].sprite, &bottom);
    EXPECT_EQ(items[1].sprite, &middle);
    EXPECT_EQ(items[2].sprite, &top);
}

TEST(SpriteSortingTest, KeepsSceneOrderWithinLayer)
{
    const SpriteRendererComponent firstInLayer(nullptr, glm::vec4{1.0f}, 1);
    const SpriteRendererComponent background(nullptr, glm::vec4{1.0f}, 0);
    const SpriteRendererComponent secondInLayer(nullptr, glm::vec4{1.0f}, 1);
    const SpriteRendererComponent thirdInLayer(nullptr, glm::vec4{1.0f}, 1);

    std::vector<SpriteDrawItem> items{{&firstInLayer}, {&background}, {&secondInLayer}, {&thirdInLayer}};
    sortSpritesByLayer(items);

    EXPECT_EQ(items[0].sprite, &background);
    EXPECT_EQ(items[1].sprite, &firstInLayer);
    EXPECT_EQ(items[2].sprite, &secondInLayer);
    EXPECT_EQ(items[3].sprite, &thirdInLayer);
}
