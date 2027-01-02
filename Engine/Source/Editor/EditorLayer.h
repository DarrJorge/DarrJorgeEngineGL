#pragma once

#include "Core/Utility.h"

#include <glm/glm.hpp>
#include <memory>
#include <optional>

namespace DarrJorge
{
class IWindow;
class Scene;
class Entity;
class IGUIPlatformBackend;
class IGUIRendererBackend;
class CameraComponent;

enum class GizmoOperation
{
    Translate,
    Rotate,
    Scale
};

// Like Unity's 2D toggle: the same scene viewed through the active camera, either in perspective or
// orthographically along -Z onto the XY plane (where sprites live).
enum class EditorViewMode
{
    Mode3D,
    Mode2D
};

class EditorLayer final : public NonCopyable
{
public:
    explicit EditorLayer(IWindow& window);
    ~EditorLayer();

    // False when no ImGui backend exists for this platform; the engine then runs without the editor.
    [[nodiscard]] bool isValid() const;

    void render(Scene& scene);

    [[nodiscard]] bool wantsCaptureMouse() const;
    [[nodiscard]] bool wantsCaptureKeyboard() const;

private:
    void drawViewModeButtons(CameraComponent* camera);
    void enter2DView(CameraComponent& camera);
    void enter3DView(CameraComponent& camera);

private:
    struct Saved3DView
    {
        glm::vec3 position{0.0f};
        float yaw{0.0f};
        float pitch{0.0f};
        float fov{45.0f};
        float nearPlane{0.1f};
        float farPlane{100.0f};
    };

    std::unique_ptr<IGUIPlatformBackend> m_platformBackend;
    std::unique_ptr<IGUIRendererBackend> m_rendererBackend;

    // Weak so that removing the selected entity from the scene simply clears the selection.
    std::weak_ptr<Entity> m_selectedEntity;

    GizmoOperation m_gizmoOperation{GizmoOperation::Translate};

    EditorViewMode m_viewMode{EditorViewMode::Mode3D};
    // The perspective view to return to when leaving 2D.
    std::optional<Saved3DView> m_saved3DView;
};
}  // namespace DarrJorge
