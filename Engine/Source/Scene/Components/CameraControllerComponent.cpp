#include "CameraControllerComponent.h"
#include "CameraComponent.h"
#include "Scene/Entity.h"

#include <algorithm>
#include <cmath>

using namespace DarrJorge;

namespace
{
constexpr glm::vec3 c_worldUp{0.0f, 1.0f, 0.0f};

constexpr float c_referenceOrthoHalfHeight = 5.0f;
constexpr float c_orthoPanPerPixel = 0.004f;
constexpr float c_orthoZoomStep = 0.9f;
constexpr float c_minOrthoHalfHeight = 0.5f;
constexpr float c_maxOrthoHalfHeight = 100.0f;
}  // namespace

CameraControllerComponent::CameraControllerComponent(float moveSpeed, float lookSensitivity)
    : m_moveSpeed(moveSpeed), m_lookSensitivity(lookSensitivity)
{
}

CameraComponent* CameraControllerComponent::camera()
{
    if (!m_cameraComponent && owner())
    {
        m_cameraComponent = owner()->getComponent<CameraComponent>();
    }
    return m_cameraComponent;
}

void CameraControllerComponent::update(float deltaTime)
{
    if (!m_isFlying) return;

    auto* cameraComponent = camera();
    if (!cameraComponent) return;

    if (cameraComponent->isOrthographic())
    {
        updateOrthographic(*cameraComponent, deltaTime);
    }
    else
    {
        updatePerspective(*cameraComponent, deltaTime);
    }
}

void CameraControllerComponent::updatePerspective(CameraComponent& cameraComponent, float deltaTime)
{
    glm::vec3 move{0.0f};

    if (m_keyDown[static_cast<size_t>(Key::KeyW)]) move += cameraComponent.forward();
    if (m_keyDown[static_cast<size_t>(Key::KeyS)]) move -= cameraComponent.forward();
    if (m_keyDown[static_cast<size_t>(Key::KeyD)]) move += cameraComponent.right();
    if (m_keyDown[static_cast<size_t>(Key::KeyA)]) move -= cameraComponent.right();

    if (glm::length(move) > 0.0f)
    {
        cameraComponent.setPosition(cameraComponent.position() + glm::normalize(move) * m_moveSpeed * deltaTime);
    }
}

void CameraControllerComponent::updateOrthographic(CameraComponent& cameraComponent, float deltaTime)
{
    // Pan in the view plane: W/S move the view up/down instead of forward/back.
    glm::vec3 move{0.0f};

    if (m_keyDown[static_cast<size_t>(Key::KeyW)]) move += c_worldUp;
    if (m_keyDown[static_cast<size_t>(Key::KeyS)]) move -= c_worldUp;
    if (m_keyDown[static_cast<size_t>(Key::KeyD)]) move += cameraComponent.right();
    if (m_keyDown[static_cast<size_t>(Key::KeyA)]) move -= cameraComponent.right();

    if (glm::length(move) > 0.0f)
    {
        // Scale with zoom so panning feels the same at any orthographic size.
        const float speed = m_moveSpeed * cameraComponent.orthoHalfHeight() / c_referenceOrthoHalfHeight;
        cameraComponent.setPosition(cameraComponent.position() + glm::normalize(move) * speed * deltaTime);
    }
}

void CameraControllerComponent::onKeyEvent(Key key, KeyAction action)
{
    if (key == Key::Unknown || key == Key::Count) return;

    m_keyDown[static_cast<size_t>(key)] = (action == KeyAction::Pressed);
}

void CameraControllerComponent::onMouseMove(double x, double y)
{
    if (!m_isFlying) return;

    if (!m_hasLastMouse)
    {
        m_lastMouseX = x;
        m_lastMouseY = y;
        m_hasLastMouse = true;
        return;
    }

    const float deltaX = static_cast<float>(x - m_lastMouseX);
    const float deltaY = static_cast<float>(y - m_lastMouseY);

    m_lastMouseX = x;
    m_lastMouseY = y;

    auto* cameraComponent = camera();
    if (!cameraComponent) return;

    if (cameraComponent->isOrthographic())
    {
        // Drag the view: content follows the mouse, so the camera moves the opposite way (screen Y points down).
        const float unitsPerPixel = cameraComponent->orthoHalfHeight() * c_orthoPanPerPixel;
        const glm::vec3 pan = -cameraComponent->right() * deltaX * unitsPerPixel + c_worldUp * deltaY * unitsPerPixel;
        cameraComponent->setPosition(cameraComponent->position() + pan);
    }
    else
    {
        cameraComponent->rotate(deltaX * m_lookSensitivity, -deltaY * m_lookSensitivity);
    }
}

void CameraControllerComponent::onMouseButton(MouseButton button, KeyAction action)
{
    if (button != MouseButton::Right) return;

    m_isFlying = (action == KeyAction::Pressed);
    m_hasLastMouse = false;  // re-prime on next move so entering fly mode doesn't snap the view
}

void CameraControllerComponent::onMouseScroll(double yOffset)
{
    auto* cameraComponent = camera();
    if (!cameraComponent || !cameraComponent->isOrthographic()) return;

    // Scrolling up zooms in (smaller visible area).
    const float zoom = std::pow(c_orthoZoomStep, static_cast<float>(yOffset));
    const float halfHeight = std::clamp(cameraComponent->orthoHalfHeight() * zoom, c_minOrthoHalfHeight, c_maxOrthoHalfHeight);
    cameraComponent->setOrthoHalfHeight(halfHeight);
}
