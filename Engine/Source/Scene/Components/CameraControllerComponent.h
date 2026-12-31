#pragma once

#include "Component.h"
#include "Event/InputEvent.h"

#include <array>
#include <glm/glm.hpp>

namespace DarrJorge
{
class CameraComponent;

class CameraControllerComponent : public ComponentBase<CameraControllerComponent>
{
public:
    explicit CameraControllerComponent(float moveSpeed = 3.0f, float lookSensitivity = 0.1f);

    void update(float deltaTime) override;

    void onKeyEvent(Key key, KeyAction action);
    void onMouseMove(double x, double y);
    void onMouseButton(MouseButton button, KeyAction action);
    // Zooms an orthographic camera; ignored for perspective.
    void onMouseScroll(double yOffset);

    [[nodiscard]] std::string_view typeName() const override { return "CameraController"; }

private:
    CameraComponent* camera();

    void updatePerspective(CameraComponent& camera, float deltaTime);
    void updateOrthographic(CameraComponent& camera, float deltaTime);

private:
    float m_moveSpeed;
    float m_lookSensitivity;

    std::array<bool, static_cast<size_t>(Key::Count)> m_keyDown{};

    bool m_hasLastMouse = false;
    double m_lastMouseX = 0.0;
    double m_lastMouseY = 0.0;

    bool m_isFlying = false;

    CameraComponent* m_cameraComponent{nullptr};
};
}  // namespace DarrJorge
