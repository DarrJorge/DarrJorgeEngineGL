#pragma once

#include "Component.h"
#include "Scene/Camera.h"

namespace DarrJorge
{
class CameraComponent : public ComponentBase<CameraComponent>
{
public:
    CameraComponent() = default;

    void setPosition(const glm::vec3& position);
    void setPerspective(float fovDegrees, float aspectRatio, float nearPlane, float farPlane);
    void setOrthographic(float halfHeight, float aspectRatio, float nearPlane, float farPlane);

    [[nodiscard]] bool isOrthographic() const;

    void setOrthoHalfHeight(float halfHeight);
    void setYawPitch(float yawDegrees, float pitchDegrees);

    [[nodiscard]] float yaw() const;
    [[nodiscard]] float pitch() const;
    [[nodiscard]] float fov() const;
    [[nodiscard]] float orthoHalfHeight() const;
    [[nodiscard]] float aspectRatio() const;
    [[nodiscard]] float nearPlane() const;
    [[nodiscard]] float farPlane() const;

    [[nodiscard]] const glm::mat4& viewMatrix() const;
    [[nodiscard]] const glm::mat4& projectionMatrix() const;

    void setAspectRatio(float aspectRatio);

    void rotate(float deltaYawDegrees, float deltaPitchDegrees);

    [[nodiscard]] const glm::vec3& position() const;
    [[nodiscard]] const glm::vec3& forward() const;
    [[nodiscard]] glm::vec3 right() const;

    [[nodiscard]] std::string_view typeName() const override { return "Camera"; }

private:
    Camera m_camera;
};
}  // namespace DarrJorge
