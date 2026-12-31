#include <gtest/gtest.h>

#include "Scene/Entity.h"
#include "Scene/Components/CameraComponent.h"
#include "Scene/Components/CameraControllerComponent.h"

using namespace DarrJorge;

namespace
{
struct CameraRig
{
    CameraRig()
    {
        camera = &entity.addComponent<CameraComponent>();
        controller = &entity.addComponent<CameraControllerComponent>();
        camera->setPosition({0.0f, 0.0f, 10.0f});
    }

    // Holding the right button and moving the mouse by (dx, dy) pixels; the first move only primes the position.
    void drag(double dx, double dy)
    {
        controller->onMouseButton(MouseButton::Right, KeyAction::Pressed);
        controller->onMouseMove(100.0, 100.0);
        controller->onMouseMove(100.0 + dx, 100.0 + dy);
        controller->onMouseButton(MouseButton::Right, KeyAction::Released);
    }

    Entity entity;
    CameraComponent* camera{nullptr};
    CameraControllerComponent* controller{nullptr};
};
}  // namespace

TEST(CameraControllerTest, ScrollZoomsOrthographicCameraWithinLimits)
{
    CameraRig rig;
    rig.camera->setOrthographic(5.0f, 1.0f, 0.1f, 100.0f);

    rig.controller->onMouseScroll(1.0);
    EXPECT_LT(rig.camera->orthoHalfHeight(), 5.0f) << "Scrolling up must zoom in";

    rig.controller->onMouseScroll(-2.0);
    EXPECT_GT(rig.camera->orthoHalfHeight(), 5.0f) << "Scrolling down must zoom out";

    rig.controller->onMouseScroll(1000.0);
    EXPECT_FLOAT_EQ(rig.camera->orthoHalfHeight(), 0.5f);

    rig.controller->onMouseScroll(-1000.0);
    EXPECT_FLOAT_EQ(rig.camera->orthoHalfHeight(), 100.0f);
}

TEST(CameraControllerTest, ScrollIsIgnoredInPerspective)
{
    CameraRig rig;
    const glm::mat4 projection = rig.camera->projectionMatrix();

    rig.controller->onMouseScroll(3.0);

    EXPECT_EQ(rig.camera->projectionMatrix(), projection);
    EXPECT_FALSE(rig.camera->isOrthographic());
}

TEST(CameraControllerTest, DragPansOrthographicCameraWithoutRotating)
{
    CameraRig rig;
    rig.camera->setOrthographic(5.0f, 1.0f, 0.1f, 100.0f);
    rig.camera->setYawPitch(-90.0f, 0.0f);

    rig.drag(50.0, 20.0);

    EXPECT_FLOAT_EQ(rig.camera->yaw(), -90.0f);
    EXPECT_FLOAT_EQ(rig.camera->pitch(), 0.0f);

    // Content follows the mouse: dragging right/down moves the camera left/up.
    EXPECT_LT(rig.camera->position().x, 0.0f);
    EXPECT_GT(rig.camera->position().y, 0.0f);
    EXPECT_FLOAT_EQ(rig.camera->position().z, 10.0f);
}

TEST(CameraControllerTest, DragRotatesPerspectiveCameraWithoutMoving)
{
    CameraRig rig;
    const float yawBefore = rig.camera->yaw();

    rig.drag(50.0, 0.0);

    EXPECT_NE(rig.camera->yaw(), yawBefore);
    EXPECT_EQ(rig.camera->position(), glm::vec3(0.0f, 0.0f, 10.0f));
}
