#include <gtest/gtest.h>

#include "Core/Utility.h"
#include "Scene/Entity.h"

#include <type_traits>

using namespace DarrJorge;

namespace
{
struct Pinned : NonMoveable
{
    int value = 0;
};

struct CopyOnly : NonCopyable
{
};
}  // namespace

// The guarantees are compile-time; the test only gives them a name in the test report.
TEST(UtilityTest, NonMoveableForbidsMoveAndCopy)
{
    static_assert(std::is_default_constructible_v<Pinned>);
    static_assert(!std::is_move_constructible_v<Pinned>);
    static_assert(!std::is_move_assignable_v<Pinned>);
    static_assert(!std::is_copy_constructible_v<Pinned>);
    static_assert(!std::is_copy_assignable_v<Pinned>);

    Pinned pinned;
    pinned.value = 1;
    EXPECT_EQ(pinned.value, 1);
}

TEST(UtilityTest, NonCopyableForbidsCopy)
{
    static_assert(std::is_default_constructible_v<CopyOnly>);
    static_assert(!std::is_copy_constructible_v<CopyOnly>);
    static_assert(!std::is_copy_assignable_v<CopyOnly>);
    SUCCEED();
}

TEST(UtilityTest, EntityHasStableAddress)
{
    static_assert(!std::is_move_constructible_v<Entity>);
    static_assert(!std::is_move_assignable_v<Entity>);
    static_assert(!std::is_copy_constructible_v<Entity>);
    SUCCEED();
}
