#include <gtest/gtest.h>

#include "Scene/Camera.h"

#include <glm/glm.hpp>

using namespace DarrJorge;

namespace
{
constexpr float c_tolerance = 1e-5f;

// Camera looks down -Z from its position, so a point at depth -distance in view space lies in front of it.
glm::vec2 toNdc(const Camera& camera, const glm::vec3& worldPoint)
{
    const glm::vec4 clip = camera.projectionMatrix() * camera.viewMatrix() * glm::vec4(worldPoint, 1.0f);
    return glm::vec2(clip) / clip.w;
}
}  // namespace

TEST(CameraTest, DefaultsToPerspective)
{
    const Camera camera;
    EXPECT_EQ(camera.projectionType(), ProjectionType::Perspective);
}

TEST(CameraTest, OrthographicMapsVisibleAreaEdgesToNdcBounds)
{
    Camera camera;
    camera.setPosition({0.0f, 0.0f, 10.0f});
    camera.setOrthographic(5.0f, 2.0f, 0.1f, 100.0f);

    EXPECT_EQ(camera.projectionType(), ProjectionType::Orthographic);

    // halfHeight = 5, aspect = 2 -> visible area is x in [-10, 10], y in [-5, 5].
    const glm::vec2 topRight = toNdc(camera, {10.0f, 5.0f, 0.0f});
    EXPECT_NEAR(topRight.x, 1.0f, c_tolerance);
    EXPECT_NEAR(topRight.y, 1.0f, c_tolerance);

    const glm::vec2 bottomLeft = toNdc(camera, {-10.0f, -5.0f, 0.0f});
    EXPECT_NEAR(bottomLeft.x, -1.0f, c_tolerance);
    EXPECT_NEAR(bottomLeft.y, -1.0f, c_tolerance);
}

TEST(CameraTest, OrthographicIgnoresDepthForSize)
{
    Camera camera;
    camera.setPosition({0.0f, 0.0f, 10.0f});
    camera.setOrthographic(5.0f, 1.0f, 0.1f, 100.0f);

    const glm::vec2 near = toNdc(camera, {5.0f, 5.0f, 5.0f});
    const glm::vec2 far = toNdc(camera, {5.0f, 5.0f, -50.0f});
    EXPECT_NEAR(near.x, far.x, c_tolerance);
    EXPECT_NEAR(near.y, far.y, c_tolerance);
}

TEST(CameraTest, AspectRatioChangeKeepsOrthographicAndWidensX)
{
    Camera camera;
    camera.setPosition({0.0f, 0.0f, 10.0f});
    camera.setOrthographic(5.0f, 1.0f, 0.1f, 100.0f);

    camera.setAspectRatio(2.0f);

    EXPECT_EQ(camera.projectionType(), ProjectionType::Orthographic);

    const glm::vec2 edge = toNdc(camera, {10.0f, 5.0f, 0.0f});
    EXPECT_NEAR(edge.x, 1.0f, c_tolerance);
    EXPECT_NEAR(edge.y, 1.0f, c_tolerance);
}

TEST(CameraTest, SetPerspectiveSwitchesBackFromOrthographic)
{
    Camera camera;
    camera.setOrthographic(5.0f, 1.0f, 0.1f, 100.0f);
    camera.setPerspective(45.0f, 1.0f, 0.1f, 100.0f);

    EXPECT_EQ(camera.projectionType(), ProjectionType::Perspective);
}

TEST(CameraTest, OrthoHalfHeightChangesVisibleArea)
{
    Camera camera;
    camera.setPosition({0.0f, 0.0f, 10.0f});
    camera.setOrthographic(5.0f, 1.0f, 0.1f, 100.0f);

    camera.setOrthoHalfHeight(2.0f);

    EXPECT_EQ(camera.projectionType(), ProjectionType::Orthographic);
    EXPECT_FLOAT_EQ(camera.orthoHalfHeight(), 2.0f);

    const glm::vec2 edge = toNdc(camera, {2.0f, 2.0f, 0.0f});
    EXPECT_NEAR(edge.x, 1.0f, c_tolerance);
    EXPECT_NEAR(edge.y, 1.0f, c_tolerance);
}

TEST(CameraTest, YawPitchGettersReflectSetter)
{
    Camera camera;
    camera.setYawPitch(30.0f, -20.0f);

    EXPECT_FLOAT_EQ(camera.yaw(), 30.0f);
    EXPECT_FLOAT_EQ(camera.pitch(), -20.0f);
}
