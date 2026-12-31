#pragma once

#include <glm/glm.hpp>

namespace DarrJorge
{
enum class ProjectionType
{
    Perspective,
    Orthographic
};

class Camera
{
public:
    Camera();

    [[nodiscard]] const glm::mat4& viewMatrix() const;
    [[nodiscard]] const glm::mat4& projectionMatrix() const;

    void setPosition(const glm::vec3& position);
    void setPerspective(float fovDegrees, float aspectRatio, float nearPlane, float farPlane);
    // halfHeight is half of the visible height in world units, so the view does not depend on window resolution.
    void setOrthographic(float halfHeight, float aspectRatio, float nearPlane, float farPlane);

    [[nodiscard]] ProjectionType projectionType() const { return m_projectionType; }

    // Changes only the orthographic size (zoom); the projection type is left as is.
    void setOrthoHalfHeight(float halfHeight);

    [[nodiscard]] float yaw() const { return m_yaw; }
    [[nodiscard]] float pitch() const { return m_pitch; }
    [[nodiscard]] float fov() const { return m_fov; }
    [[nodiscard]] float orthoHalfHeight() const { return m_orthoHalfHeight; }
    [[nodiscard]] float aspectRatio() const { return m_aspectRatio; }
    [[nodiscard]] float nearPlane() const { return m_nearPlane; }
    [[nodiscard]] float farPlane() const { return m_farPlane; }

    void setAspectRatio(float aspect);

    void setYawPitch(float yawDegrees, float pitchDegrees);
    void rotate(float deltaYawDegrees, float deltaPitchDegrees);

    [[nodiscard]] const glm::vec3& position() const;
    [[nodiscard]] const glm::vec3& forward() const;
    [[nodiscard]] glm::vec3 right() const;

private:
    void updateView();
    void updateProjection();
    void updateOrientation();

private:
    glm::vec3 m_position{0.0f, 0.0f, 3.0f};

    float m_yaw = -90.0f;
    float m_pitch = 0.0f;
    glm::vec3 m_forward{0.0f, 0.0f, -1.0f};
    static constexpr glm::vec3 c_up{0.0f, 1.0f, 0.0f};

    ProjectionType m_projectionType{ProjectionType::Perspective};

    float m_fov = 45.0f;
    float m_orthoHalfHeight = 5.0f;
    float m_aspectRatio = 16.0f / 9.0f;
    float m_nearPlane = 0.1f;
    float m_farPlane = 100.0f;

    glm::mat4 m_view;
    glm::mat4 m_projection;
};
}  // namespace DarrJorge