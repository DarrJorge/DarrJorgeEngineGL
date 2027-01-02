#include "EditorLayer.h"
#include "IGUIPlatformBackend.h"
#include "IGUIRendererBackend.h"
#include "GUIPlatformBackendFactory.h"
#include "GUIRendererBackendFactory.h"
#include "Scene/Scene.h"
#include "Scene/Entity.h"
#include "Scene/Components/Component.h"
#include "Scene/Components/TransformComponent.h"
#include "Scene/Components/CameraComponent.h"
#include "Log/Log.h"

#include <imgui.h>
#include <ImGuizmo.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cstdlib>

using namespace DarrJorge;

namespace
{
// Placed in front of the whole scene; the orthographic size, not the distance, sets the zoom.
constexpr float c_view2DCameraZ = 50.0f;
constexpr float c_view2DHalfHeight = 5.0f;
constexpr float c_view2DNearPlane = 0.1f;
constexpr float c_view2DFarPlane = 200.0f;

// Yaw -90 with zero pitch looks down -Z (see Camera::updateOrientation).
constexpr float c_view2DYaw = -90.0f;
constexpr float c_view2DPitch = 0.0f;

ImGuizmo::OPERATION ToImGuizmoOperation(GizmoOperation operation)
{
    switch (operation)
    {
        case GizmoOperation::Translate: return ImGuizmo::TRANSLATE;
        case GizmoOperation::Rotate: return ImGuizmo::ROTATE;
        case GizmoOperation::Scale: return ImGuizmo::SCALE;
    }
    return ImGuizmo::TRANSLATE;
}
}  // namespace

EditorLayer::EditorLayer(IWindow& window)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();

    m_platformBackend = GUIPlatformBackendFactory::Create(window);
    m_rendererBackend = GUIRendererBackendFactory::Create();
}

EditorLayer::~EditorLayer()
{
    m_rendererBackend.reset();
    m_platformBackend.reset();
    ImGui::DestroyContext();
}

void EditorLayer::render(Scene& scene)
{
    const std::shared_ptr<Entity> selected = m_selectedEntity.lock();

    m_rendererBackend->newFrame();
    m_platformBackend->newFrame();
    ImGui::NewFrame();
    ImGuizmo::BeginFrame();

    if (ImGui::BeginMainMenuBar())
    {
        if (ImGui::BeginMenu("File"))
        {
            if (ImGui::MenuItem("Exit"))
            {
                std::exit(EXIT_SUCCESS);
            }
            ImGui::EndMenu();
        }

        drawViewModeButtons(scene.activeCamera());

        ImGui::EndMainMenuBar();
    }

    if (ImGui::Begin("Scene"))
    {
        for (const auto& entity : scene.entities())
        {
            const bool isSelected = (entity == selected);
            if (ImGui::Selectable(entity->name().c_str(), isSelected))
            {
                m_selectedEntity = entity;
            }
        }
    }
    ImGui::End();

    if (ImGui::Begin("Inspector"))
    {
        if (selected)
        {
            ImGui::Text("Name: %s", selected->name().c_str());
            ImGui::SameLine();
            if (ImGui::Button("Delete"))
            {
                scene.removeObject(*selected);
            }
            ImGui::Separator();

            if (ImGui::RadioButton("Translate", m_gizmoOperation == GizmoOperation::Translate))
            {
                m_gizmoOperation = GizmoOperation::Translate;
            }
            ImGui::SameLine();
            if (ImGui::RadioButton("Rotate", m_gizmoOperation == GizmoOperation::Rotate))
            {
                m_gizmoOperation = GizmoOperation::Rotate;
            }
            ImGui::SameLine();
            if (ImGui::RadioButton("Scale", m_gizmoOperation == GizmoOperation::Scale))
            {
                m_gizmoOperation = GizmoOperation::Scale;
            }
            ImGui::Separator();

            for (auto* component : selected->components())
            {
                const auto typeName = component->typeName();
                ImGui::TextUnformatted(typeName.data(), typeName.data() + typeName.size());

                if (component->typeId() == ComponentTypeIdGenerator::get<TransformComponent>())
                {
                    auto* transform = static_cast<TransformComponent*>(component);

                    glm::vec3 position = transform->position();
                    if (ImGui::DragFloat3("Position", &position.x, 0.1f))
                    {
                        transform->setPosition(position);
                    }

                    glm::vec3 rotationDegrees = glm::degrees(transform->rotationEuler());
                    if (ImGui::DragFloat3("Rotation", &rotationDegrees.x, 1.0f))
                    {
                        transform->setRotationEuler(glm::radians(rotationDegrees));
                    }

                    glm::vec3 scale = transform->scale();
                    if (ImGui::DragFloat3("Scale", &scale.x, 0.1f))
                    {
                        transform->setScale(scale);
                    }
                }

                ImGui::Separator();
            }
        }
        else
        {
            ImGui::TextDisabled("No entity selected");
        }
    }
    ImGui::End();

    if (ImGui::Begin("Console"))
    {
        for (const auto& line : Log::getInstance().history())
        {
            ImGui::TextUnformatted(line.c_str());
        }
        if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
        {
            ImGui::SetScrollHereY(1.0f);
        }
    }
    ImGui::End();

    // Delete key removes the selection while an editor window has focus and no text field is being edited.
    if (selected && ImGui::IsWindowFocused(ImGuiFocusedFlags_AnyWindow) && !ImGui::GetIO().WantTextInput &&
        ImGui::IsKeyPressed(ImGuiKey_Delete, false))
    {
        scene.removeObject(*selected);
    }

    if (selected)
    {
        if (auto* transform = selected->getComponent<TransformComponent>())
        {
            if (const CameraComponent* camera = scene.activeCamera())
            {
                const ImGuiIO& io = ImGui::GetIO();
                ImGuizmo::SetOrthographic(camera->isOrthographic());
                ImGuizmo::SetDrawlist(ImGui::GetBackgroundDrawList());
                ImGuizmo::SetRect(0.0f, 0.0f, io.DisplaySize.x, io.DisplaySize.y);

                glm::mat4 matrix = transform->matrix();
                if (ImGuizmo::Manipulate(glm::value_ptr(camera->viewMatrix()), glm::value_ptr(camera->projectionMatrix()),
                        ToImGuizmoOperation(m_gizmoOperation), ImGuizmo::LOCAL, glm::value_ptr(matrix)))
                {
                    float translation[3];
                    float rotationDegrees[3];
                    float scale[3];
                    ImGuizmo::DecomposeMatrixToComponents(glm::value_ptr(matrix), translation, rotationDegrees, scale);

                    switch (m_gizmoOperation)
                    {
                        case GizmoOperation::Translate: transform->setPosition({translation[0], translation[1], translation[2]}); break;
                        case GizmoOperation::Rotate:
                            transform->setRotationEuler(
                                glm::radians(glm::vec3{rotationDegrees[0], rotationDegrees[1], rotationDegrees[2]}));
                            break;
                        case GizmoOperation::Scale: transform->setScale({scale[0], scale[1], scale[2]}); break;
                    }
                }
            }
        }
    }

    ImGui::Render();
    m_rendererBackend->renderDrawData();
}

void EditorLayer::drawViewModeButtons(CameraComponent* camera)
{
    ImGui::Separator();

    ImGui::BeginDisabled(camera == nullptr);

    const auto modeButton = [this, camera](const char* label, EditorViewMode mode)
    {
        const bool isActive = (m_viewMode == mode);
        if (isActive)
        {
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        }

        if (ImGui::SmallButton(label) && !isActive && camera)
        {
            if (mode == EditorViewMode::Mode2D)
            {
                enter2DView(*camera);
            }
            else
            {
                enter3DView(*camera);
            }
        }

        if (isActive)
        {
            ImGui::PopStyleColor();
        }
    };

    modeButton("3D", EditorViewMode::Mode3D);
    modeButton("2D", EditorViewMode::Mode2D);

    ImGui::EndDisabled();
}

void EditorLayer::enter2DView(CameraComponent& camera)
{
    m_saved3DView = Saved3DView{.position = camera.position(),
        .yaw = camera.yaw(),
        .pitch = camera.pitch(),
        .fov = camera.fov(),
        .nearPlane = camera.nearPlane(),
        .farPlane = camera.farPlane()};

    const glm::vec3 position = camera.position();

    camera.setOrthographic(c_view2DHalfHeight, camera.aspectRatio(), c_view2DNearPlane, c_view2DFarPlane);
    camera.setYawPitch(c_view2DYaw, c_view2DPitch);
    camera.setPosition({position.x, position.y, c_view2DCameraZ});

    m_viewMode = EditorViewMode::Mode2D;
}

void EditorLayer::enter3DView(CameraComponent& camera)
{
    if (m_saved3DView)
    {
        // The current aspect ratio is kept: the window may have been resized while in 2D.
        camera.setPerspective(m_saved3DView->fov, camera.aspectRatio(), m_saved3DView->nearPlane, m_saved3DView->farPlane);
        camera.setYawPitch(m_saved3DView->yaw, m_saved3DView->pitch);
        camera.setPosition(m_saved3DView->position);
        m_saved3DView.reset();
    }

    m_viewMode = EditorViewMode::Mode3D;
}

bool EditorLayer::isValid() const
{
    return m_platformBackend && m_rendererBackend;
}

bool EditorLayer::wantsCaptureMouse() const
{
    return ImGui::GetIO().WantCaptureMouse;
}

bool EditorLayer::wantsCaptureKeyboard() const
{
    return ImGui::GetIO().WantCaptureKeyboard;
}
