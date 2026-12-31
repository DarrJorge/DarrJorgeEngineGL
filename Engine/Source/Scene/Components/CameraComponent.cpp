#include "CameraComponent.h"

using namespace DarrJorge;

void CameraComponent::setPosition(const glm::vec3& position)
{
    m_camera.setPosition(position);
}

void CameraComponent::setPerspective(float fovDegrees, float aspectRatio, float nearPlane, float farPlane)
{
    m_camera.setPerspective(fovDegrees, aspectRatio, nearPlane, farPlane);
}

void CameraComponent::setOrthographic(float halfHeight, float aspectRatio, float nearPlane, float farPlane)
{
    m_camera.setOrthographic(halfHeight, aspectRatio, nearPlane, farPlane);
}

bool CameraComponent::isOrthographic() const
{
    return m_camera.projectionType() == ProjectionType::Orthographic;
}

const glm::mat4& CameraComponent::viewMatrix() const
{
    return m_camera.viewMatrix();
}

const glm::mat4& CameraComponent::projectionMatrix() const
{
    return m_camera.projectionMatrix();
}

void CameraComponent::setAspectRatio(float aspectRatio)
{
    m_camera.setAspectRatio(aspectRatio);
}

void CameraComponent::rotate(float deltaYawDegrees, float deltaPitchDegrees)
{
    m_camera.rotate(deltaYawDegrees, deltaPitchDegrees);
}

const glm::vec3& CameraComponent::position() const
{
    return m_camera.position();
}

const glm::vec3& CameraComponent::forward() const
{
    return m_camera.forward();
}

glm::vec3 CameraComponent::right() const
{
    return m_camera.right();
}

void CameraComponent::setOrthoHalfHeight(float halfHeight)
{
    m_camera.setOrthoHalfHeight(halfHeight);
}

void CameraComponent::setYawPitch(float yawDegrees, float pitchDegrees)
{
    m_camera.setYawPitch(yawDegrees, pitchDegrees);
}

float CameraComponent::yaw() const
{
    return m_camera.yaw();
}

float CameraComponent::pitch() const
{
    return m_camera.pitch();
}

float CameraComponent::fov() const
{
    return m_camera.fov();
}

float CameraComponent::orthoHalfHeight() const
{
    return m_camera.orthoHalfHeight();
}

float CameraComponent::aspectRatio() const
{
    return m_camera.aspectRatio();
}

float CameraComponent::nearPlane() const
{
    return m_camera.nearPlane();
}

float CameraComponent::farPlane() const
{
    return m_camera.farPlane();
}
